#!/usr/bin/env bash
set -euo pipefail
cd /tmp/study
export DEBIAN_FRONTEND=noninteractive
nvidia-smi --query-gpu=name --format=csv,noheader
apt-get update -qq
apt-get install -y --no-install-recommends curl ca-certificates python3-venv git xz-utils ffmpeg cmake g++ make \
    libx11-dev libxrandr-dev libxi-dev libxcursor-dev libxinerama-dev libgl1-mesa-dev \
    libxkbcommon-dev libxxf86vm1 xvfb xauth fonts-dejavu-core espeak-ng libsndfile1
if grep -q precision_geometry lesson.json; then
curl -fsSL --retry 2 https://github.com/tangency-labs/solidcraft/releases/download/v0.63.0/solidcraft-cli-0.63.0-linux-x86_64.tar.gz -o cad.tar.gz
echo 'c4e82654b3daebd7582a21390eb3b99dabf0190133ff210037d19600fdd8bb19  cad.tar.gz' | sha256sum -c -
tar xzf cad.tar.gz
export SOLIDCRAFT_CLI="$PWD/solidcraft-cli-0.63.0-linux-x86_64/solidcraft-cli"
fi
journey=$(python -c 'import json; j=json.load(open("lesson.json")); print(int(j["id"]=="year6-blood-journey" or j.get("studio",{}).get("animationPack")=="circulation"))')
if grep -q precision_geometry lesson.json || [ "$journey" = 1 ]; then
curl -fsSL --retry 2 https://download.blender.org/release/Blender4.3/blender-4.3.2-linux-x64.tar.xz -o blender.tar.xz
echo '4da1c956673c0485e63054e563ee69198cc8f80d8157dd7592dffc8a6a5592e6  blender.tar.xz' | sha256sum -c -
tar xf blender.tar.xz
export BLENDER_BIN="$PWD/blender-4.3.2-linux-x64/blender"
fi
export STUDYTOMY_TTS_DEVICE=cuda
export STUDYTOMY_CUDA=1 OMP_NUM_THREADS=4
cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux -j 6
ctest --test-dir build-linux --output-on-failure
python -m venv --system-site-packages .venv
source .venv/bin/activate
export HF_HUB_DISABLE_XET=1 HF_HUB_DOWNLOAD_TIMEOUT=90
python -m pip install --disable-pip-version-check jsonschema soundfile kokoro==0.9.4 'transformers<5'
if [ "$journey" = 1 ]; then
    date +%s > /tmp/blender-start
    "$BLENDER_BIN" -b --factory-startup --python-exit-code 1 -P backends/blender/journey.py
    date +%s > /tmp/blender-end
fi
STUDYTOMY_RENDER_WORKER=1 python -m orchestrator.cli render lesson.json --preset production
python - <<'PY'
import json, pathlib, zipfile
root = pathlib.Path('output') / json.loads(pathlib.Path('lesson.json').read_text())['id'] / 'production'
manifest = json.loads((root/'manifest.json').read_text())
assert manifest['inspection']['ok'] and not manifest['mock_tts']
for scene in manifest['geometry_views']:
    assert json.loads((root/'geometry'/scene/'cuda.json').read_text())
if pathlib.Path("anatomy.blend").exists():
    import shutil
    shutil.copy("anatomy.blend",root)
    (root/'blender-seconds.txt').write_text(str(int(pathlib.Path('/tmp/blender-end').read_text())-int(pathlib.Path('/tmp/blender-start').read_text())))
with zipfile.ZipFile('/tmp/result.zip', 'w', zipfile.ZIP_DEFLATED) as archive:
    for path in root.rglob('*'):
        if path.is_file():
            archive.write(path, path.relative_to(root))
PY
sha256sum /tmp/result.zip
