from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from typing import Any

import re
import logging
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
    model: str = "mock"
    fallback_reason: str | None = None


PRIMARY = "kitten-tts-2-nano"
FALLBACK = "kitten-tts-2-mini"


class SpeechError(RuntimeError):
    pass


def _load_model(model):
    from kittenml import KittenTTS
    return KittenTTS("KittenML/" + model)


def _synthesize_mock_clip(text: str, speed: float) -> np.ndarray:
    words = max(1, len(text.split()))
    duration = max(1.2, (words * 0.38) / max(0.5, speed))
    samples = int(round(duration * SAMPLE_RATE))
    t = np.linspace(0.0, duration, samples, endpoint=False, dtype=np.float32)
    # Soft 220 Hz tone envelope so audio stream is non-silent in tests
    env = np.minimum(1.0, np.minimum(t * 20.0, (duration - t) * 20.0)).astype(np.float32)
    return (0.05 * np.sin(2.0 * np.pi * 220.0 * t) * env).astype(np.float32)


def mix_journey(audio: np.ndarray, cues: list[AudioCue], *, heartbeat=True, transitions=True) -> np.ndarray:
    """Two damped valve sounds per beat and short filtered air transitions."""
    rng = np.random.default_rng(11)
    mix = audio.copy()
    def add(at, sound):
        pos = max(0, round(at*SAMPLE_RATE))
        stop = min(len(mix), pos + len(sound))
        if pos < stop:
            mix[pos:stop] += sound[:stop-pos]
    starts = {}
    for cue in cues:
        starts.setdefault(cue.scene_id, cue.start_seconds)
    for name, at in starts.items():
        t = np.arange(int(.38*SAMPLE_RATE))/SAMPLE_RATE
        noise = np.convolve(rng.standard_normal(len(t)), np.hanning(42)/6, mode="same")
        if transitions and at > .35:
            add(at-.32, .025*noise*np.sin(np.pi*t/.38)**2)
        if heartbeat and name in ("entry-hook", "two-sides-heart", "artery-ride", "pulse-and-bar-graph"):
            for beat in np.arange(.1, 7.5 if name!="entry-hook" else 14, .8):
                for offset,hz,amp in [(0,76,.090),(.235,108,.052)]:
                    envelope = (1-np.exp(-380*t))*np.exp(-22*t)
                    wave = np.sin(2*np.pi*(hz*t-48*t*t))+.35*np.sin(4*np.pi*hz*t)
                    add(at+beat+offset,amp*envelope*wave)
    return mix/max(1.0,float(np.max(np.abs(mix)))/.96)


def generate_lesson_narration(
    lesson: dict[str, Any],
    out_wav: Path,
    mock: bool = False,
) -> NarrationResult:
    """Generate per-cue narration WAV and exact sample-derived cue intervals."""
    if mock:
        return _generate(lesson, out_wav, None, "mock")
    reason = None
    for model in (PRIMARY, FALLBACK):
        try:
            pipeline = _load_model(model)
        except Exception as exc:
            detail = f": missing {exc.name}" if isinstance(exc, ModuleNotFoundError) else ""
            failure = f"{model} load failed ({type(exc).__name__}{detail})"
        else:
            try:
                return _generate(lesson, out_wav, pipeline, model, reason)
            except SpeechError as exc:
                failure = str(exc)
            finally:
                del pipeline
        if model == FALLBACK:
            raise SpeechError(f"{reason}. {failure}. No narration was published.")
        reason = failure
        logging.warning("%s. Restarting narration with %s", reason, FALLBACK)


def _generate(lesson, out_wav, pipeline, model, reason=None):
    mock = model == "mock"
    voice_cfg = lesson.get("voice", {})
    language = str(voice_cfg.get("language", "en-GB"))
    voice_name = str(voice_cfg.get("name", "Grace"))
    voice_speed = float(voice_cfg.get("speed", 0.90))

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

    studio = lesson.get("studio")
    journey = (lesson["id"] == "year6-blood-journey" or lesson.get("studio", {}).get("animationPack") == "circulation")

    def synth(text: str, override=None) -> np.ndarray:
        speed = voice_speed
        if journey or studio is not None:
            speed *= .94 if text.endswith("?") else 1.09 if text.endswith("!") else 1.03
        speed = override if override is not None else min(1.4, max(.6, speed))
        if mock:
            return _synthesize_mock_clip(text, speed)
        try:
            clip = np.asarray(pipeline.generate(text, voice=voice_name, speed=speed), dtype=np.float32)
            if clip.ndim != 1 or not np.isfinite(clip).all() or np.max(np.abs(clip), initial=0) < .001:
                raise ValueError("Silent or invalid speech")
        except Exception as exc:
            raise SpeechError(f"{model} failed on cue {len(cues)+1} ({type(exc).__name__})") from exc
        return clip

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
            lines = scene["narration"]
            if isinstance(lines, str):
                phrases = re.split(r"(?<=[.!?])\s+", lines.strip()) if journey or studio is not None else [lines]
                lines = [{"text": phrase} for phrase in phrases]
            for index, line in enumerate(lines):
                text = line["text"]
                append_audio(synth(line.get("say", text), line.get("speed")), sid, "narration", text)
                pause = 0
                if index+1 < len(lines):
                    opts = studio or {}
                    pause = opts.get("questionPause", .44) if text.endswith("?") else opts.get("sentencePause", .13)
                    if journey and text.startswith("How much higher"):
                        pause = 1.55
                append_silence(line.get("pause", pause))

            elapsed_scene_sec = (cursor_samples - scene_start_samples) / SAMPLE_RATE
            pad_needed = max(post_pause, min_dur - elapsed_scene_sec)
            append_silence(pad_needed)

    full_audio = np.concatenate(segments) if segments else np.zeros(SAMPLE_RATE, dtype=np.float32)
    out_wav.parent.mkdir(parents=True, exist_ok=True)
    if not mock and (journey or studio is not None):
        full_audio = mix_journey(full_audio, cues, heartbeat=journey,
                                 transitions=(studio or {}).get("transitions", True))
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
        model=model,
        fallback_reason=reason,
    )
