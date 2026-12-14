"""Write a cost estimate from a verified Daytona Spot export."""
import argparse
import hashlib
import json
import math
from datetime import datetime, timezone
from pathlib import Path


def report(folder, rate):
    job = json.loads((folder / "spot.json").read_text())
    manifest = json.loads((folder / "manifest.json").read_text())
    quality = manifest["inspection"]
    if not math.isfinite(rate) or rate <= 0:
        raise ValueError("Provide a positive hourly USD rate")
    if not (job["spot"] is True and quality["ok"] and manifest["mock_tts"] is False):
        raise ValueError("Requires a validated Spot render and real narration")
    timing = manifest["timings_ms"]
    start, end = job["requested"], job["deleted"]
    if not start <= job["allocated"] <= job["downloaded"] <= end:
        raise ValueError("Invalid job timing")
    video = folder / "output.mp4"
    if video.stat().st_size != quality["size_bytes"]:
        raise ValueError("Video size mismatch")
    with video.open("rb") as stream:
        digest = hashlib.file_digest(stream, "sha256").hexdigest()

    def duration(sec):
        minutes, seconds = divmod(round(sec), 60)
        return f"{minutes} min {seconds:02d} s"

    spec = quality["video"]
    elapsed = end - start
    lines = [
        "# " + json.loads((folder / "compiled_timeline.json").read_text())["title"],
        "",
        f"Rendered on one Daytona {job['gpu']} Spot GPU.",
        f"Requested {datetime.fromtimestamp(start, timezone.utc).isoformat(timespec='seconds')}.",
        f"Deletion confirmed {datetime.fromtimestamp(end, timezone.utc).isoformat(timespec='seconds')}.",
        "",
        f"Estimated GPU cost **USD {elapsed*rate/3600:.4f}** at USD {rate:.4f} per hour.",
        "This uses the full request-to-deletion interval. Actual billing may exclude setup or cleanup. Other resources, credits and earlier jobs are excluded.",
        "Rate reference [Daytona pricing](https://www.daytona.io/pricing).",
        "",
        "| Stage | Time |", "|---|---:|",
        f"| Request to allocation confirmation | {duration(job['allocated']-start)} |",
    ]
    blender = folder / "blender-seconds.txt"
    if blender.exists():
        lines.append(f"| Blender asset generation | {duration(float(blender.read_text()))} |")
    lines.extend([
        f"| Narration | {duration(timing['tts']/1000)} |",
        f"| Composition and encoding | {duration(timing['encode_or_pipeline']/1000)} |",
        f"| Request through download and verification | {duration(job['downloaded']-start)} |",
        f"| Total through deletion | {duration(elapsed)} |",
        "", "The last two rows are cumulative and include installation, build and file transfers.",
        "", "## Verified output", "",
        f"- {spec['width']} × {spec['height']} at {spec['fps']:g} fps, {spec['codec']}",
        f"- {quality['duration_seconds']:.2f} seconds, {quality['size_bytes']/1e6:.1f} MB",
        f"- {quality['caption_cues']} caption cues, {timing['render']['frames']} rendered frames",
        f"- SHA-256 {digest}",
    ])
    if speech := manifest.get("narration"):
        lines.append(f"- Narration by {speech['voice']} using {speech['model']}")
        if speech.get("fallback_reason"):
            lines.append(f"- Fallback cause — {speech['fallback_reason']}")
    return "\n".join(lines)+"\n"


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("folder", type=Path)
    parser.add_argument("--rate", type=float, required=True)
    args = parser.parse_args()
    (args.folder / "report.md").write_text(report(args.folder, args.rate), encoding="utf8")
