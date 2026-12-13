#!/usr/bin/env bash
set -euo pipefail

echo "=== Studytomy Video Engine — Environment Check ==="
echo "Date (UTC): $(date -u '+%Y-%m-%dT%H:%M:%SZ')"
echo "OS: $(uname -s) $(uname -r) $(uname -m)"
if [ -f /etc/os-release ]; then
  grep -E '^(NAME|VERSION)=' /etc/os-release || true
fi

echo "--- CPU / Memory / Disk ---"
nproc || true
free -h || true
df -h . || true

echo "--- Toolchain ---"
for cmd in g++ cmake git ffmpeg ffprobe python3 espeak-ng xvfb-run glxinfo; do
  if command -v "$cmd" >/dev/null 2>&1; then
    printf "%-10s : %s\n" "$cmd" "$(command -v "$cmd")"
  else
    printf "%-10s : MISSING\n" "$cmd"
  fi
done

cmake --version | head -n 1 || true
g++ --version | head -n 1 || true
ffmpeg -version | head -n 2 || true
python3 --version || true

echo "--- OpenGL / Xvfb check ---"
if command -v xvfb-run >/dev/null 2>&1 && command -v glxinfo >/dev/null 2>&1; then
  xvfb-run -a glxinfo -B 2>&1 | head -n 20 || true
fi
