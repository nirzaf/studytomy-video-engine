from __future__ import annotations

import argparse
import json
import os
import platform
import shutil
import sys
import tempfile
import time
from pathlib import Path
from typing import Any

from orchestrator.cache import compute_cache_key, get_cached_manifest, publish_artifacts_atomic
from orchestrator.geometry import prepare_geometry, resolve_tools
from orchestrator.inspector import inspect_media
from orchestrator.renderer import (
    encode_mp4_with_ffmpeg,
    find_renderer_binary,
    render_and_encode_piped,
    render_frames_with_cpp,
)
from orchestrator.timeline_compiler import PRESETS, compile_timeline, write_webvtt
from orchestrator.studio import create_lesson, package_video
from orchestrator.tts import generate_lesson_narration
from orchestrator.validator import REPO_ROOT, LessonValidationError, load_and_validate_lesson


def _get_staging_parent() -> Path:
    if platform.system() == "Linux":
        p = Path("/tmp/studytomy-jobs")
    else:
        p = REPO_ROOT / "output" / ".jobs"
    p.mkdir(parents=True, exist_ok=True)
    return p


def run_render_job(
    lesson_path: Path,
    preset: str = "production",
    renderer_override: str | None = None,
    keep_frames: bool = False,
    no_cache: bool = False,
    mock_tts: bool = False,
) -> dict[str, Any]:
    lesson = load_and_validate_lesson(lesson_path)
    tools = resolve_tools(lesson)
    renderer_bin = find_renderer_binary(renderer_override)
    cache_key = compute_cache_key(lesson, preset, mock_tts, tools, keep_frames, renderer_bin)
    final_dir = REPO_ROOT / "output" / lesson["id"] / (preset + "-mock" if mock_tts else preset)

    if not no_cache:
        cached = get_cached_manifest(final_dir, cache_key)
        if cached is not None:
            cached["cache_hit"] = True
            return cached

    job_parent = _get_staging_parent()
    staging_dir = Path(tempfile.mkdtemp(prefix=f"{lesson['id']}-{preset}-", dir=str(job_parent)))

    try:
        t_start = time.perf_counter()

        # 1. Narration (TTS)
        t_tts0 = time.perf_counter()
        wav_path = staging_dir / "narration.wav"
        narration = generate_lesson_narration(lesson, wav_path, mock=mock_tts)
        tts_ms = round((time.perf_counter() - t_tts0) * 1000.0, 2)

        # 2. Compile deterministic timeline + captions.vtt
        timeline = compile_timeline(lesson, narration, preset=preset)
        geometry_start = time.perf_counter()
        prepare_geometry(timeline, staging_dir, tools)
        geometry_ms = round((time.perf_counter() - geometry_start) * 1000, 2)
        timeline_path = staging_dir / "compiled_timeline.json"
        timeline_path.write_text(json.dumps(timeline, indent=2), encoding="utf-8")
        vtt_path = write_webvtt(narration.cues, staging_dir / "captions.vtt")

        # 3 & 4. Render + Encode (piped raw RGBA by default; PNG mode when --keep-frames)
        output_mp4 = staging_dir / "output.mp4"
        if keep_frames:
            frames_dir = staging_dir / "frames"
            render_metrics = render_frames_with_cpp(renderer_bin, timeline_path, frames_dir)
            encode_ms = encode_mp4_with_ffmpeg(
                frames_dir=frames_dir,
                narration_wav=wav_path,
                output_mp4=output_mp4,
                fps=timeline["video"]["fps"],
            )
            render_metrics["piped"] = False
        else:
            metrics_path = staging_dir / "render_metrics.json"
            render_metrics, encode_ms = render_and_encode_piped(
                renderer_bin=renderer_bin,
                timeline_path=timeline_path,
                narration_wav=wav_path,
                output_mp4=output_mp4,
                width=timeline["video"]["width"],
                height=timeline["video"]["height"],
                fps=timeline["video"]["fps"],
                metrics_path=metrics_path,
            )

        delivery = package_video(staging_dir, timeline, narration) if "studio" in lesson else None

        # 5. Media validation
        inspection = inspect_media(
            mp4_path=output_mp4,
            captions_path=vtt_path,
            expected_width=timeline["video"]["width"],
            expected_height=timeline["video"]["height"],
            expected_fps=timeline["video"]["fps"],
            expected_duration=timeline["totalDuration"],
        )
        if not inspection["ok"]:
            raise RuntimeError(f"Output validation failed: {inspection['issues']}")

        inspection["file"] = str(final_dir / "output.mp4")
        wall_ms = round((time.perf_counter() - t_start) * 1000.0, 2)
        manifest = {
            "lesson_id": lesson["id"],
            "preset": preset,
            "cache_key": cache_key,
            "cache_hit": False,
            "mock_tts": narration.mocked,
            "narration": {"model": narration.model, "voice": narration.voice_name,
                          "fallback_reason": narration.fallback_reason},
            "geometry_tools": tools,
            "geometry_views": {s["id"]: s["params"]["views"] for s in timeline["scenes"]
                               if s["type"] == "precision_geometry"},
            "platform": {
                "system": platform.system(),
                "release": platform.release(),
                "machine": platform.machine(),
            },
            "timings_ms": {
                "tts": tts_ms,
                "geometry": geometry_ms,
                "render": render_metrics,
                "encode_or_pipeline": encode_ms,
                "total_wall": wall_ms,
            },
            "inspection": inspection,
            "artifacts": {
                "video": str(final_dir / "output.mp4"),
                "captions": str(final_dir / "captions.vtt"),
                "timeline": str(final_dir / "compiled_timeline.json"),
                "narration": str(final_dir / "narration.wav"),
            },
        }
        if delivery:
            manifest["studio"] = delivery
            manifest["artifacts"]["chapters"] = str(final_dir / "chapters.txt")
        if tools:
            manifest["artifacts"]["geometry"] = str(final_dir / "geometry")
        (staging_dir / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")

        to_publish = [
            "output.mp4",
            "captions.vtt",
            "compiled_timeline.json",
            "narration.wav",
            "manifest.json",
        ]
        if delivery:
            to_publish.append("chapters.txt")
        if tools:
            to_publish.append("geometry")
        if keep_frames:
            to_publish.append("frames")

        publish_artifacts_atomic(staging_dir, final_dir, to_publish)
        return manifest
    finally:
        shutil.rmtree(staging_dir, ignore_errors=True)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="studytomy-video", description="Studytomy video rendering CLI")
    sub = parser.add_subparsers(dest="command", required=True)

    new = sub.add_parser("new", help="Create an editable lesson without overwriting files")
    new.add_argument("destination", type=Path)
    new.add_argument("--title", required=True)
    new.add_argument("--subject", required=True)
    new.add_argument("--year", required=True, type=int)
    new.add_argument("--template", choices=["lesson", "fractions", "circulation"], default="lesson")

    p_val = sub.add_parser("validate", help="Validate a lesson JSON file against schema and semantic rules")
    p_val.add_argument("lesson", type=Path)

    p_ren = sub.add_parser("render", help="Narrate, compile, render, encode, and validate a lesson")
    p_ren.add_argument("lesson", type=Path)
    p_ren.add_argument("--preset", choices=list(PRESETS.keys()), default="production")
    p_ren.add_argument("--renderer", default=None, help="Explicit path to compiled C++ renderer binary")
    p_ren.add_argument("--keep-frames", action="store_true")
    p_ren.add_argument("--no-cache", action="store_true")
    p_ren.add_argument("--mock-tts", action="store_true")

    p_ins = sub.add_parser("inspect", help="Inspect rendered MP4 and optional WebVTT captions")
    p_ins.add_argument("mp4", type=Path)
    p_ins.add_argument("--captions", type=Path, default=None)

    p_ben = sub.add_parser("benchmark", help="Run a warm-up/uncached render and print metrics")
    p_ben.add_argument("lesson", type=Path)
    p_ben.add_argument("--preset", choices=list(PRESETS.keys()), default="production")
    p_ben.add_argument("--renderer", default=None)

    args = parser.parse_args(argv)

    try:
        if args.command == "new":
            create_lesson(args.destination, args.title, args.subject, args.year, args.template)
            print(f"Created {args.destination}. Replace the example content before rendering.")
            return 0
        if args.command == "validate":
            lesson = load_and_validate_lesson(args.lesson)
            print(json.dumps({"ok": True, "id": lesson["id"], "scenes": len(lesson["scenes"])}))
            return 0

        if args.command == "render":
            manifest = run_render_job(
                lesson_path=args.lesson,
                preset=args.preset,
                renderer_override=args.renderer,
                keep_frames=args.keep_frames,
                no_cache=args.no_cache,
                mock_tts=args.mock_tts,
            )
            if not args.mock_tts and os.getenv("STUDYTOMY_RENDER_WORKER") != "1":
                from orchestrator.delivery import deliver
                folder = REPO_ROOT / "output" / manifest["lesson_id"] / args.preset
                manifest["delivery"] = deliver(folder, load_and_validate_lesson(args.lesson))
            print(json.dumps(manifest, indent=2))
            return 0

        if args.command == "inspect":
            report = inspect_media(args.mp4, captions_path=args.captions)
            print(json.dumps(report, indent=2))
            return 0 if report["ok"] else 1

        if args.command == "benchmark":
            manifest = run_render_job(
                lesson_path=args.lesson,
                preset=args.preset,
                renderer_override=args.renderer,
                keep_frames=False,
                no_cache=True,
                mock_tts=False,
            )
            print(json.dumps(manifest["timings_ms"], indent=2))
            return 0
    except (LessonValidationError, OSError, RuntimeError, ValueError) as exc:
        print(json.dumps({"ok": False, "error": str(exc)}), file=sys.stderr)
        return 1

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
