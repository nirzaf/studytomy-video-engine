from __future__ import annotations

import copy
import json
from pathlib import Path

import pytest

from orchestrator.cache import compute_cache_key
from orchestrator.timeline_compiler import build_webvtt, compile_timeline
from orchestrator.tts import generate_lesson_narration
from orchestrator.validator import LessonValidationError, load_and_validate_lesson, validate_lesson_dict

REPO_ROOT = Path(__file__).resolve().parent.parent.parent
ANGLES_LESSON = REPO_ROOT / "lessons" / "angles.json"


def test_sample_lessons_validate():
    for fname in ("angles.json", "fractions_and_numberline.json", "benchmark_30s.json", "circulatory_system.json"):
        data = load_and_validate_lesson(REPO_ROOT / "lessons" / fname)
        assert data["schemaVersion"] == 1
        assert len(data["scenes"]) >= 1


def test_reject_unknown_scene_type_and_path_traversal():
    base = load_and_validate_lesson(ANGLES_LESSON)

    bad_type = copy.deepcopy(base)
    bad_type["scenes"][0]["type"] = "arbitrary_cpp_eval"
    with pytest.raises(LessonValidationError):
        validate_lesson_dict(bad_type)

    bad_id = copy.deepcopy(base)
    bad_id["id"] = "../escape"
    with pytest.raises(LessonValidationError):
        validate_lesson_dict(bad_id)

    bad_extra = copy.deepcopy(base)
    bad_extra["unexpectedField"] = "injected"
    with pytest.raises(LessonValidationError):
        validate_lesson_dict(bad_extra)


def test_mock_narration_timeline_and_webvtt(tmp_path: Path):
    lesson = load_and_validate_lesson(ANGLES_LESSON)
    wav_path = tmp_path / "narration.wav"
    narration = generate_lesson_narration(lesson, wav_path, mock=True)
    assert wav_path.is_file()
    assert narration.total_duration > 10.0
    assert any(c.role == "thinking" and c.sample_count > 0 for c in narration.cues)

    timeline = compile_timeline(lesson, narration, preset="preview")
    assert timeline["video"] == {"width": 960, "height": 540, "fps": 30}
    assert len(timeline["scenes"]) == len(lesson["scenes"])

    vtt = build_webvtt(narration.cues)
    assert vtt.startswith("WEBVTT")
    assert "-->" in vtt


def test_cache_key_deterministic():
    lesson = load_and_validate_lesson(ANGLES_LESSON)
    k1 = compute_cache_key(lesson, "production")
    k2 = compute_cache_key(copy.deepcopy(lesson), "production")
    k3 = compute_cache_key(lesson, "preview")
    assert k1 == k2
    assert k1 != k3
    assert len(k1) == 16


def test_blood_journey_focus_and_branding(tmp_path):
    lesson = load_and_validate_lesson(REPO_ROOT / "lessons/blood_journey.json")
    narration = generate_lesson_narration(lesson, tmp_path / "lesson.wav", mock=True)
    timeline = compile_timeline(lesson, narration, "production")
    assert timeline["video"]["width"] == 3840 and timeline["video"]["fps"] == 60
    for scene in timeline["scenes"]:
        times = scene["params"].get("focusTimes", [])
        if scene["id"] in {"blood-pathway", "vessels-comparison", "vertebrate-comparison"}:
            assert len(times) == (3 if scene["id"] == "blood-pathway" else 2)
            assert times == sorted(times)
            assert 0 < times[0] < times[-1] < scene["endTime"] - scene["startTime"]
    assert (REPO_ROOT / "assets/branding/Logo-03.png").read_bytes().startswith(b"\x89PNG\r\n\x1a\n")
