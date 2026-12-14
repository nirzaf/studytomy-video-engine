"""Authoring and delivery for reusable Studytomy lessons."""
import json
import subprocess
from pathlib import Path

from orchestrator.validator import REPO_ROOT, validate_lesson_dict


def create_lesson(destination: Path, title: str, subject: str, year: int, template: str):
    path = REPO_ROOT / "templates" / f"{template}.json"
    if template == "circulation":
        path = REPO_ROOT / "lessons" / "blood_journey.json"
    lesson = json.loads(path.read_text(encoding="utf-8"))
    lesson.update(id=destination.stem, title=title, subject=subject, year=year)
    lesson["scenes"][0].update(heading=title, title=title, badgeText=f"{subject}  •  Year {year}")
    validate_lesson_dict(lesson)
    destination.parent.mkdir(parents=True, exist_ok=True)
    with destination.open("x", encoding="utf-8") as fh:
        json.dump(lesson, fh, ensure_ascii=False, indent=2)
        fh.write("\n")
    return lesson


def escape_metadata(text):
    text = " ".join(text.splitlines())
    for char in ("\\", "=", ";", "#"):
        text = text.replace(char, "\\" + char)
    return text


def package_video(folder: Path, timeline: dict, narration):
    """Copy the encoded picture, master the WAV once and embed captions and chapters."""
    previous = 0
    spoken = [c for c in narration.cues if c.text.strip()]
    for cue in spoken:
        if not previous <= cue.start_seconds < cue.end_seconds <= timeline["totalDuration"] + .001:
            raise ValueError(f"Invalid speech timing in {cue.scene_id}")
        previous = cue.end_seconds
    meta = [";FFMETADATA1", "title=" + escape_metadata(timeline["title"])]
    for scene in timeline["scenes"]:
        title = escape_metadata(scene["title"] or scene["id"])
        meta.extend(["[CHAPTER]", "TIMEBASE=1/1000",
                     f"START={round(scene['startTime']*1000)}",
                     f"END={round(scene['endTime']*1000)}", f"title={title}"])
    (folder / "chapters.txt").write_text("\n".join(meta) + "\n", encoding="utf-8")
    cmd = [
        "ffmpeg", "-v", "error", "-y", "-i", "output.mp4", "-i", "narration.wav",
        "-i", "captions.vtt", "-i", "chapters.txt", "-map", "0:v:0", "-map", "1:a:0",
        "-map", "2:s:0", "-map_metadata", "3", "-map_chapters", "3",
        "-c:v", "copy", "-c:a", "aac", "-b:a", "192k", "-ar", "48000",
        "-af", "loudnorm=I=-16:TP=-1.5:LRA=9", "-c:s", "mov_text",
        "-metadata:s:s:0", "language=eng", "-movflags", "+faststart", "master.mp4",
    ]
    proc = subprocess.run(cmd, cwd=folder, capture_output=True, text=True)
    if proc.returncode:
        raise RuntimeError(f"Studio packaging failed: {proc.stderr}")
    probe = subprocess.run(
        ["ffprobe", "-v", "error", "-show_chapters", "-select_streams", "s:0",
         "-show_entries", "stream=codec_name,nb_frames", "-of", "json", "master.mp4"],
        cwd=folder, capture_output=True, text=True)
    info = json.loads(probe.stdout)
    if len(info.get("chapters", [])) != len(timeline["scenes"]) or not info.get("streams"):
        raise RuntimeError("Missing MP4 chapters or subtitles")
    (folder / "master.mp4").replace(folder / "output.mp4")
    return {"chapters": len(info["chapters"]), "speech_cues": len(spoken),
            "subtitle_codec": info["streams"][0]["codec_name"], "loudness_target_lufs": -16,
            "voice": narration.voice_name, "language": narration.language, "music": False}
