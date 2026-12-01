# Slop OS assets

Generated LVGL fonts and images for the `LilyGo_TDeck_slop_lvgl` build. Regenerate
with `gen_fonts.sh` and `gen_assets.py`; the sources and their licences:

| Files | Source | Licence |
|---|---|---|
| `slop_inter_*.c` | Inter 4.1 (rsms/inter release) | SIL Open Font License 1.1 |
| `slop_mono_12.c` | JetBrains Mono (Nerd Font build) | SIL Open Font License 1.1 |
| `slop_lucide_14.c` | Lucide icons (npm `lucide-static` 0.460.0) | ISC |
| `slop_material_14.c` | Material Icons (google/material-design-icons) | Apache 2.0 |
| `emoji/*.png`, `slop_emoji.c` | Noto Emoji (googlefonts/noto-emoji, tag v2020-09-16-unicode13_1, png/128) | Apache 2.0 (see `emoji/LICENSE`) |
| `splash.jpg`, `slop_splash.c` | Boot screen art supplied for this project | — |
| `meme.wav`, `slop_meme.c` (not in git) | Local-only audio for the boot sound and Brainrot alerts | not redistributed in source |
| `slop_blob.c`, `slop_wave.c` | Drawn by `gen_assets.py` | same as this repository |
