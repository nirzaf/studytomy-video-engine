#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

PY="${VENV_PY:-$HOME/.venvs/studytomy-video-engine/bin/python}"

echo "=== 1. Rebuild C++20 Engine & Run CTest ==="
cmake --build build-linux --parallel "$(nproc 2>/dev/null || echo 4)"
ctest --test-dir build-linux --output-on-failure

echo "=== 2. Python Unit Tests ==="
"$PY" -m pytest tests/python -v

echo "=== 3. Validate Circulatory System Lesson ==="
"$PY" -m orchestrator.cli validate lessons/circulatory_system.json

echo "=== 4. Render Circulatory System (1920x1080 @ 30 FPS, --pipe-rgba) ==="
"$PY" -m orchestrator.cli render lessons/circulatory_system.json --preset production --no-cache
"$PY" -m orchestrator.cli inspect output/sci-y6-circulatory-system/production/output.mp4 \
  --captions output/sci-y6-circulatory-system/production/captions.vtt

echo "=== 5. Extract Representative Frames ==="
mkdir -p output/inspect_frames
ffmpeg -hide_banner -y -ss 2.0 -i output/sci-y6-circulatory-system/production/output.mp4 -frames:v 1 output/inspect_frames/circ_01_title.png
ffmpeg -hide_banner -y -ss 18.0 -i output/sci-y6-circulatory-system/production/output.mp4 -frames:v 1 output/inspect_frames/circ_02_overview.png
ffmpeg -hide_banner -y -ss 45.0 -i output/sci-y6-circulatory-system/production/output.mp4 -frames:v 1 output/inspect_frames/circ_03_heart.png
ffmpeg -hide_banner -y -ss 72.0 -i output/sci-y6-circulatory-system/production/output.mp4 -frames:v 1 output/inspect_frames/circ_04_pathway.png
ffmpeg -hide_banner -y -ss 100.0 -i output/sci-y6-circulatory-system/production/output.mp4 -frames:v 1 output/inspect_frames/circ_05_vessels.png
ffmpeg -hide_banner -y -ss 130.0 -i output/sci-y6-circulatory-system/production/output.mp4 -frames:v 1 output/inspect_frames/circ_06_animals.png
ffmpeg -hide_banner -y -ss 158.0 -i output/sci-y6-circulatory-system/production/output.mp4 -frames:v 1 output/inspect_frames/circ_07_barchart.png
ffmpeg -hide_banner -y -ss 190.0 -i output/sci-y6-circulatory-system/production/output.mp4 -frames:v 1 output/inspect_frames/circ_08_mistakes.png
echo "CIRCULATORY_RENDER_DONE"
