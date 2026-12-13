# Fonts

By default, the C++ renderer checks `assets/fonts/DejaVuSans.ttf` and `assets/fonts/DejaVuSans-Bold.ttf`, then falls back to standard system TrueType fonts:

- **Ubuntu / Linux**: `/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf` (`fonts-dejavu-core`)
- **macOS**: `/System/Library/Fonts/Supplemental/Arial.ttf`
- **Windows**: `C:/Windows/Fonts/segoeui.ttf`

To bundle approved Studytomy brand fonts for cross-machine visual parity, place the licensed `.ttf` files here and pass `--font` / `--font-bold` (or configure them in the orchestrator). Preserve font license files alongside any bundled font assets.
