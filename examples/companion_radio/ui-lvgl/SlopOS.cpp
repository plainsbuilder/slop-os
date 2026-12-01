// Slop OS theme layer: fonts, a child theme over LVGL's default one (spring
// bounce, gradient pills, glass rows), a one-time pass that turns the existing
// screens into "cards", and the effects library (confetti, shimmer, glow
// rings, count-up...). See SlopOS.h. Compiles to nothing without UI_SLOP_OS.

#ifdef UI_SLOP_OS

#include "UICommon.h"
#include "SlopOS.h"
#include "src/themes/lv_theme_private.h"

LV_FONT_DECLARE(slop_inter_10);
LV_FONT_DECLARE(slop_inter_11);
LV_FONT_DECLARE(slop_inter_12);
LV_FONT_DECLARE(slop_inter_13);
LV_FONT_DECLARE(slop_inter_14);
LV_FONT_DECLARE(slop_inter_16);
LV_FONT_DECLARE(slop_inter_20);
LV_FONT_DECLARE(slop_inter_light_11);
LV_FONT_DECLARE(slop_inter_semi_14);
LV_FONT_DECLARE(slop_inter_semi_18);
LV_FONT_DECLARE(slop_inter_semi_24);
LV_FONT_DECLARE(slop_inter_semi_28);
LV_FONT_DECLARE(slop_inter_semi_32);
LV_FONT_DECLARE(slop_inter_bold_48);
LV_FONT_DECLARE(slop_mono_12);
LV_FONT_DECLARE(slop_material_14);
LV_IMAGE_DECLARE(slop_wave);
#include "slop/slop_emoji.h"

// ---------------------------------------------------------------- fonts ----
// Runtime copies of the generated fonts. Each falls back to a colour emoji
// image font (lv_imgfont over slop_emoji.c), then to the icon font for the
// LV_SYMBOL_* glyphs. LV_USE_FONT_PLACEHOLDER is off in this build, so a glyph
// nobody has (an emoji in someone's node name, say) draws nothing rather than
// a white box.
static lv_font_t f10, f11, f12, f13, f14, f16, f20, f_light;
static lv_font_t f14s, f18s, f24s, f28s, f32s, f48b, f_mono, f_material;

// one emoji font per text font, so emoji are sized and centred for its line
struct EmojiCtx { const lv_font_t* text; int size_idx; };
static constexpr int MAX_EMOJI_FONTS = 16;
static EmojiCtx emoji_ctx[MAX_EMOJI_FONTS];
static int emoji_fonts = 0;
static const int32_t kEmojiPx[SLOP_EMOJI_SIZES] = {12, 16, 20};

static const void* emojiImage(const lv_font_t* font, uint32_t cp, uint32_t next, int32_t* ofs_y, void* ud) {
  LV_UNUSED(font);
  LV_UNUSED(next);
  const EmojiCtx* ctx = (const EmojiCtx*) ud;
  for (int i = 0; i < slop_emoji_count; i++) {
    if (slop_emoji_table[i].codepoint != cp) continue;
    int32_t px = kEmojiPx[ctx->size_idx];
    int32_t lh = ctx->text->line_height;
    int32_t ascent = lh - ctx->text->base_line;
    *ofs_y = ascent - px - (lh - px) / 2;   // vertically centred on the text line
    return slop_emoji_table[i].img[ctx->size_idx];
  }
  return NULL;
}

static void chain(lv_font_t& dst, const lv_font_t& src) {
  dst = src;
  dst.fallback = &fa_icons_14;
  if (emoji_fonts >= MAX_EMOJI_FONTS) return;
  EmojiCtx* ctx = &emoji_ctx[emoji_fonts++];
  ctx->text = &dst;
  ctx->size_idx = src.line_height < 15 ? 0 : src.line_height < 21 ? 1 : 2;
  lv_font_t* emoji = lv_imgfont_create((uint16_t) src.line_height, emojiImage, ctx);
  if (emoji == NULL) return;
  emoji->fallback = &fa_icons_14;
  dst.fallback = emoji;
}

static void fontsInit() {
  chain(f10, slop_inter_10);
  chain(f11, slop_inter_11);
  chain(f12, slop_inter_12);
  chain(f13, slop_inter_13);
  chain(f14, slop_inter_14);
  chain(f16, slop_inter_16);
  chain(f20, slop_inter_20);
  chain(f_light, slop_inter_light_11);
  chain(f14s, slop_inter_semi_14);
  chain(f18s, slop_inter_semi_18);
  chain(f24s, slop_inter_semi_24);
  chain(f28s, slop_inter_semi_28);
  chain(f32s, slop_inter_semi_32);
  chain(f_mono, slop_mono_12);
  f48b = slop_inter_bold_48;
  f48b.fallback = &f24s;   // digits only; anything else drops to 24
  f_material = slop_material_14;
  f_material.fallback = &f14;
}

