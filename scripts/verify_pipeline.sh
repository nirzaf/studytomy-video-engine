#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

PY="${VENV_PY:-$HOME/.venvs/studytomy-video-engine/bin/python}"

echo "=== 1. Python Unit Tests ==="
"$PY" -m pytest tests/python -v

echo "=== 2. Lesson Validation ==="
"$PY" -m orchestrator.cli validate lessons/angles.json
"$PY" -m orchestrator.cli validate lessons/fractions_and_numberline.json
"$PY" -m orchestrator.cli validate lessons/benchmark_30s.json

echo "=== 3. Production Render: lessons/angles.json (1920x1080 @ 30 FPS) ==="
"$PY" -m orchestrator.cli render lessons/angles.json --preset production --no-cache
"$PY" -m orchestrator.cli inspect output/math-y5-understanding-angles/production/output.mp4 \
  --captions output/math-y5-understanding-angles/production/captions.vtt

echo "=== 4. Preview Render: lessons/fractions_and_numberline.json (960x540 @ 30 FPS) ==="
"$PY" -m orchestrator.cli render lessons/fractions_and_numberline.json --preset preview --no-cache
"$PY" -m orchestrator.cli inspect output/math-y5-fractions-and-numberline/preview/output.mp4 \
  --captions output/math-y5-fractions-and-numberline/preview/captions.vtt

echo "=== 5. Extract Representative Frames for Visual Inspection ==="
mkdir -p output/inspect_frames
ffmpeg -hide_banner -y -ss 1.5 -i output/math-y5-understanding-angles/production/output.mp4 -frames:v 1 output/inspect_frames/angles_01_title.png
ffmpeg -hide_banner -y -ss 8.0 -i output/math-y5-understanding-angles/production/output.mp4 -frames:v 1 output/inspect_frames/angles_02_acute.png
ffmpeg -hide_banner -y -ss 14.5 -i output/math-y5-understanding-angles/production/output.mp4 -frames:v 1 output/inspect_frames/angles_03_right.png
ffmpeg -hide_banner -y -ss 21.0 -i output/math-y5-understanding-angles/production/output.mp4 -frames:v 1 output/inspect_frames/angles_04_practice.png
ffmpeg -hide_banner -y -ss 6.0 -i output/math-y5-fractions-and-numberline/preview/output.mp4 -frames:v 1 output/inspect_frames/num_01_numberline.png
ffmpeg -hide_banner -y -ss 11.5 -i output/math-y5-fractions-and-numberline/preview/output.mp4 -frames:v 1 output/inspect_frames/num_02_fraction.png
ffmpeg -hide_banner -y -ss 17.0 -i output/math-y5-fractions-and-numberline/preview/output.mp4 -frames:v 1 output/inspect_frames/num_03_graph.png
echo "VERIFY_PIPELINE_DONE"
