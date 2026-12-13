# Benchmarks

All measurements below were collected directly in the verified WSL2 `Ubuntu-24.04` environment on this workstation. No macOS or bare-metal GPU claims are included because those targets are not present here.

## Environment Inventory
- **Host / Guest**: Windows 10 Enterprise LTSC → WSL2 `Linux 6.18.58.1-microsoft-standard-WSL2 x86_64` (`Ubuntu 24.04.5 LTS`)
- **CPU / RAM**: 4 logical cores (`AMD EPYC 7763`), 7.8 GiB RAM, 2.0 GiB swap
- **OpenGL Renderer (`xvfb-run -a glxinfo -B`)**: Mesa `25.2.8`, `llvmpipe (LLVM 20.1.2, 256 bits)` (software rasterizer, `Accelerated: no`)
- **Compiler / Media / TTS**: `g++ 13.3.0` (`-O3`, C++20), `cmake 3.28.3`, `raylib 5.5`, `nlohmann_json v3.11.3`, `ffmpeg 6.1.1`, `kokoro 0.9.4` (`torch 2.15.0+cpu`, `bf_emma`, speed `0.90`)

## Measured Runs

| Lesson | Preset | Pipeline Mode | Frames | Duration | Kokoro TTS | C++ Render Total | Median / P95 Frame | Encode / Pipeline | Total Wall | MP4 Size |
|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `lessons/angles.json` | `production` (1920×1080 @ 30 FPS) | PNG export on `/mnt/c` + FFmpeg | 1,449 | 48.30 s | 148.20 s | 441.64 s | 276.35 ms / 435.41 ms | 73.62 s | 678.23 s | 2.02 MB |
| `lessons/circulatory_system.json` | `production` (1920×1080 @ 30 FPS) | `--pipe-rgba` raw stream to FFmpeg (staged on `/tmp`) | 6,270 | 209.00 s (3m 29s) | 880.25 s | 1,299.48 s | 112.49 ms / 664.68 ms | 1,306.82 s | 2,646.77 s | 14.84 MB |

### Key Observation
Switching from PNG file export on DrvFs (`/mnt/c`) to raw RGBA piping (`--pipe-rgba`) directly into FFmpeg cut median 1080p software-rendered frame latency from **276.35 ms/frame down to 112.49 ms/frame** (2.46× faster per-frame median) and eliminated all temporary frame disk I/O.
