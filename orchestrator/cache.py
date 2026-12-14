from __future__ import annotations

import hashlib
import json
import os
import shutil
from pathlib import Path
from typing import Any

from orchestrator import __version__
from orchestrator.geometry import BLENDER_SCRIPT, assets_complete
from orchestrator.validator import REPO_ROOT

PALETTE_PATH = REPO_ROOT / "assets" / "branding" / "palette.json"


def compute_cache_key(
    lesson: dict[str, Any], preset: str, mock_tts: bool = False,
    tools: dict[str, str] | None = None, keep_frames: bool = False,
    renderer: Path | None = None,
) -> str:
    """Compute a deterministic SHA-256 content-addressed cache key."""
    palette_bytes = PALETTE_PATH.read_bytes() if PALETTE_PATH.is_file() else b""
    payload = {
        "orchestrator_version": __version__,
        "preset": preset,
        "lesson": lesson,
        "mock_tts": mock_tts,
        "speech_pipeline": hashlib.sha256(Path(__file__).with_name("tts.py").read_bytes()).hexdigest(),
        "keep_frames": keep_frames,
        "logo_sha256": hashlib.sha256((PALETTE_PATH.parent / "Logo-03.png").read_bytes()).hexdigest(),
        "palette_sha256": hashlib.sha256(palette_bytes).hexdigest(),
    }
    if "studio" in lesson:
        payload["studio"] = hashlib.sha256(b"".join(
            Path(__file__).with_name(name + ".py").read_bytes()
            for name in ("studio", "timeline_compiler", "tts", "renderer")
        )).hexdigest()
    if lesson.get("studio", {}).get("animationPack") == "circulation" or lesson["id"] == "year6-blood-journey":
        payload["animation"] = hashlib.sha256((BLENDER_SCRIPT.parent / "journey.py").read_bytes()).hexdigest()
    if renderer:
        payload["renderer"] = hashlib.sha256(renderer.read_bytes()).hexdigest()
    if tools:
        payload["cuda"] = os.environ.get("STUDYTOMY_CUDA") == "1"
        payload["tools"] = {key: (exe, Path(exe).stat().st_mtime_ns) for key, exe in tools.items()}
        payload["geometry"] = hashlib.sha256(
            BLENDER_SCRIPT.read_bytes() + Path(__file__).with_name("geometry.py").read_bytes()
        ).hexdigest()
    canonical = json.dumps(payload, sort_keys=True, separators=(",", ":")).encode("utf-8")
    return hashlib.sha256(canonical).hexdigest()[:16]


def get_cached_manifest(output_dir: Path, cache_key: str) -> dict[str, Any] | None:
    manifest_path = output_dir / "manifest.json"
    video_path = output_dir / "output.mp4"
    vtt_path = output_dir / "captions.vtt"
    if not (manifest_path.is_file() and video_path.is_file() and vtt_path.is_file()):
        return None
    try:
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    except (json.JSONDecodeError, OSError):
        return None
    if manifest.get("cache_key") != cache_key:
        return None
    if manifest.get("studio") and not all((output_dir / path).is_file() for path in
            ("chapters.txt", "narration.wav", "compiled_timeline.json")):
        return None
    for sid, views in manifest.get("geometry_views", {}).items():
        if not assets_complete(output_dir / "geometry" / sid, views):
            return None
    return manifest


def publish_artifacts_atomic(staging_dir: Path, final_dir: Path, files_to_publish: list[str]) -> None:
    """Atomically publish generated artifacts from staging_dir into final_dir."""
    final_dir.parent.mkdir(parents=True, exist_ok=True)
    tmp_target = final_dir.parent / f".{final_dir.name}.tmp-{os.getpid()}"
    if tmp_target.exists():
        shutil.rmtree(tmp_target)
    tmp_target.mkdir(parents=True, exist_ok=True)

    for rel in files_to_publish:
        src = staging_dir / rel
        if not src.exists():
            continue
        dst = tmp_target / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        if src.is_dir():
            shutil.copytree(src, dst)
        else:
            shutil.copy2(src, dst)

    backup_dir = final_dir.parent / f".{final_dir.name}.bak-{os.getpid()}"
    if final_dir.exists():
        os.replace(final_dir, backup_dir)
    try:
        os.replace(tmp_target, final_dir)
    except Exception:
        if backup_dir.exists() and not final_dir.exists():
            os.replace(backup_dir, final_dir)
        raise
    if backup_dir.exists():
        shutil.rmtree(backup_dir, ignore_errors=True)