const lv_font_t* slopFont(int px) {
  switch (px) {
    case 10: return &f10;
    case 11: return &f11;
    case 12: return &f12;
    case 13: return &f13;
    case 16: return &f16;
    case 18: return &f18s;
    case 20: return &f20;
    case 24: return &f24s;
    case 28: return &f28s;
    case 32: return &f32s;
    case 48: return &f48b;
    default: return &f14;
  }
}
const lv_font_t* slopFontSemi14() { return &f14s; }
const lv_font_t* slopFontLight() { return &f_light; }
const lv_font_t* slopFontMono() { return &f_mono; }

// ---------------------------------------------------------------- theme ----
static lv_theme_t slop_theme;
static lv_style_t st_spring, st_pressed, st_focus, st_btn, st_list_btn, st_ta, st_pill, st_ind;
static lv_style_transition_dsc_t tr_spring, tr_press;
static const lv_style_prop_t kScaleProps[] = {LV_STYLE_TRANSFORM_SCALE_X, LV_STYLE_TRANSFORM_SCALE_Y,
                                              LV_STYLE_PROP_INV};

static void glass(lv_style_t* s, int32_t radius) {
  lv_style_set_radius(s, radius);
  lv_style_set_bg_color(s, lv_color_hex(SLOP_CARD));
  lv_style_set_bg_opa(s, 220);
  lv_style_set_border_width(s, 1);
  lv_style_set_border_color(s, lv_color_white());
  lv_style_set_border_opa(s, 0x1A);   // #FFFFFF1A
  // a drop shadow on a near-black background: invisible, but it costs frames
  lv_style_set_shadow_width(s, 24);
  lv_style_set_shadow_offset_y(s, 8);
  lv_style_set_shadow_color(s, lv_color_black());
  lv_style_set_shadow_opa(s, LV_OPA_60);
}

static void stylesInit() {
  // spring bounce on every button: shrink fast on press, overshoot on release
  lv_style_transition_dsc_init(&tr_spring, kScaleProps, lv_anim_path_overshoot, 380, 0, NULL);
  lv_style_transition_dsc_init(&tr_press, kScaleProps, lv_anim_path_ease_out, 70, 0, NULL);
  lv_style_init(&st_spring);
  lv_style_set_transform_pivot_x(&st_spring, LV_PCT(50));
  lv_style_set_transform_pivot_y(&st_spring, LV_PCT(50));
  lv_style_set_transition(&st_spring, &tr_spring);
  lv_style_init(&st_pressed);
  lv_style_set_transform_scale_x(&st_pressed, 222);
  lv_style_set_transform_scale_y(&st_pressed, 222);
  lv_style_set_transition(&st_pressed, &tr_press);

  // "gradient border" on the selected item: pink border inside the nav's
  // violet focus outline, so it reads as two-tone
  lv_style_init(&st_focus);
  lv_style_set_border_width(&st_focus, 2);
  lv_style_set_border_color(&st_focus, lv_color_hex(SLOP_PINK));
  lv_style_set_border_opa(&st_focus, LV_OPA_COVER);

  // 999 px pill buttons in the primary gradient
  lv_style_init(&st_btn);
  lv_style_set_radius(&st_btn, 999);
  lv_style_set_bg_color(&st_btn, lv_color_hex(SLOP_VIOLET));
  lv_style_set_bg_grad_color(&st_btn, lv_color_hex(SLOP_BLUE));
  lv_style_set_bg_grad_dir(&st_btn, LV_GRAD_DIR_HOR);
  lv_style_set_text_color(&st_btn, lv_color_white());
  lv_style_set_shadow_width(&st_btn, 0);

  lv_style_init(&st_list_btn);
  glass(&st_list_btn, 16);
  lv_style_set_pad_ver(&st_list_btn, 10);
  lv_style_set_text_align(&st_list_btn, LV_TEXT_ALIGN_CENTER);

  lv_style_init(&st_ta);   // 24 px input corners
  glass(&st_ta, 24);
  lv_style_set_shadow_width(&st_ta, 0);

  lv_style_init(&st_pill);
  lv_style_set_radius(&st_pill, 999);

  lv_style_init(&st_ind);   // secondary gradient on switches and bars
  lv_style_set_bg_color(&st_ind, lv_color_hex(SLOP_PINK));
  lv_style_set_bg_grad_color(&st_ind, lv_color_hex(SLOP_PURPLE));
  lv_style_set_bg_grad_dir(&st_ind, LV_GRAD_DIR_HOR);
}

