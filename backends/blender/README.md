# Blender Optional 3D Backend (M6 Scaffold)

The default rendering path for Studytomy 2D diagrams, geometry, charts, and lightweight motion is the C++20 + raylib engine (`engine/`).

When a future lesson requires photorealistic lighting, detailed anatomy, or physically based 3D materials, Blender (`blender -b scene.blend -E CYCLES -o //frames/frame_ -F PNG -a`) can be plugged into the same `compiled_timeline.json` and `captions.vtt` contract produced by `orchestrator/timeline_compiler.py`.

Requirements for future M6 scenes:
- Consume the exact `startTime` / `endTime` cue bounds from `compiled_timeline.json`.
- Output 1920x1080 (or 960x540 preview) sRGB PNG frames at 30 FPS for uniform FFmpeg BT.709 assembly.
- Persist the generated `.blend` file as a reproducibility artifact.
