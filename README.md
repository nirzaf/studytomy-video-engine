# Studytomy Video Engine

Start with the [reusable video template](templates/README.md), [production prompt](templates/PRODUCTION_PROMPT.md) or [editable example](templates/lesson.json).

```sh
python -m orchestrator.cli new lessons/my-lesson.json --title "My lesson" --subject English --year 5
```

Code-driven educational video rendering engine turning declarative lesson JSON into narrated, captioned, branded MP4 lessons.

## Architecture
- **Core & Renderer (`engine/`)**: C++20 + raylib 5.5 + nlohmann_json v3.11.3, deterministic frame clock (`frameIndex / fps`), reusable educational components (`title_card`, `angle_animation`, `number_line`, `fraction_visual`, `graph_plot`, `practice_question`, `recap_card`).
- **Narration (`orchestrator/tts.py`)**: Kitten TTS 2 Nano with Kitten TTS 2 Mini fallback (Grace, 24 kHz) generating per-cue WAV segments with exact sample-count cue alignment and silence insertion.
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

## Precision geometry and Daytona Spot rendering

Use [the cylinder example](lessons/cylinder.json) and the
[geometry guide](backends/blender/README.md) for local setup, scene options
and CAD exports. The 60 fps blood journey uses Blender for the heart, lungs and artery sequence.
Run `uv run --python 3.12 scripts/daytona_spot.py lessons/blood_journey.json`
for the paid Spot workflow. To prepare the same assets locally on a CUDA host,
run `blender -b --factory-startup --python-exit-code 1 -P backends/blender/journey.py`
from the repository root before rendering. This generates organs/ and artery/
PNG sequences plus anatomy.blend. Run the renderer from the same directory.
The music-free mix is generated from the narration cues in orchestrator/tts.py.
Other 2D lessons do not require Blender or SolidCraft.

To run a paid production job with [Daytona Spot](https://www.daytona.io/docs/en/gpu-sandboxes/),
install uv and use an active Windows Daytona v0 API key profile or set DAYTONA_API_KEY.
Run from the repository root.

```sh
uv run --python 3.12 scripts/daytona_spot.py lessons/cylinder.json
```

The runner requests one Spot RTX 4090 or L40S and checks the response before
uploading the selected lesson and engine source files. It has no on-demand
fallback. The GPU accelerates Blender Cycles. The job uses Kitten TTS 2 Nano with Mini fallback for speech,
raylib for composition and FFmpeg for encoding. It downloads a SHA-256
verified package into output/<lesson-id>/studytomy-<job-id>/ and requests
deletion in a finally block. A 35-minute sandbox TTL limits orphaned runs.
Spot eviction can discard unfinished work. If the process is interrupted,
check the printed sandbox name with `daytona-v0 list` before retrying.