static bool isTabButton(lv_obj_t* obj) {
  lv_obj_t* bar = lv_obj_get_parent(obj);
  lv_obj_t* tv = bar != NULL ? lv_obj_get_parent(bar) : NULL;
  return tv != NULL && lv_obj_check_type(tv, &lv_tabview_class);
}

static void themeApply(lv_theme_t* th, lv_obj_t* obj) {
  LV_UNUSED(th);
  if (lv_obj_get_parent(obj) == NULL) return;
  if (lv_obj_has_class(obj, &lv_button_class)) {
    lv_obj_add_style(obj, &st_spring, 0);
    lv_obj_add_style(obj, &st_pressed, LV_STATE_PRESSED);
    lv_obj_add_style(obj, &st_focus, LV_STATE_FOCUS_KEY);
    if (lv_obj_check_type(obj, &lv_list_button_class)) lv_obj_add_style(obj, &st_list_btn, 0);
    else if (!isTabButton(obj)) lv_obj_add_style(obj, &st_btn, 0);
  } else if (lv_obj_check_type(obj, &lv_textarea_class)) {
    lv_obj_add_style(obj, &st_ta, 0);
    lv_obj_add_style(obj, &st_focus, LV_STATE_FOCUSED);
  } else if (lv_obj_check_type(obj, &lv_dropdown_class)) {
    lv_obj_add_style(obj, &st_pill, 0);
    lv_obj_add_style(obj, &st_focus, LV_STATE_FOCUS_KEY);
  } else if (lv_obj_check_type(obj, &lv_switch_class)) {
    lv_obj_add_style(obj, &st_ind, LV_PART_INDICATOR | LV_STATE_CHECKED);
  } else if (lv_obj_check_type(obj, &lv_slider_class) || lv_obj_check_type(obj, &lv_bar_class)) {
    lv_obj_add_style(obj, &st_ind, LV_PART_INDICATOR);
  }
}

void slopThemeInstall(lv_display_t* disp) {
  fontsInit();
  stylesInit();
  lv_theme_t* base = lv_display_get_theme(disp);
  slop_theme = *base;
  lv_theme_set_parent(&slop_theme, base);
  lv_theme_set_apply_cb(&slop_theme, themeApply);
  slop_theme.font_small = &f12;
  slop_theme.font_normal = &f14;
  slop_theme.font_large = &f16;
  lv_display_set_theme(disp, &slop_theme);

  lv_obj_t* roots[] = {lv_screen_active(), lv_layer_top()};
  for (lv_obj_t* r : roots) {
    lv_obj_set_style_text_font(r, &f14, 0);   // Inter everywhere
    lv_obj_set_style_text_color(r, lv_color_hex(SLOP_TEXT), 0);
  }
  lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(SLOP_BG), 0);
}

// ------------------------------------------------------ whole-tree polish ----
// FontAwesome symbol -> Material Icons glyph, for Settings only ("mixed icon
// sets": Lucide on the tab bar, Material here, Font Awesome on the map).
struct IconSwap { uint16_t fa; uint16_t material; };
static const IconSwap kMaterialMap[] = {
  {0xF028, 0xE050}, {0xF0F3, 0xE7F4}, {0xF124, 0xE1B3}, {0xF0E7, 0xE1A3}, {0xF070, 0xEF44},
  {0xF079, 0xE9E4}, {0xF293, 0xE1A7}, {0xF287, 0xE1E0}, {0xF011, 0xE8AC}, {0xF021, 0xE5D5},
  {0xF06E, 0xE3AB}, {0xF00B, 0xE896}, {0xF093, 0xEF49}, {0xF013, 0xE429}, {0xF15B, 0xE88E},
  {0xF7C2, 0xE161}, {0xF2ED, 0xE872}, {0xF071, 0xE002}, {0xF304, 0xE3C9}, {0xF519, 0xE03E},
};

// copy fixes: menus stay plain text (emoji live in toasts and footers only)
struct Relabel { const char* from; const char* to; };
static const Relabel kRelabel[] = {
  {"Path via repeaters (in order)", "Path"},   // the long title ran into its hint
};

