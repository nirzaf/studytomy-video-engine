from __future__ import annotations

import json
import os
import platform
import shutil
import subprocess
import time
from pathlib import Path
from typing import Any

from orchestrator.validator import REPO_ROOT


def find_renderer_binary(explicit_path: str | None = None) -> Path:
    if explicit_path:
        p = Path(explicit_path)
        if p.is_file():
            return p
        raise FileNotFoundError(f"Renderer binary not found at: {p}")

    candidates = [
        REPO_ROOT / "build-linux" / "renderer",
        REPO_ROOT / "build" / "renderer",
        REPO_ROOT / "build" / "Release" / "renderer.exe",
        REPO_ROOT / "build" / "renderer.exe",
    ]
    for c in candidates:
        if c.is_file():
            return c
    raise FileNotFoundError(
        "Compiled C++ renderer binary not found. Build first via CMake (e.g., build-linux/renderer)."
    )


def _wrap_renderer_cmd(cmd: list[str]) -> tuple[list[str], dict[str, str]]:
    env = os.environ.copy()
    if platform.system() == "Linux" and not env.get("DISPLAY") and shutil.which("xvfb-run"):
        return ["xvfb-run", "-a", *cmd], env
    return cmd, env


def render_frames_with_cpp(
    renderer_bin: Path,
    timeline_path: Path,
    frames_dir: Path,
) -> dict[str, Any]:
    cmd, env = _wrap_renderer_cmd([
        str(renderer_bin),
        "--timeline",
        str(timeline_path),
        "--out-dir",
        str(frames_dir),
    ])

    proc = subprocess.run(cmd, capture_output=True, text=True, env=env)
    if proc.returncode != 0:
        raise RuntimeError(
            f"C++ renderer failed (exit {proc.returncode}):\nSTDOUT:\n{proc.stdout}\nSTDERR:\n{proc.stderr}"
        )

    for line in reversed(proc.stdout.strip().splitlines()):
        line = line.strip()
        if line.startswith("{") and line.endswith("}"):
            try:
                return json.loads(line)
            except json.JSONDecodeError:
                pass
    return {"ok": True, "raw_stdout": proc.stdout}


def encode_mp4_with_ffmpeg(
    frames_dir: Path,
    narration_wav: Path,
    output_mp4: Path,
    fps: int,
) -> float:
    if not shutil.which("ffmpeg"):
        raise RuntimeError("ffmpeg not found in PATH.")

    output_mp4.parent.mkdir(parents=True, exist_ok=True)
    cmd = [
        "ffmpeg",
        "-hide_banner",
        "-y",
        "-framerate",
        str(fps),
        "-start_number",
        "0",
        "-i",
        str(frames_dir / "frame_%06d.png"),
        "-i",
        str(narration_wav),
        "-c:v",
        "libx264",
        "-preset",
        "veryfast",
        "-crf",
        "15",
        "-pix_fmt",
        "yuv420p",
        "-colorspace",
        "bt709",
        "-color_primaries",
        "bt709",
        "-color_trc",
        "bt709",
        "-c:a",
        "aac",
        "-b:a",
        "192k",
        "-ar",
        "48000",
        "-af",
        "apad",
        "-shortest",
        "-movflags",
        "+faststart",
        str(output_mp4),
    ]
    t0 = time.perf_counter()
    proc = subprocess.run(cmd, capture_output=True, text=True)
    elapsed_ms = (time.perf_counter() - t0) * 1000.0
    if proc.returncode != 0:
        raise RuntimeError(f"FFmpeg encode failed (exit {proc.returncode}):\n{proc.stderr}")
    return round(elapsed_ms, 2)


def render_and_encode_piped(
    renderer_bin: Path,
    timeline_path: Path,
    narration_wav: Path,
    output_mp4: Path,
    width: int,
    height: int,
    fps: int,
    metrics_path: Path,
) -> tuple[dict[str, Any], float]:
    """Stream raw RGBA frames directly from C++ renderer into FFmpeg with zero PNG disk I/O."""
    if not shutil.which("ffmpeg"):
        raise RuntimeError("ffmpeg not found in PATH.")

    output_mp4.parent.mkdir(parents=True, exist_ok=True)
    renderer_cmd, env = _wrap_renderer_cmd([
        str(renderer_bin),
        "--timeline",
        str(timeline_path),
        "--pipe-rgba",
        "--metrics-file",
        str(metrics_path),
    ])

    ffmpeg_cmd = [
        "ffmpeg",
        "-hide_banner",
        "-y",
        "-f",
        "rawvideo",
        "-pix_fmt",
        "rgba",
        "-s",
        f"{width}x{height}",
        "-r",
        str(fps),
        "-i",
        "pipe:0",
        "-i",
        str(narration_wav),
        "-vf",
        "vflip",
        "-c:v",
        "libx264",
        "-preset",
        "veryfast",
        "-crf",
        "15",
        "-pix_fmt",
        "yuv420p",
        "-colorspace",
        "bt709",
        "-color_primaries",
        "bt709",
        "-color_trc",
        "bt709",
        "-c:a",
        "aac",
        "-b:a",
        "192k",
        "-ar",
        "48000",
        "-af",
        "apad",
        "-shortest",
        "-movflags",
        "+faststart",
        str(output_mp4),
    ]

    t0 = time.perf_counter()
    ren_proc = subprocess.Popen(
        renderer_cmd,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        env=env,
    )
    ff_proc = subprocess.Popen(
        ffmpeg_cmd,
        stdin=ren_proc.stdout,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    # Allow renderer to receive SIGPIPE if ffmpeg exits early
    if ren_proc.stdout is not None:
        ren_proc.stdout.close()

    _, ff_err = ff_proc.communicate()
    ren_err = ren_proc.stderr.read().decode("utf-8", errors="replace") if ren_proc.stderr else ""
    ren_rc = ren_proc.wait()
    pipeline_ms = round((time.perf_counter() - t0) * 1000.0, 2)

    if ren_rc != 0:
        raise RuntimeError(f"C++ piped renderer failed (exit {ren_rc}):\n{ren_err}")
    if ff_proc.returncode != 0:
        raise RuntimeError(
            f"FFmpeg piped encode failed (exit {ff_proc.returncode}):\n"
            f"{ff_err.decode('utf-8', errors='replace')}"
        )

    metrics: dict[str, Any] = {"ok": True, "piped": True}
    if metrics_path.is_file():
        try:
            metrics = json.loads(metrics_path.read_text(encoding="utf-8"))
            metrics["piped"] = True
        except json.JSONDecodeError:
            pass
    return metrics, pipeline_ms
