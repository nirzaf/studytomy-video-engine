import pytest
from orchestrator.studio import create_lesson, escape_metadata
from orchestrator.timeline_compiler import compile_timeline, build_webvtt
from orchestrator.tts import generate_lesson_narration
from orchestrator.validator import LessonValidationError, validate_lesson_dict


@pytest.mark.parametrize("template", ["lesson", "fractions", "circulation"])
def test_new_lesson_and_script(tmp_path, template):
    path = tmp_path / "my-lesson.json"
    lesson = create_lesson(path, "My lesson", "English", 6, template)
    with pytest.raises(FileExistsError):
        create_lesson(path, "Overwrite", "Music", 2, template)
    audio = generate_lesson_narration(lesson, tmp_path / "demo.wav", mock=True)
    tl = compile_timeline(lesson, audio)
    assert tl["video"] == {"width": 3840, "height": 2160, "fps": 60}
    assert tl["id"] == "my-lesson"
    for src, scene in zip(lesson["scenes"], tl["scenes"]):
        cues = [c for c in audio.cues if c.scene_id == scene["id"]]
        if isinstance(src["narration"], list):
            assert len(src["narration"]) == len(cues)
            for i, line in enumerate(src["narration"]):
                if "reveal" in line:
                    index = scene["params"]["bullets"].index(line["reveal"])
                    assert scene["params"]["focusTimes"][index] + scene["startTime"] == pytest.approx(
                        cues[i].start_seconds, abs=.0001)
        elif src["type"] == "practice_question":
            assert cues[2].start_seconds - cues[0].end_seconds == pytest.approx(src["thinkingTimeSeconds"])
    if template == "circulation":
        assert tl["scenes"][0]["params"]["circulationPack"]
        assert lesson["studio"]["cyclesSamples"] == 128
    if template == "fractions":
        assert "That's 3/4 of the bar." in build_webvtt(audio.cues)


def test_bad_reveals_and_pauses(tmp_path):
    lesson = create_lesson(tmp_path / "test.json", "Test", "English", 5, "lesson")
    scene = lesson["scenes"][0]
    for script in [[{"text": "x", "pause": -1}], [{"text": "  "}],
                   [{"text": "Hello", "reveal": "One"}]*5]:
        scene["narration"] = script
        with pytest.raises(LessonValidationError):
            validate_lesson_dict(lesson)


def test_chapter_escaping():
    assert escape_metadata("a=b\n#1") == r"a\=b \#1"