static size_t utf8Put(char* out, uint32_t cp) {   // BMP only
  if (cp < 0x80) { out[0] = (char) cp; return 1; }
  if (cp < 0x800) {
    out[0] = (char)(0xC0 | (cp >> 6));
    out[1] = (char)(0x80 | (cp & 0x3F));
    return 2;
  }
  out[0] = (char)(0xE0 | (cp >> 12));
  out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
  out[2] = (char)(0x80 | (cp & 0x3F));
  return 3;
}

static void materialize(lv_obj_t* label) {
  const uint8_t* t = (const uint8_t*) lv_label_get_text(label);
  if (t == NULL || (t[0] & 0xF0) != 0xE0 || (t[1] & 0xC0) != 0x80 || (t[2] & 0xC0) != 0x80) return;
  uint16_t cp = (uint16_t)(((t[0] & 0x0F) << 12) | ((t[1] & 0x3F) << 6) | (t[2] & 0x3F));
  for (const IconSwap& s : kMaterialMap) {
    if (s.fa != cp) continue;
    char buf[96];
    size_t n = utf8Put(buf, s.material);
    snprintf(buf + n, sizeof(buf) - n, "%s", (const char*) t + 3);
    lv_label_set_text(label, buf);
    lv_obj_set_style_text_font(label, &f_material, 0);
    return;
  }
}

static void polishLabel(lv_obj_t* label, bool in_settings) {
  const lv_font_t* f = lv_obj_get_style_text_font(label, 0);
  if (f == &lv_font_montserrat_12) lv_obj_set_style_text_font(label, &f12, 0);
  else if (f == &lv_font_montserrat_16) lv_obj_set_style_text_font(label, &f16, 0);
  else if (f == &lv_font_montserrat_28) lv_obj_set_style_text_font(label, &f28s, 0);
  else if (f == &lv_font_montserrat_14) lv_obj_set_style_text_font(label, &f14, 0);

  const char* txt = lv_label_get_text(label);
  bool relabeled = false;
  for (const Relabel& r : kRelabel) {
    if (txt != NULL && strcmp(txt, r.from) == 0) { lv_label_set_text(label, r.to); relabeled = true; break; }
  }
  LV_UNUSED(relabeled);
  // secondary text on a gradient button would vanish: lift it to near-white
  lv_obj_t* parent = lv_obj_get_parent(label);
  if (parent != NULL && lv_obj_has_class(parent, &lv_button_class) && !isTabButton(parent) &&
      !lv_obj_check_type(parent, &lv_list_button_class) &&
      lv_color_eq(lv_obj_get_style_text_color(label, 0), lv_color_hex(COL_MUTED))) {
    lv_obj_set_style_text_color(label, lv_color_hex(SLOP_TEXT), 0);
    lv_obj_set_style_text_opa(label, LV_OPA_80, 0);
  }
  if (in_settings) materialize(label);
}

static bool isCardCandidate(lv_obj_t* obj) {
  lv_obj_t* parent = lv_obj_get_parent(obj);
  if (parent == NULL || !lv_obj_check_type(obj, &lv_obj_class)) return false;
  if (lv_obj_check_type(parent, &lv_tabview_class)) return false;   // tab bar, content
  lv_obj_t* gp = lv_obj_get_parent(parent);
  if (gp != NULL && lv_obj_check_type(gp, &lv_tabview_class)) return false;   // tab pages
  if (lv_obj_get_style_width(obj, 0) >= 320) return false;            // full-width bars, overlays
  if (lv_obj_get_style_height(obj, 0) == LV_PCT(100)) return false;
  return lv_obj_get_style_bg_opa(obj, 0) >= LV_OPA_20;
}

static void cardLocal(lv_obj_t* obj) {
  lv_obj_set_style_radius(obj, 16, 0);   // 16 px corners eat the content
  lv_obj_set_style_border_width(obj, 1, 0);
  lv_obj_set_style_border_color(obj, lv_color_white(), 0);
  lv_obj_set_style_border_opa(obj, 0x1A, 0);
  lv_obj_set_style_bg_opa(obj, 220, 0);
  lv_obj_set_style_shadow_width(obj, 24, 0);
  lv_obj_set_style_shadow_offset_y(obj, 8, 0);
  lv_obj_set_style_shadow_color(obj, lv_color_black(), 0);
  lv_obj_set_style_shadow_opa(obj, LV_OPA_60, 0);
  lv_obj_set_style_pad_hor(obj, 16, 0);
}

