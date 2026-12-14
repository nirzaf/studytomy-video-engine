import numpy as np
import pytest
import soundfile as sf

from orchestrator import tts
from orchestrator.validator import load_and_validate_lesson, REPO_ROOT


@pytest.mark.parametrize("failure", [None, "load", "silent", "exception", "nan"])
def test_kitten_whole_lesson_retry(tmp_path, monkeypatch, failure):
    calls = []
    lesson = {"id": "test", "scenes": [
        {"id": "intro", "type": "title_card", "narration": "Hello."},
        {"id": "end", "type": "title_card", "narration": "Ready?"},
    ]}

    def load(model):
        if model == tts.PRIMARY and failure == "load":
            raise OSError()

        class Pipeline:
            def generate(self, text, voice, speed):
                assert voice == "Grace" and speed == .9
                calls.append((model, text))
                if model == tts.PRIMARY and text == "Ready?":
                    if failure == "exception":
                        raise RuntimeError()
                    if failure in ("silent", "nan"):
                        return [0 if failure == "silent" else np.nan]
                return np.full(480 if model == tts.PRIMARY else 720, .25)
        return Pipeline()

    monkeypatch.setattr(tts, "_load_model", load)
    result = tts.generate_lesson_narration(lesson, tmp_path / "speech.wav")
    assert result.model == (tts.FALLBACK if failure else tts.PRIMARY)
    assert bool(result.fallback_reason) == bool(failure)
    assert calls[-2:] == [(result.model, "Hello."), (result.model, "Ready?")]
    assert [c.sample_count for c in result.cues] == [720 if failure else 480] * 2
    assert sf.info(result.wav_path).frames == result.total_samples


def test_both_fail_without_mock(tmp_path, monkeypatch):
    def unavailable(model):
        raise OSError()
    monkeypatch.setattr(tts, "_load_model", unavailable)
    with pytest.raises(tts.SpeechError, match="nano.*mini"):
        tts.generate_lesson_narration({"id": "test"}, tmp_path / "failed.wav")
    assert not (tmp_path / "failed.wav").exists()


def test_kitten_examples():
    for folder in ("templates", "lessons"):
        for path in (REPO_ROOT / folder).glob("*.json"):
            voice = load_and_validate_lesson(path).get("voice", {})
            assert voice.get("engine", tts.PRIMARY) == tts.PRIMARY
            assert voice.get("fallback", tts.FALLBACK) == tts.FALLBACK
