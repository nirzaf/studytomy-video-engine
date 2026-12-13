from __future__ import annotations

import json
import shutil
import subprocess
from pathlib import Path
from typing import Any


def _parse_fps(rate_str: str) -> float:
    if "/" in rate_str:
        num, den = rate_str.split("/", 1)
        d = float(den)
        return float(num) / d if d != 0 else 0.0
    return float(rate_str)


def validate_webvtt_file(vtt_path: Path) -> tuple[bool, int, str]:
    if not vtt_path.is_file():
        return False, 0, f"Captions file missing: {vtt_path}"
    text = vtt_path.read_text(encoding="utf-8")
    lines = [ln.strip() for ln in text.splitlines()]
    if not lines or not lines[0].startswith("WEBVTT"):
        return False, 0, "Invalid WebVTT header."
    cue_count = sum(1 for ln in lines if "-->" in ln)
    if cue_count == 0:
        return False, 0, "WebVTT contains zero caption cues."
    return True, cue_count, "ok"


def inspect_media(
    mp4_path: Path,
    captions_path: Path | None = None,
    expected_width: int | None = None,
    expected_height: int | None = None,
    expected_fps: int | None = None,
    expected_duration: float | None = None,
    duration_tolerance: float = 0.6,
) -> dict[str, Any]:
    if not mp4_path.is_file():
        raise FileNotFoundError(f"Media file not found: {mp4_path}")
    if not shutil.which("ffprobe") or not shutil.which("ffmpeg"):
        raise RuntimeError("ffprobe and ffmpeg must both be available in PATH.")

    probe = subprocess.run(
        [
            "ffprobe",
            "-v",
            "error",
            "-show_format",
            "-show_streams",
            "-of",
            "json",
            str(mp4_path),
        ],
        capture_output=True,
        text=True,
    )
    if probe.returncode != 0:
        raise RuntimeError(f"ffprobe failed: {probe.stderr}")
    info = json.loads(probe.stdout)

    streams = info.get("streams", [])
    v_stream = next((s for s in streams if s.get("codec_type") == "video"), None)
    a_stream = next((s for s in streams if s.get("codec_type") == "audio"), None)

    issues: list[str] = []
    if v_stream is None:
        issues.append("Missing video stream.")
    if a_stream is None:
        issues.append("Missing audio stream.")

    width = int(v_stream.get("width", 0)) if v_stream else 0
    height = int(v_stream.get("height", 0)) if v_stream else 0
    fps = _parse_fps(v_stream.get("r_frame_rate", "0/1")) if v_stream else 0.0
    v_codec = v_stream.get("codec_name", "") if v_stream else ""
    a_codec = a_stream.get("codec_name", "") if a_stream else ""
    duration = float(info.get("format", {}).get("duration", 0.0))

    if v_codec != "h264":
        issues.append(f"Expected h264 video codec, got '{v_codec}'.")
    if a_codec != "aac":
        issues.append(f"Expected aac audio codec, got '{a_codec}'.")
    if expected_width and width != expected_width:
        issues.append(f"Expected width {expected_width}, got {width}.")
    if expected_height and height != expected_height:
        issues.append(f"Expected height {expected_height}, got {height}.")
    if expected_fps and abs(fps - expected_fps) > 0.1:
        issues.append(f"Expected fps {expected_fps}, got {fps:.2f}.")
    if expected_duration is not None and abs(duration - expected_duration) > duration_tolerance:
        issues.append(f"Duration {duration:.2f}s differs from expected {expected_duration:.2f}s.")

    # Full decode integrity check
    decode_proc = subprocess.run(
        ["ffmpeg", "-v", "error", "-xerror", "-i", str(mp4_path), "-f", "null", "-"],
        capture_output=True,
        text=True,
    )
    if decode_proc.returncode != 0:
        issues.append(f"FFmpeg decode check failed: {decode_proc.stderr.strip()}")

    caption_cues = 0
    if captions_path is not None:
        vtt_ok, caption_cues, vtt_msg = validate_webvtt_file(captions_path)
        if not vtt_ok:
            issues.append(vtt_msg)

    return {
        "ok": len(issues) == 0,
        "issues": issues,
        "file": str(mp4_path),
        "size_bytes": mp4_path.stat().st_size,
        "duration_seconds": round(duration, 3),
        "video": {
            "codec": v_codec,
            "width": width,
            "height": height,
            "fps": round(fps, 3),
            "pix_fmt": v_stream.get("pix_fmt", "") if v_stream else "",
            "color_space": v_stream.get("color_space", "") if v_stream else "",
        },
        "audio": {
            "codec": a_codec,
            "sample_rate": a_stream.get("sample_rate", "") if a_stream else "",
        },
        "caption_cues": caption_cues,
    }