static lv_obj_t* polish_settings = NULL;

static bool inside(lv_obj_t* obj, lv_obj_t* ancestor) {
  for (lv_obj_t* p = obj; p != NULL; p = lv_obj_get_parent(p)) {
    if (p == ancestor) return true;
  }
  return false;
}

static lv_obj_tree_walk_res_t polishCb(lv_obj_t* obj, void* user) {
  LV_UNUSED(user);
  if (lv_obj_has_flag(obj, LV_OBJ_FLAG_USER_1)) return LV_OBJ_TREE_WALK_SKIP_CHILDREN;   // slop-built
  if (lv_obj_check_type(obj, &lv_keyboard_class)) return LV_OBJ_TREE_WALK_SKIP_CHILDREN;
  if (isCardCandidate(obj)) cardLocal(obj);
  if (lv_obj_check_type(obj, &lv_label_class)) polishLabel(obj, inside(obj, polish_settings));
  return LV_OBJ_TREE_WALK_NEXT;
}

void slopPolishTree(lv_obj_t* settings_tab) {
  polish_settings = settings_tab;
  lv_obj_set_style_pad_row(settings_tab, 12, 0);   // 12 px between cards
  lv_obj_tree_walk(lv_screen_active(), polishCb, NULL);
  lv_obj_tree_walk(lv_layer_top(), polishCb, NULL);

  // a 32 px gradient title on a 164 px tall page
  lv_obj_t* title = slopGradientText(settings_tab, "Settings", &f32s, SLOP_VIOLET, SLOP_BLUE);
  lv_obj_move_to_index(title, 0);
  lv_obj_set_style_align(title, LV_ALIGN_TOP_MID, 0);

  lv_obj_t* footer = lv_label_create(settings_tab);
  lv_label_set_text(footer, "Made with " E_PURPLE_HEART " for the mesh community\n"
                            "Settings are suggestions. The vibes are mandatory.");
  lv_obj_set_width(footer, LV_PCT(100));
  lv_obj_set_style_text_align(footer, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(footer, &f_light, 0);
  lv_obj_set_style_text_color(footer, lv_color_hex(SLOP_TEXT_2), 0);
}

// -------------------------------------------------------------- effects ----
static bool slop_asleep = false;
void slopSetAsleep(bool asleep) { slop_asleep = asleep; }
bool slopIsAsleep() { return slop_asleep; }

static void pulseExec(void* var, int32_t v) {
  if (slop_asleep) return;   // nothing to look at: don't redraw
  lv_obj_set_style_shadow_opa((lv_obj_t*) var, (lv_opa_t) v, 0);
  lv_obj_set_style_border_opa((lv_obj_t*) var, (lv_opa_t) v, 0);
}

void slopPulse(lv_obj_t* obj, uint32_t color) {
  lv_obj_set_style_border_width(obj, 2, 0);
  lv_obj_set_style_border_color(obj, lv_color_hex(color), 0);
  lv_obj_set_style_shadow_width(obj, 14, 0);
  lv_obj_set_style_shadow_spread(obj, 2, 0);
  lv_obj_set_style_shadow_offset_y(obj, 0, 0);
  lv_obj_set_style_shadow_color(obj, lv_color_hex(color), 0);
  lv_anim_delete(obj, pulseExec);
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, obj);
  lv_anim_set_exec_cb(&a, pulseExec);
  lv_anim_set_values(&a, 30, 255);
  lv_anim_set_duration(&a, 900);
  lv_anim_set_playback_duration(&a, 900);
  lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
  lv_anim_start(&a);
}

static void setX(void* var, int32_t v) { lv_obj_set_x((lv_obj_t*) var, v); }
static void setTranslateX(void* var, int32_t v) { lv_obj_set_style_translate_x((lv_obj_t*) var, v, 0); }

void slopSlideIn(lv_obj_t* obj) {
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, obj);
  lv_anim_set_exec_cb(&a, setX);
  lv_anim_set_values(&a, 320, 0);
  lv_anim_set_duration(&a, 260);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_start(&a);
}

// Full-screen panels (contact detail, about, wizard, settings pages...) are
// shown by clearing their HIDDEN flag all over the code base. Rather than hook
// each one, watch them: whenever one appears it slides in. Each also gets a
// font size picked at random, once, at boot: changing it while a panel is open
// re-flows the content under a scroll position computed for the old size
// (that blanked the chat thread).
static constexpr int MAX_PANELS = 24;
static lv_obj_t* panels[MAX_PANELS];
static bool panel_shown[MAX_PANELS];
static int panel_count = 0;
static const lv_font_t* const kPanelFonts[] = {&f12, &f13};   // Inter runs wider than the layouts assume

