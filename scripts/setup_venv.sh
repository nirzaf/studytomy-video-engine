#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

VENV_DIR="${VENV_DIR:-$HOME/.venvs/studytomy-video-engine}"
mkdir -p "$(dirname "$VENV_DIR")"
if [ ! -d "$VENV_DIR" ]; then
  python3 -m venv "$VENV_DIR"
fi

"$VENV_DIR/bin/python" -m pip install --upgrade pip
"$VENV_DIR/bin/python" -m pip install --index-url https://download.pytorch.org/whl/cpu torch
"$VENV_DIR/bin/python" -m pip install --extra-index-url https://download.pytorch.org/whl/cpu kittenml==0.9.9 soundfile numpy jsonschema pytest
"$VENV_DIR/bin/python" -m pip install --no-deps -e .

"$VENV_DIR/bin/python" -c "from kittenml import KittenTTS; print('KITTEN_IMPORT_OK')"
"$VENV_DIR/bin/python" -m pip freeze > "$ROOT_DIR/requirements.txt"
df -h / /mnt/c
