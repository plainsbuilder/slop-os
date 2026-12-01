#pragma once
// Colour emoji baked by gen_assets.py from Noto Emoji (emoji/, Apache-2.0).
#include "lvgl.h"

#define SLOP_EMOJI_SIZES 3   /* 12, 16 and 20 px */

typedef struct {
  uint32_t codepoint;
  const lv_image_dsc_t* img[SLOP_EMOJI_SIZES];
} slop_emoji_t;

#ifdef __cplusplus
extern "C" {
#endif
extern const slop_emoji_t slop_emoji_table[];
extern const int slop_emoji_count;
#ifdef __cplusplus
}
#endif
