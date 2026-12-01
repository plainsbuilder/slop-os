/*******************************************************************************
 * Size: 14 px
 * Bpp: 2
 * Opts: --font $FONT_DIR/lucide.ttf -r 0xE417,0xE11A,0xE409,0xE114,0xE158 --size 14 --bpp 2 --format lvgl --no-compress --lv-include lvgl.h --lv-font-name slop_lucide_14 -o slop_lucide_14.c
 ******************************************************************************/

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
#include "lvgl.h"
#else
#include "lvgl.h"
#endif

#ifndef SLOP_LUCIDE_14
#define SLOP_LUCIDE_14 1
#endif

#if SLOP_LUCIDE_14

/*-----------------
 *    BITMAPS
 *----------------*/

/*Store the image of the glyphs*/
static LV_ATTRIBUTE_LARGE_CONST const uint8_t glyph_bitmap[] = {
    /* U+E114 "" */
    0x2, 0xd0, 0x9, 0x2f, 0xfe, 0xbf, 0xe0, 0xc7,
    0x83, 0xc0, 0xc3, 0x3, 0xc0, 0xc3, 0x3, 0xc0,
    0xc3, 0x3, 0xc0, 0xc3, 0x3, 0xc0, 0xc3, 0x3,
    0xc0, 0xc3, 0x3, 0xd7, 0xe3, 0x5e, 0xfd, 0x2f,
    0xf4, 0x0, 0x1, 0x40,

    /* U+E11A "" */
    0x0, 0x2f, 0x80, 0x0, 0xb9, 0x6e, 0x0, 0xb0,
    0x0, 0xe0, 0x30, 0x0, 0xc, 0x28, 0x0, 0x2,
    0x8d, 0x0, 0x0, 0x73, 0x40, 0x0, 0x1c, 0xa0,
    0x0, 0xa, 0x1c, 0x0, 0x3, 0xa, 0x0, 0x3,
    0x83, 0x6e, 0x5b, 0x81, 0xf9, 0xbe, 0x0, 0x10,
    0x0, 0x0, 0x0,

    /* U+E158 "" */
    0x0, 0x14, 0x0, 0x0, 0x2f, 0x80, 0x0, 0xd,
    0x70, 0x1, 0xff, 0xf, 0xf4, 0xd1, 0x0, 0x7,
    0x2c, 0x2f, 0x82, 0xc3, 0x9c, 0x35, 0xc0, 0xe7,
    0xd, 0x70, 0xb0, 0xbe, 0xb, 0x34, 0x45, 0x1,
    0xc7, 0xfc, 0x3f, 0xd0, 0x3, 0x5c, 0x0, 0x0,
    0xbe, 0x0, 0x0, 0x5, 0x0, 0x0,

    /* U+E409 "" */
    0x4, 0x0, 0x1, 0x0, 0xc0, 0x0, 0x70, 0x38,
    0x80, 0x22, 0xc3, 0x28, 0x52, 0x8c, 0x73, 0x2f,
    0x9c, 0xd7, 0x32, 0xa8, 0xcd, 0x73, 0x4f, 0x1c,
    0xc3, 0x54, 0xf1, 0x5c, 0x2c, 0x1f, 0x43, 0x40,
    0xd3, 0xac, 0x60, 0x0, 0x3f, 0xc0, 0x0, 0x7,
    0xd, 0x0, 0x0, 0xd0, 0x70, 0x0, 0x4, 0x1,
    0x0,

    /* U+E417 "" */
    0x0, 0x5, 0x0, 0x0, 0x0, 0xf0, 0x30, 0x0,
    0xf, 0xf, 0xd0, 0x1, 0xf4, 0x74, 0x0, 0x3a,
    0xc1, 0x0, 0x6f, 0xf, 0x90, 0x3f, 0x80, 0x2f,
    0xd2, 0xf8, 0x2, 0xf8, 0x1, 0xb0, 0xe0, 0x0,
    0x42, 0xa8, 0x0, 0x2d, 0x1f, 0x40, 0x0, 0x80,
    0xf0, 0x0, 0x0, 0xf, 0x0, 0x0, 0x0, 0x0,
    0x0
};


/*---------------------
 *  GLYPH DESCRIPTION
 *--------------------*/

static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id = 0 reserved */,
    {.bitmap_index = 0, .adv_w = 224, .box_w = 12, .box_h = 12, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 36, .adv_w = 224, .box_w = 13, .box_h = 13, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 79, .adv_w = 224, .box_w = 13, .box_h = 14, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 125, .adv_w = 224, .box_w = 14, .box_h = 14, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 174, .adv_w = 224, .box_w = 14, .box_h = 14, .ofs_x = 0, .ofs_y = 0}
};

/*---------------------
 *  CHARACTER MAPPING
 *--------------------*/

static const uint16_t unicode_list_0[] = {
    0x0, 0x6, 0x44, 0x2f5, 0x303
};

/*Collect the unicode lists and glyph_id offsets*/
static const lv_font_fmt_txt_cmap_t cmaps[] =
{
    {
        .range_start = 57620, .range_length = 772, .glyph_id_start = 1,
        .unicode_list = unicode_list_0, .glyph_id_ofs_list = NULL, .list_length = 5, .type = LV_FONT_FMT_TXT_CMAP_SPARSE_TINY
    }
};



/*--------------------
 *  ALL CUSTOM DATA
 *--------------------*/

#if LVGL_VERSION_MAJOR == 8
/*Store all the custom data of the font*/
static  lv_font_fmt_txt_glyph_cache_t cache;
#endif

#if LVGL_VERSION_MAJOR >= 8
static const lv_font_fmt_txt_dsc_t font_dsc = {
#else
static lv_font_fmt_txt_dsc_t font_dsc = {
#endif
    .glyph_bitmap = glyph_bitmap,
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = NULL,
    .kern_scale = 0,
    .cmap_num = 1,
    .bpp = 2,
    .kern_classes = 0,
    .bitmap_format = 0,
#if LVGL_VERSION_MAJOR == 8
    .cache = &cache
#endif
};



/*-----------------
 *  PUBLIC FONT
 *----------------*/

/*Initialize a public general font descriptor*/
#if LVGL_VERSION_MAJOR >= 8
const lv_font_t slop_lucide_14 = {
#else
lv_font_t slop_lucide_14 = {
#endif
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,    /*Function pointer to get glyph's data*/
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
    .line_height = 14,          /*The maximum line height required by the font*/
    .base_line = 0,             /*Baseline measured from the bottom of the line*/
#if !(LVGL_VERSION_MAJOR == 6 && LVGL_VERSION_MINOR == 0)
    .subpx = LV_FONT_SUBPX_NONE,
#endif
#if LV_VERSION_CHECK(7, 4, 0) || LVGL_VERSION_MAJOR >= 8
    .underline_position = 0,
    .underline_thickness = 0,
#endif
    .dsc = &font_dsc,          /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
#if LV_VERSION_CHECK(8, 2, 0) || LVGL_VERSION_MAJOR >= 9
    .fallback = NULL,
#endif
    .user_data = NULL,
};



#endif /*#if SLOP_LUCIDE_14*/

