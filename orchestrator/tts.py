from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from typing import Any

import re
import os
import numpy as np
import soundfile as sf

SAMPLE_RATE = 24000
DEFAULT_PAUSE_SECONDS = 0.45


@dataclass(frozen=True)
class AudioCue:
    scene_id: str
    role: str  # "narration" | "question" | "thinking" | "answer"
    text: str
    start_seconds: float
    end_seconds: float
    sample_count: int


@dataclass
class NarrationResult:
    wav_path: Path
    sample_rate: int
    total_samples: int
    total_duration: float
    cues: list[AudioCue]
    voice_name: str
    voice_speed: float
    language: str
    mocked: bool = False


def _lang_code_from_bcp47(language: str) -> str:
    if language.lower().startswith("en-gb"):
        return "b"
    if language.lower().startswith("en-us"):
        return "a"
    return "b"


def _synthesize_mock_clip(text: str, speed: float) -> np.ndarray:
    words = max(1, len(text.split()))
    duration = max(1.2, (words * 0.38) / max(0.5, speed))
    samples = int(round(duration * SAMPLE_RATE))
    t = np.linspace(0.0, duration, samples, endpoint=False, dtype=np.float32)
    # Soft 220 Hz tone envelope so audio stream is non-silent in tests
    env = np.minimum(1.0, np.minimum(t * 20.0, (duration - t) * 20.0)).astype(np.float32)
    return (0.05 * np.sin(2.0 * np.pi * 220.0 * t) * env).astype(np.float32)


def _synthesize_kokoro_clip(pipeline: Any, text: str, voice: str, speed: float) -> np.ndarray:
    chunks = [
        np.asarray(audio, dtype=np.float32)
        for _, _, audio in pipeline(text, voice=voice, speed=speed)
    ]
    if not chunks:
        raise RuntimeError(f"Kokoro returned no audio for text: {text!r}")
    return np.concatenate(chunks).astype(np.float32)


def generate_lesson_narration(
    lesson: dict[str, Any],
    out_wav: Path,
    mock: bool = False,
) -> NarrationResult:
    """Generate per-cue narration WAV and exact sample-derived cue intervals."""
    voice_cfg = lesson.get("voice", {})
    language = str(voice_cfg.get("language", "en-GB"))
    voice_name = str(voice_cfg.get("name", "bf_emma"))
    voice_speed = float(voice_cfg.get("speed", 0.90))

    pipeline = None
    if not mock:
        from kokoro import KPipeline

        pipeline = KPipeline(lang_code=_lang_code_from_bcp47(language), device=os.getenv("STUDYTOMY_TTS_DEVICE"))

    segments: list[np.ndarray] = []
    cues: list[AudioCue] = []
    cursor_samples = 0

    def append_audio(clip: np.ndarray, scene_id: str, role: str, text: str) -> None:
        nonlocal cursor_samples
        start_s = cursor_samples / SAMPLE_RATE
        n_samples = int(clip.shape[0])
        segments.append(clip)
        cursor_samples += n_samples
        end_s = cursor_samples / SAMPLE_RATE
        cues.append(
            AudioCue(
                scene_id=scene_id,
                role=role,
                text=text,
                start_seconds=start_s,
                end_seconds=end_s,
                sample_count=n_samples,
            )
        )

    def append_silence(seconds: float) -> int:
        nonlocal cursor_samples
        n_samples = max(0, int(round(seconds * SAMPLE_RATE)))
        if n_samples > 0:
            segments.append(np.zeros(n_samples, dtype=np.float32))
            cursor_samples += n_samples
        return n_samples

    def synth(text: str) -> np.ndarray:
        if mock:
            return _synthesize_mock_clip(text, voice_speed)
        return _synthesize_kokoro_clip(pipeline, text, voice_name, voice_speed)

    # Small clean lead-in silence
    append_silence(0.25)

    for scene in lesson["scenes"]:
        sid = scene["id"]
        stype = scene["type"]
        min_dur = float(scene.get("minDurationSeconds", 0.0))
        post_pause = float(scene.get("postPauseSeconds", DEFAULT_PAUSE_SECONDS))
        scene_start_samples = cursor_samples

        if stype == "practice_question":
            q_clip = synth(scene["narration"])
            append_audio(q_clip, sid, "question", scene["narration"])

            think_sec = float(scene.get("thinkingTimeSeconds", 5.0))
            if think_sec > 0.0:
                t_start = cursor_samples / SAMPLE_RATE
                t_samples = append_silence(think_sec)
                t_end = cursor_samples / SAMPLE_RATE
                cues.append(
                    AudioCue(
                        scene_id=sid,
                        role="thinking",
                        text="",
                        start_seconds=t_start,
                        end_seconds=t_end,
                        sample_count=t_samples,
                    )
                )

            ans_text = scene.get("answerNarration") or f"The answer is {scene['answer']}."
            ans_clip = synth(ans_text)
            append_audio(ans_clip, sid, "answer", ans_text)
            append_silence(post_pause)
        else:
            phrases = (re.split(r"(?<=[.!?])\s+", scene["narration"])
                       if lesson["id"] == "year6-blood-journey" else [scene["narration"]])
            for phrase in phrases:
                append_audio(synth(phrase), sid, "narration", phrase)

            elapsed_scene_sec = (cursor_samples - scene_start_samples) / SAMPLE_RATE
            pad_needed = max(post_pause, min_dur - elapsed_scene_sec)
            append_silence(pad_needed)

    full_audio = np.concatenate(segments) if segments else np.zeros(SAMPLE_RATE, dtype=np.float32)
    out_wav.parent.mkdir(parents=True, exist_ok=True)
    sf.write(str(out_wav), full_audio, SAMPLE_RATE, subtype="PCM_16")

    total_samples = int(full_audio.shape[0])
    return NarrationResult(
        wav_path=out_wav,
        sample_rate=SAMPLE_RATE,
        total_samples=total_samples,
        total_duration=total_samples / SAMPLE_RATE,
        cues=cues,
        voice_name=voice_name,
        voice_speed=voice_speed,
        language=language,
        mocked=mock,
    )