static bool isPanel(lv_obj_t* o) {
  if (lv_obj_has_flag(o, LV_OBJ_FLAG_USER_1)) return false;   // splash and friends
  return lv_obj_get_style_width(o, 0) == 320 && lv_obj_get_style_height(o, 0) == 240 &&
         lv_obj_get_style_bg_opa(o, 0) >= LV_OPA_50;           // not the clear sleep shield
}

static void panelWatch(lv_timer_t* t) {
  LV_UNUSED(t);
  for (int i = 0; i < panel_count; i++) {
    bool shown = !lv_obj_has_flag(panels[i], LV_OBJ_FLAG_HIDDEN);
    if (shown && !panel_shown[i]) slopSlideIn(panels[i]);
    panel_shown[i] = shown;
  }
}

void slopWatchPanels() {
  lv_obj_t* roots[] = {lv_screen_active(), lv_layer_top()};
  for (lv_obj_t* r : roots) {
    uint32_t n = lv_obj_get_child_count(r);
    for (uint32_t i = 0; i < n && panel_count < MAX_PANELS; i++) {
      lv_obj_t* c = lv_obj_get_child(r, (int32_t) i);
      if (!isPanel(c)) continue;
      panels[panel_count] = c;
      lv_obj_set_style_text_font(c, kPanelFonts[lv_rand(0, 1)], 0);
      panel_shown[panel_count] = !lv_obj_has_flag(c, LV_OBJ_FLAG_HIDDEN);
      panel_count++;
    }
  }
  lv_timer_create(panelWatch, 40, NULL);
}

void slopTranslateIn(lv_obj_t* obj) {
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, obj);
  lv_anim_set_exec_cb(&a, setTranslateX);
  lv_anim_set_values(&a, 56, 0);
  lv_anim_set_duration(&a, 240);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_start(&a);
}

static void countExec(lv_anim_t* a, int32_t v) {
  lv_label_set_text_fmt((lv_obj_t*) a->var, (const char*) a->user_data, (int) v);
}

void slopCountUp(lv_obj_t* label, int32_t target, const char* fmt) {
  lv_anim_delete(label, NULL);
  if (target <= 0) {
    lv_label_set_text_fmt(label, fmt, (int) target);
    return;
  }
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, label);
  lv_anim_set_custom_exec_cb(&a, countExec);
  lv_anim_set_user_data(&a, (void*) fmt);
  lv_anim_set_values(&a, 0, target);
  lv_anim_set_duration(&a, 1200);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_start(&a);
}

// confetti: small squares thrown up from the input row, falling under gravity
struct Piece { int16_t x0, y0, vx, vy; };
static constexpr int CONFETTI_PER_BURST = 18;
static constexpr int CONFETTI_SLOTS = CONFETTI_PER_BURST * 3;
static Piece pieces[CONFETTI_SLOTS];
static int piece_next = 0;
static const uint32_t kConfettiColors[] = {SLOP_VIOLET, SLOP_BLUE, SLOP_PINK, SLOP_CYAN, SLOP_GOLD, SLOP_PURPLE};

static void confettiExec(lv_anim_t* a, int32_t t_ms) {
  const Piece* p = (const Piece*) a->user_data;
  int32_t t = t_ms;   // ms
  int32_t x = p->x0 + p->vx * t / 1000;
  int32_t y = p->y0 + p->vy * t / 1000 + 210 * t / 1000 * t / 1000;   // g = 420 px/s^2
  lv_obj_set_pos((lv_obj_t*) a->var, x, y);
}
static void confettiDone(lv_anim_t* a) { lv_obj_delete_async((lv_obj_t*) a->var); }

void slopConfetti() {
  for (int i = 0; i < CONFETTI_PER_BURST; i++) {
    Piece* p = &pieces[piece_next];
    piece_next = (piece_next + 1) % CONFETTI_SLOTS;
    p->x0 = (int16_t) lv_rand(120, 200);
    p->y0 = 200;
    p->vx = (int16_t) lv_rand(0, 300) - 150;
    p->vy = -(int16_t) lv_rand(160, 320);

    lv_obj_t* c = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(c);
    lv_obj_set_size(c, (i & 1) ? 4 : 6, (i & 1) ? 8 : 5);
    lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(c, lv_color_hex(kConfettiColors[i % 6]), 0);
    lv_obj_remove_flag(c, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_pos(c, p->x0, p->y0);

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, c);
    lv_anim_set_custom_exec_cb(&a, confettiExec);
    lv_anim_set_user_data(&a, p);
    lv_anim_set_values(&a, 0, 1100);
    lv_anim_set_duration(&a, 1100);
    lv_anim_set_completed_cb(&a, confettiDone);
    lv_anim_start(&a);
  }
}

