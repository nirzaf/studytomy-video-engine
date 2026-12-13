# SolidCraft and Blender geometry scenes

The Python orchestrator builds one solid per precision_geometry scene and checks
the SolidCraft report for closure, bounding dimensions and volume. Blender 4.3
imports the millimetre OBJ and renders transparent views with Cycles. The C++
renderer draws the views beside the computed dimensions, formula and answer.
Other scenes continue through their normal raylib components.

## Local setup

Install [SolidCraft CLI 0.63.0](https://github.com/tangency-labs/solidcraft/releases/tag/v0.63.0)
and [Blender 4.3.2](https://download.blender.org/release/Blender4.3/) in the
same environment as the orchestrator. Set SOLIDCRAFT_CLI and BLENDER_BIN to
their executable paths if they are outside PATH. Rebuild the renderer after
updating the engine.

```sh
cmake --build build-linux -j 3
python -m orchestrator.cli validate lessons/cylinder.json
python -m orchestrator.cli render lessons/cylinder.json --preset preview
```

Use the repository's Python virtual environment. With STUDYTOMY_CUDA=1,
Blender requires a CUDA device and uses 32 samples. Otherwise it uses the
local CPU and four samples.

## Authoring

See [the cylinder lesson](../../lessons/cylinder.json). Use model
`cylinder` with radius and height, or `box` with length, width and height.
Dimensions are in mm from 0.01 to 10000. Only these two model templates are
supported. The engine generates the formula and volume automatically. Both
animation.rotate and animation.showDimensions default to true. The camera moves
for up to 1.5 seconds, then holds. The answer appears at 58% of the scene.

The geometry/<scene-id>/ folder beside the video contains the SolidCraft
command script, measurements, STEP, 3MF, OBJ, Blender project and numbered
PNG views. Keep it beside compiled_timeline.json for standalone C++ playback.
The closure check applies to the CAD body. Validate the exported mesh and
printer settings separately before printing.
