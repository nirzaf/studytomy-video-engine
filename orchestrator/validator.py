from __future__ import annotations

import json
import math
from pathlib import Path
from typing import Any

from jsonschema import Draft202012Validator

REPO_ROOT = Path(__file__).resolve().parent.parent
LESSON_SCHEMA_PATH = REPO_ROOT / "schemas" / "lesson.schema.json"
TIMELINE_SCHEMA_PATH = REPO_ROOT / "schemas" / "timeline.schema.json"


class LessonValidationError(ValueError):
    """Raised when a lesson or compiled timeline specification fails validation."""


def _load_schema(path: Path) -> dict[str, Any]:
    with path.open("r", encoding="utf-8") as fh:
        return json.load(fh)


def validate_lesson_dict(data: dict[str, Any]) -> dict[str, Any]:
    """Validate a declarative lesson object against schema and semantic rules."""
    if not isinstance(data, dict):
        raise LessonValidationError("Lesson specification must be a JSON object.")

    schema = _load_schema(LESSON_SCHEMA_PATH)
    validator = Draft202012Validator(schema)
    errors = sorted(validator.iter_errors(data), key=lambda e: list(e.absolute_path))
    if errors:
        first = errors[0]
        loc = ".".join(str(p) for p in first.absolute_path) or "<root>"
        raise LessonValidationError(f"Schema error at '{loc}': {first.message}")

    seen_ids: set[str] = set()
    for idx, scene in enumerate(data["scenes"]):
        sid = scene["id"]
        if sid in seen_ids:
            raise LessonValidationError(f"Duplicate scene id '{sid}' at scenes[{idx}].")
        seen_ids.add(sid)

        stype = scene["type"]
        script = scene["narration"]
        if isinstance(script, list):
            if "studio" not in data or stype == "practice_question":
                raise LessonValidationError(f"{sid}: scripted lines require studio and a non-question scene")
            reveals = [line["reveal"] for line in script if "reveal" in line]
            if reveals and (stype not in ("title_card", "recap_card") or len(reveals) > 4 or "bullets" in scene):
                raise LessonValidationError(f"{sid}: use 1-4 reveals on a title or recap without bullets")
            for line in script:
                if any(not line[key].strip() for key in ("text", "say", "reveal") if key in line):
                    raise LessonValidationError(f"{sid}: empty line field")
            if reveals and (len(scene.get("heading", scene.get("title", data["title"]))) > 36
                            or len(scene.get("subheading", "")) > 78):
                raise LessonValidationError(f"{sid}: shorten the heading (36) or subheading (78)")
        elif not script.strip():
            raise LessonValidationError(f"{sid}: narration cannot be blank")
        if "studio" in data and stype == "misconception_buster" and len(scene.get("misconception", {}).get("items", [])) > 3:
            raise LessonValidationError(f"{sid}: use at most three comparisons per scene")
        if "focusLines" in scene:
            lines = scene["focusLines"]
            count = {"animal_circulation": 2, "blood_vessels": 2, "circulatory_system": 3}.get(stype)
            if (not isinstance(script, list) or len(lines) != count or
                    lines != sorted(set(lines)) or max(lines) > len(script)):
                raise LessonValidationError(f"{sid}: invalid focusLines for {stype}")
        if stype == "precision_geometry":
            if not all(math.isfinite(v) for key, v in scene["dimensions"].items() if key != "unit"):
                raise LessonValidationError(f"Scene '{sid}': dimensions must be finite.")
        if stype == "number_line" and "numberLine" in scene:
            nl = scene["numberLine"]
            if nl["max"] <= nl["min"]:
                raise LessonValidationError(f"Scene '{sid}': numberLine.max must be > min.")
        if stype == "fraction_visual" and "fraction" in scene:
            fr = scene["fraction"]
            if fr["numerator"] > fr["denominator"]:
                raise LessonValidationError(f"Scene '{sid}': fraction.numerator must be <= denominator.")
        if stype == "graph_plot" and "graph" in scene:
            gr = scene["graph"]
            if gr["maxX"] <= gr["minX"] or gr["maxY"] <= gr["minY"]:
                raise LessonValidationError(f"Scene '{sid}': graph axis max must exceed min.")
        if stype == "bar_chart":
            bc = scene.get("barChart")
            if not bc or len(bc["labels"]) != len(bc["values"]):
                raise LessonValidationError(
                    f"Scene '{sid}': bar_chart requires barChart.labels and barChart.values of equal length."
                )
        if stype == "misconception_buster" and not scene.get("misconception", {}).get("items"):
            raise LessonValidationError(
                f"Scene '{sid}': misconception_buster requires non-empty misconception.items."
            )
        if stype == "practice_question":
            for req_key in ("question", "answer"):
                if not scene.get(req_key):
                    raise LessonValidationError(
                        f"Scene '{sid}': practice_question requires non-empty '{req_key}'."
                    )

    return data


def load_and_validate_lesson(path: Path | str) -> dict[str, Any]:
    lesson_path = Path(path)
    if not lesson_path.is_file():
        raise LessonValidationError(f"Lesson file not found: {lesson_path}")
    try:
        with lesson_path.open("r", encoding="utf-8") as fh:
            data = json.load(fh)
    except json.JSONDecodeError as exc:
        raise LessonValidationError(f"Invalid JSON in {lesson_path}: {exc}") from exc
    # Migrate older lesson exports without touching the user's original JSON.
    if isinstance(data, dict) and isinstance(data.get("voice"), dict) and data["voice"].get("engine") == "kokoro":
        data["voice"].update(engine="kitten-tts-2-nano", fallback="kitten-tts-2-mini", name="Grace")
    return validate_lesson_dict(data)


def validate_timeline_dict(data: dict[str, Any]) -> dict[str, Any]:
    """Validate a compiled timeline object against timeline.schema.json."""
    schema = _load_schema(TIMELINE_SCHEMA_PATH)
    validator = Draft202012Validator(schema)
    errors = sorted(validator.iter_errors(data), key=lambda e: list(e.absolute_path))
    if errors:
        first = errors[0]
        loc = ".".join(str(p) for p in first.absolute_path) or "<root>"
        raise LessonValidationError(f"Timeline schema error at '{loc}': {first.message}")
    return data