// skeleton loader over a page for 1.5 s, cached data or not
static void shimmerDone(lv_timer_t* t) { lv_obj_delete((lv_obj_t*) lv_timer_get_user_data(t)); }

void slopShimmer(lv_obj_t* page, int32_t top) {
  lv_obj_t* ov = lv_obj_create(page);
  lv_obj_remove_style_all(ov);
  lv_obj_add_flag(ov, LV_OBJ_FLAG_FLOATING);
  lv_obj_remove_flag(ov, LV_OBJ_FLAG_CLICKABLE);   // looks busy, never blocks a tap
  lv_obj_remove_flag(ov, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_pos(ov, 0, top);
  lv_obj_set_size(ov, LV_PCT(100), 200);
  lv_obj_set_style_bg_color(ov, lv_color_hex(SLOP_BG), 0);
  lv_obj_set_style_bg_opa(ov, LV_OPA_COVER, 0);
  for (int i = 0; i < 5; i++) {
    lv_obj_t* row = lv_obj_create(ov);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LV_PCT(100), 24);
    lv_obj_set_pos(row, 0, 4 + i * 32);
    lv_obj_set_style_radius(row, 12, 0);
    lv_obj_set_style_bg_color(row, lv_color_hex(SLOP_CARD), 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
    lv_obj_set_style_clip_corner(row, true, 0);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t* sheen = lv_obj_create(row);
    lv_obj_remove_style_all(sheen);
    lv_obj_set_size(sheen, 70, 24);
    lv_obj_set_style_bg_color(sheen, lv_color_hex(0x46306E), 0);
    lv_obj_set_style_bg_grad_color(sheen, lv_color_hex(SLOP_CARD), 0);
    lv_obj_set_style_bg_grad_dir(sheen, LV_GRAD_DIR_HOR, 0);
    lv_obj_set_style_bg_opa(sheen, LV_OPA_COVER, 0);
    lv_obj_remove_flag(sheen, LV_OBJ_FLAG_CLICKABLE);

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, sheen);
    lv_anim_set_exec_cb(&a, setX);
    lv_anim_set_values(&a, -70, 320);
    lv_anim_set_duration(&a, 800);
    lv_anim_set_delay(&a, i * 70);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);
  }
  lv_timer_t* t = lv_timer_create(shimmerDone, 1500, ov);
  lv_timer_set_repeat_count(t, 1);
}

static void dotsExec(void* var, int32_t v) {
  if (slop_asleep) return;
  static const char* const kDots[] = {SLOP_BULLET, SLOP_BULLET " " SLOP_BULLET,
                                      SLOP_BULLET " " SLOP_BULLET " " SLOP_BULLET, ""};
  lv_obj_t* l = (lv_obj_t*) var;
  const char* want = kDots[v & 3];
  if (strcmp(lv_label_get_text(l), want) != 0) lv_label_set_text(l, want);
}

void slopTypingDots(lv_obj_t* parent) {
  lv_obj_t* l = lv_label_create(parent);
  lv_label_set_text(l, "");
  lv_obj_set_size(l, 56, LV_SIZE_CONTENT);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(l, &f16, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(SLOP_TEXT_2), 0);
  lv_obj_set_style_bg_color(l, lv_color_hex(SLOP_CARD), 0);
  lv_obj_set_style_bg_opa(l, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(l, 16, 0);
  lv_obj_set_style_pad_ver(l, 4, 0);
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, l);
  lv_anim_set_exec_cb(&a, dotsExec);
  lv_anim_set_values(&a, 0, 3);
  lv_anim_set_duration(&a, 1400);
  lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
  lv_anim_start(&a);
}

