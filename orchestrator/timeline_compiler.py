from __future__ import annotations

from pathlib import Path
from typing import Any

from orchestrator.geometry import geometry_params
from orchestrator.tts import AudioCue, NarrationResult
from orchestrator.validator import validate_timeline_dict

PRESETS: dict[str, dict[str, int]] = {
    "preview": {"width": 960, "height": 540, "fps": 30},
    "production": {"width": 1920, "height": 1080, "fps": 30},
}


def _format_vtt_timestamp(seconds: float) -> str:
    ms_total = max(0, int(round(seconds * 1000.0)))
    hours = ms_total // 3_600_000
    minutes = (ms_total % 3_600_000) // 60_000
    secs = (ms_total % 60_000) // 1000
    millis = ms_total % 1000
    return f"{hours:02d}:{minutes:02d}:{secs:02d}.{millis:03d}"


def build_webvtt(cues: list[AudioCue]) -> str:
    """Build a valid WebVTT file from spoken audio cues."""
    lines = ["WEBVTT", ""]
    cue_num = 1
    for cue in cues:
        text = cue.text.strip()
        if not text:
            continue
        start_str = _format_vtt_timestamp(cue.start_seconds)
        end_str = _format_vtt_timestamp(max(cue.start_seconds + 0.05, cue.end_seconds))
        lines.append(str(cue_num))
        lines.append(f"{start_str} --> {end_str}")
        lines.append(text)
        lines.append("")
        cue_num += 1
    return "\n".join(lines)


def write_webvtt(cues: list[AudioCue], path: Path) -> Path:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(build_webvtt(cues), encoding="utf-8")
    return path


