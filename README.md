# Studytomy Video Engine

Code-driven educational video rendering engine turning declarative lesson JSON into narrated, captioned, branded MP4 lessons.

## Architecture
- **Core & Renderer (`engine/`)**: C++20 + raylib 5.5 + nlohmann_json v3.11.3, deterministic frame clock (`frameIndex / fps`), reusable educational components (`title_card`, `angle_animation`, `number_line`, `fraction_visual`, `graph_plot`, `practice_question`, `recap_card`).
- **Narration (`orchestrator/tts.py`)**: Local Kokoro TTS (`en-GB`, `bf_emma`, `0.90` speed) generating per-cue WAV segments with exact sample-count cue alignment and silence insertion.
- **Orchestration & Assembly (`orchestrator/`)**: JSON Schema validation (`schemas/`), WebVTT caption generation, content-addressed caching, atomic output publishing, FFmpeg H.264/AAC/BT.709 encoding, and FFprobe verification.

## Studytomy Video Color System
| Role | Colour | HEX |
|---|---|---|
| Titles, diagrams, dark scenes & end cards | Brand Navy | `#00304B` |
| Main lesson background | Warm White | `#FFF7EE` |
| Arrows, key steps, animated reveals | Brand Orange | `#F47F20` |
| Misconceptions, warnings, before/after contrasts | Brand Red | `#D52928` |
| Worked-example cards & diagram panels | Pale Blue | `#E4EFF5` |
| Hint cards & highlighted examples | Soft Peach | `#FFE4CF` |
| Captions on navy & original logo details | White | `#FFFFFF` |
| Secondary navy fill | Secondary Navy | `#003148` |
| Illustration/highlight gradients | Navy→Red, Orange→Red | `#003049→#D52928`, `#F47F20→#D52928` |

## Quick Start (Ubuntu / WSL2)
```bash
./scripts/env_check.sh
./scripts/build.sh build-linux
./scripts/setup_venv.sh
VENV_PY="$HOME/.venvs/studytomy-video-engine/bin/python"
"$VENV_PY" -m orchestrator.cli validate lessons/angles.json
"$VENV_PY" -m orchestrator.cli render lessons/angles.json --preset production
"$VENV_PY" -m orchestrator.cli inspect output/math-y5-understanding-angles/production/output.mp4 \
  --captions output/math-y5-understanding-angles/production/captions.vtt
```