void slopEmptyState(lv_obj_t* parent) {
  lv_obj_t* box = lv_obj_create(parent);
  lv_obj_remove_style_all(box);
  lv_obj_set_size(box, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_ver(box, 8, 0);
  lv_obj_remove_flag(box, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t* img = lv_image_create(box);
  lv_image_set_src(img, &slop_wave);
  lv_obj_t* l = lv_label_create(box);
  lv_label_set_text(l, "No messages yet! Start the conversation " E_SPARKLES);
  lv_obj_set_width(l, LV_PCT(90));
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(SLOP_TEXT_2), 0);
}

static int utf8Len(uint8_t c) { return c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4; }

lv_obj_t* slopGradientText(lv_obj_t* parent, const char* text, const lv_font_t* font,
                           uint32_t from, uint32_t to) {
  lv_obj_t* sg = lv_spangroup_create(parent);
  lv_obj_set_style_text_font(sg, font, 0);
  lv_spangroup_set_mode(sg, LV_SPAN_MODE_EXPAND);
  int chars = 0;
  for (const char* p = text; *p; p += utf8Len((uint8_t) *p)) chars++;
  int i = 0;
  for (const char* p = text; *p; i++) {
    int n = utf8Len((uint8_t) *p);
    char one[5] = {0};
    memcpy(one, p, n);
    p += n;
    lv_span_t* span = lv_spangroup_new_span(sg);
    lv_span_set_text(span, one);
    uint8_t mix = chars > 1 ? (uint8_t)(255 - i * 255 / (chars - 1)) : 255;
    lv_style_set_text_color(lv_span_get_style(span),
                            lv_color_mix(lv_color_hex(from), lv_color_hex(to), mix));
  }
  lv_spangroup_refr_mode(sg);
  return sg;
}

lv_obj_t* slopPill(lv_obj_t* parent, const char* text, uint32_t color, lv_opa_t bg_opa) {
  lv_obj_t* l = lv_label_create(parent);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_font(l, &f10, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  lv_obj_set_style_bg_color(l, lv_color_hex(color), 0);
  lv_obj_set_style_bg_opa(l, bg_opa, 0);
  lv_obj_set_style_radius(l, 999, 0);
  lv_obj_set_style_pad_hor(l, 8, 0);
  lv_obj_set_style_pad_ver(l, 2, 0);
  lv_obj_remove_flag(l, LV_OBJ_FLAG_CLICKABLE);
  return l;
}

void slopGradientBg(lv_obj_t* obj, uint32_t from, uint32_t to, lv_grad_dir_t dir) {
  lv_obj_set_style_bg_color(obj, lv_color_hex(from), 0);
  lv_obj_set_style_bg_grad_color(obj, lv_color_hex(to), 0);
  lv_obj_set_style_bg_grad_dir(obj, dir, 0);
  lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
}

static void setTranslateY(void* var, int32_t v) { lv_obj_set_style_translate_y((lv_obj_t*) var, v, 0); }

void slopToastStyle(lv_obj_t* toast, lv_obj_t* label) {
  slopGradientBg(toast, SLOP_VIOLET, SLOP_BLUE, LV_GRAD_DIR_HOR);
  lv_obj_set_style_radius(toast, 999, 0);
  lv_obj_set_style_border_width(toast, 0, 0);
  lv_obj_set_style_pad_hor(toast, 16, 0);
  lv_obj_set_style_pad_ver(toast, 8, 0);
  lv_obj_set_style_shadow_width(toast, 20, 0);
  lv_obj_set_style_shadow_color(toast, lv_color_hex(SLOP_VIOLET), 0);
  lv_obj_set_style_shadow_opa(toast, LV_OPA_60, 0);
  lv_obj_remove_flag(toast, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(toast, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_text_font(label, &f14s, 0);
  lv_obj_set_style_text_color(label, lv_color_white(), 0);
  lv_obj_set_style_max_width(label, 260, 0);
  lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);

  lv_anim_t a;   // bounces in from above
  lv_anim_init(&a);
  lv_anim_set_var(&a, toast);
  lv_anim_set_exec_cb(&a, setTranslateY);
  lv_anim_set_values(&a, -60, 0);
  lv_anim_set_duration(&a, 450);
  lv_anim_set_path_cb(&a, lv_anim_path_overshoot);
  lv_anim_start(&a);
}

const char* slopToastText(const char* text) {
  static const Relabel kToasts[] = {
    {"Setup complete", "Setup complete! " E_PARTY},
    {"Channel added", "Channel added! " E_FIRE},
    {"Flood advert sent", "Advert launched " E_ROCKET},
    {"Zero-hop advert sent", "Advert launched " E_ROCKET},
    {"Thread cleared", "Thread cleared " E_SPARKLES},
  };
  for (const Relabel& r : kToasts) {
    if (strcmp(text, r.from) == 0) return r.to;
  }
  return text;
}

#endif   // UI_SLOP_OS
