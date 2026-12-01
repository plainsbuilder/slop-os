#!/usr/bin/env bash
# Regenerates the Slop OS fonts (LVGL C fonts) with lv_font_conv.
#
#   FONT_DIR=/path/to/ttfs ./gen_fonts.sh
#
# FONT_DIR must hold:
#   Inter-Light.ttf Inter-Regular.ttf Inter-SemiBold.ttf Inter-Bold.ttf
#     (rsms/inter v4.1 release zip, extras/ttf/)
#   JetBrainsMonoNLNerdFontMono-Regular.ttf   (JetBrains Mono, Nerd Font build)
#   lucide.ttf                                (npm lucide-static 0.460.0, font/)
#   MaterialIcons-Regular.ttf                 (google/material-design-icons, font/)
#
# Glyph ranges stay small: printable ASCII plus degree, bullet and ellipsis.
# Emoji are deliberately left out so they render as LVGL's placeholder box.
# Fallbacks (icon symbols) are set at runtime in SlopOS.cpp, not here.
set -euo pipefail
cd "$(dirname "$0")"
: "${FONT_DIR:?set FONT_DIR to the folder with the .ttf files}"

CONV="npx --yes lv_font_conv@1.5.3"
TEXT_RANGE="0x20-0x7E,0xB0,0x2022,0x2026"

text_font() {   # name ttf size
  $CONV --font "$FONT_DIR/$2" -r "$TEXT_RANGE" --size "$3" --bpp 4 --format lvgl \
    --no-compress --lv-include lvgl.h --lv-font-name "$1" -o "$1.c"
}

text_font slop_inter_10 Inter-Regular.ttf 10
text_font slop_inter_11 Inter-Regular.ttf 11
text_font slop_inter_12 Inter-Regular.ttf 12
text_font slop_inter_13 Inter-Regular.ttf 13
text_font slop_inter_14 Inter-Regular.ttf 14
text_font slop_inter_16 Inter-Regular.ttf 16
text_font slop_inter_20 Inter-Regular.ttf 20
text_font slop_inter_light_11 Inter-Light.ttf 11
text_font slop_inter_semi_14 Inter-SemiBold.ttf 14
text_font slop_inter_semi_18 Inter-SemiBold.ttf 18
text_font slop_inter_semi_24 Inter-SemiBold.ttf 24
text_font slop_inter_semi_28 Inter-SemiBold.ttf 28
text_font slop_inter_semi_32 Inter-SemiBold.ttf 32
text_font slop_mono_12 JetBrainsMonoNLNerdFontMono-Regular.ttf 12

# the 48 px node count only ever shows digits
$CONV --font "$FONT_DIR/Inter-Bold.ttf" --symbols "0123456789" --size 48 --bpp 4 --format lvgl \
  --no-compress --lv-include lvgl.h --lv-font-name slop_inter_bold_48 -o slop_inter_bold_48.c

# Lucide on the tab bar: 1.5 px strokes at 14 px, 2 bpp, so they smudge
# sparkles, message-circle, radio-tower, map, settings
$CONV --font "$FONT_DIR/lucide.ttf" -r 0xE417,0xE11A,0xE409,0xE114,0xE158 --size 14 --bpp 2 \
  --format lvgl --no-compress --lv-include lvgl.h --lv-font-name slop_lucide_14 -o slop_lucide_14.c

# Material Icons in Settings (codepoints listed in SlopOS.cpp, kMaterialMap)
$CONV --font "$FONT_DIR/MaterialIcons-Regular.ttf" \
  -r 0xE050,0xE7F4,0xE1B3,0xE1A3,0xEF44,0xE9E4,0xE1A7,0xE1E0,0xE8AC,0xE5D5,0xE3AB,0xE896,0xEF49,0xE429,0xE88E,0xE161,0xE872,0xE002,0xE3C9,0xE03E \
  --size 14 --bpp 4 --format lvgl --no-compress --lv-include lvgl.h \
  --lv-font-name slop_material_14 -o slop_material_14.c

# keep the local font path out of the generated headers
sed -i.bak "s#${FONT_DIR}#\$FONT_DIR#g" slop_*.c && rm -f slop_*.c.bak