def compile_timeline(
    lesson: dict[str, Any],
    narration: NarrationResult,
    preset: str = "production",
) -> dict[str, Any]:
    """Compile a validated lesson and narration cues into a deterministic timeline JSON."""
    if preset not in PRESETS:
        raise ValueError(f"Unknown preset '{preset}'. Expected one of: {list(PRESETS)}")

    video_cfg = dict(PRESETS[preset])
    if preset == "production" and "video" in lesson:
        video_cfg.update(lesson["video"])

    cues_by_scene: dict[str, list[AudioCue]] = {}
    for cue in narration.cues:
        cues_by_scene.setdefault(cue.scene_id, []).append(cue)

    compiled_scenes: list[dict[str, Any]] = []
    scenes = lesson["scenes"]
    for idx, scene in enumerate(scenes):
        sid = scene["id"]
        stype = scene["type"]
        scues = cues_by_scene.get(sid, [])
        if not scues:
            raise ValueError(f"No audio cues found for scene '{sid}'.")

        start_time = 0.0 if idx == 0 else scues[0].start_seconds
        if idx + 1 < len(scenes):
            next_id = scenes[idx + 1]["id"]
            next_cues = cues_by_scene.get(next_id, [])
            end_time = next_cues[0].start_seconds if next_cues else narration.total_duration
        else:
            end_time = narration.total_duration

        easing = scene.get("easing", "easeInOut")
        params: dict[str, Any] = {}

        if stype in ("title_card", "recap_card"):
            params = {
                "heading": scene.get("heading", scene.get("title", lesson["title"])),
                "subheading": scene.get("subheading", scene.get("subtitle", "")),
                "badgeText": scene.get("badgeText", ""),
                "bullets": scene.get("bullets", []),
            }
        elif stype == "precision_geometry":
            params = geometry_params(scene, video_cfg["fps"], end_time - start_time)
            if "studio" in lesson and preset == "production":
                params["cyclesSamples"] = lesson["studio"].get("cyclesSamples",128)
        elif stype == "angle_animation":
            anim_cfg = scene.get("animation", {})
            easing = anim_cfg.get("easing", easing)
            params = {
                "from": anim_cfg.get("from", 0.0),
                "to": anim_cfg.get("to", 90.0),
                "showProtractor": anim_cfg.get("showProtractor", True),
                "showRightAngleSquare": anim_cfg.get("showRightAngleSquare", True),
                "label": anim_cfg.get("label", scene.get("subtitle", "")),
                "hint": anim_cfg.get("hint", ""),
            }
        elif stype == "number_line":
            params = dict(scene.get("numberLine", {}))
        elif stype == "fraction_visual":
            params = dict(scene.get("fraction", {}))
        elif stype == "graph_plot":
            params = dict(scene.get("graph", {}))
        elif stype == "circulatory_system":
            params = dict(scene.get("circulatory", {"mode": "overview"}))
        elif stype == "blood_vessels":
            params = dict(scene.get("bloodVessels", {}))
        elif stype == "animal_circulation":
            params = dict(scene.get("animalCirculation", {}))
        elif stype == "bar_chart":
            params = dict(scene.get("barChart", {}))
        elif stype == "misconception_buster":
            params = dict(scene.get("misconception", {}))
        elif stype == "practice_question":
            q_cue = next((c for c in scues if c.role == "question"), scues[0])
            t_cue = next((c for c in scues if c.role == "thinking"), None)
            a_cue = next((c for c in scues if c.role == "answer"), scues[-1])
            think_start = t_cue.start_seconds if t_cue else q_cue.end_seconds
            think_end = t_cue.end_seconds if t_cue else a_cue.start_seconds
            params = {
                "question": scene["question"],
                "hint": scene.get("hint", ""),
                "answer": scene["answer"],
                "explanation": scene.get("explanation", scene.get("answerNarration", "")),
                "questionStart": round(q_cue.start_seconds, 4),
                "questionEnd": round(q_cue.end_seconds, 4),
                "thinkingStart": round(think_start, 4),
                "thinkingEnd": round(think_end, 4),
                "answerStart": round(a_cue.start_seconds, 4),
                "answerEnd": round(end_time, 4),
                "visualAngleDegrees": scene.get("visualAngleDegrees", 65.0),
                "showAngleDiagram": scene.get("showAngleDiagram", False),
            }

        script = scene["narration"]
        caption = script
        if isinstance(script, list):
            caption = " ".join(line["text"] for line in script)
            if len(scues) != len(script):
                raise ValueError(f"Missing narration line in {sid}")
            reveals = [(i, line["reveal"]) for i, line in enumerate(script) if "reveal" in line]
            if reveals:
                params["bullets"] = [text for _, text in reveals]
                params["focusTimes"] = [scues[i].start_seconds - start_time for i, _ in reveals]
            if "focusLines" in scene:
                params["focusTimes"] = [scues[n-1].start_seconds - start_time for n in scene["focusLines"]]
        if (lesson["id"] == "year6-blood-journey" or lesson.get("studio", {}).get("animationPack") == "circulation"):
            params["circulationPack"] = True
            # Sentence indices for each illustrated transition after the first.
            switches = {"entry-hook": [3, 4], "artery-ride": [2, 3], "intro": [1, 3], "blood-pathway": [3, 4, 5], "vessels-comparison": [2, 4],
                        "vertebrate-comparison": [2, 3]}.get(sid, [])
            if switches and len(scues) > switches[-1]:
                params["focusTimes"] = [scues[i].start_seconds - start_time for i in switches]

        compiled_scenes.append(
            {
                "id": sid,
                "type": stype,
                "startTime": round(start_time, 4),
                "endTime": round(end_time, 4),
                "easing": easing,
                "title": scene.get("title", lesson["title"]),
                "subtitle": scene.get("subtitle", ""),
                "captionText": caption,
                "zOrder": idx,
                "seed": int(scene.get("seed", 42 + idx)),
                "params": params,
            }
        )

    timeline = {
        "schemaVersion": 1,
        "id": lesson["id"],
        "title": lesson["title"],
        "subject": lesson.get("subject", "Mathematics"),
        "year": int(lesson.get("year", 5)),
        "theme": lesson.get("theme", "studytomy"),
        "video": video_cfg,
        "totalDuration": round(narration.total_duration, 4),
        "scenes": compiled_scenes,
    }
    return validate_timeline_dict(timeline)
