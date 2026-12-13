import json
from pathlib import Path

import pytest

from orchestrator.cache import compute_cache_key, get_cached_manifest
from orchestrator.geometry import EXPORTS, geometry_params, resolve_tools, validate_body
from orchestrator.timeline_compiler import compile_timeline
from orchestrator.tts import generate_lesson_narration
from orchestrator.validator import (
    LessonValidationError, REPO_ROOT, load_and_validate_lesson, validate_lesson_dict,
)


@pytest.fixture
def lesson():
    return load_and_validate_lesson(REPO_ROOT / "lessons/cylinder.json")


@pytest.mark.parametrize("change", [
    {"height": -1}, {"radius": 0}, {"radius": float("nan")}, {"unit": "cm"},
    {"width": 4}, {"height": "100 mm"},
])
def test_invalid_geometry(lesson, change):
    lesson["scenes"][0]["dimensions"].update(change)
    with pytest.raises(LessonValidationError):
        validate_lesson_dict(lesson)


def test_mixed_timeline(lesson, tmp_path):
    lesson["scenes"].insert(0, {"type": "title_card", "id": "intro", "narration": "Volume."})
    validate_lesson_dict(lesson)
    audio = generate_lesson_narration(lesson, tmp_path / "test.wav", mock=True)
    intro, cylinder = compile_timeline(lesson, audio, "preview")["scenes"]
    assert intro["endTime"] == cylinder["startTime"]
    params = cylinder["params"]
    assert params["views"] == 45
    assert params["volume"] == pytest.approx(282743.3388)
    assert params["formula"] == "V = πr²h"


def test_box_and_measurement_checks(lesson):
    scene = lesson["scenes"][0]
    scene.update(model="box", dimensions=dict(length=2, width=3, height=4, unit="mm"),
                 animation=dict(rotate=False, showDimensions=False))
    validate_lesson_dict(lesson)
    params = geometry_params(scene, 30, 5)
    assert params["result"] == "V = 24 mm³"
    assert params["views"] == 1 and params["label"] == ""
    body = dict(closed=True, bbox={"min": [0, 0, 0], "max": [2, 3, 4]}, volume_mm3=24)
    validate_body({"bodies": [body]}, params)
    for change in [dict(closed=False), dict(volume_mm3=12),
                   dict(bbox={"min": [0, 0, 0], "max": [2, 2, 6]})]:
        with pytest.raises(ValueError):
            validate_body({"bodies": [body | change]}, params)


def test_optional_tools(lesson, monkeypatch):
    monkeypatch.setattr("orchestrator.geometry.shutil.which", lambda _: None)
    assert resolve_tools(load_and_validate_lesson(REPO_ROOT / "lessons/angles.json")) == {}
    with pytest.raises(RuntimeError, match="SOLIDCRAFT_CLI"):
        resolve_tools(lesson)


def test_cache(lesson, tmp_path: Path):
    key = compute_cache_key(lesson, "preview")
    assert key != compute_cache_key(lesson, "preview", mock_tts=True)
    folder = tmp_path / "geometry/measure"
    folder.mkdir(parents=True)
    for name in ["output.mp4", "captions.vtt"]:
        (tmp_path / name).touch()
    manifest = dict(cache_key=key, geometry_views={"measure": 1})
    (tmp_path / "manifest.json").write_text(json.dumps(manifest))
    for name in [*EXPORTS, "model.blend", "design.json", "measurements.json", "0.png"]:
        (folder / name).write_bytes(b"test")
    assert get_cached_manifest(tmp_path, key) == manifest
    (folder / "model.step").unlink()
    assert get_cached_manifest(tmp_path, key) is None
