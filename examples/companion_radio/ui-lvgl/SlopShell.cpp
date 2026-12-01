// Slop OS shell: the 5-tab bar (Lucide icons in tinted circles, a pulsing
// glow ring on the active one), the AI dashboard tab, the top bar, the boot
// screen and the always-on encryption badge. See SlopOS.h.

#ifdef UI_SLOP_OS

#include "UICommon.h"
#include "SlopOS.h"

LV_IMAGE_DECLARE(slop_blob);
LV_IMAGE_DECLARE(slop_splash);
LV_FONT_DECLARE(slop_lucide_14);

// ---------------------------------------------------------------- tab bar ----
struct TabDeco { const char* glyph; uint32_t tint; };
static const TabDeco kTabs[5] = {
  {"\xEE\x90\x97", SLOP_PINK},      // U+E417 sparkles (AI)
  {"\xEE\x84\x9A", SLOP_VIOLET},    // U+E11A message-circle (chat)
  {"\xEE\x90\x89", SLOP_CYAN},      // U+E409 radio-tower (nodes)
  {"\xEE\x84\x94", SLOP_BLUE},      // U+E114 map
  {"\xEE\x85\x98", SLOP_EMERALD},   // U+E158 settings
};
static lv_obj_t* tab_circles[5];

static lv_obj_t* tabButton(lv_obj_t* tv, uint32_t i) {
  lv_obj_t* bar = lv_tabview_get_tab_bar(tv);
  return bar != NULL ? lv_obj_get_child(bar, (int32_t) i) : NULL;
}

void slopBuildTabBar(lv_obj_t* tv) {
  lv_obj_t* bar = lv_tabview_get_tab_bar(tv);
  lv_obj_set_style_bg_color(bar, lv_color_hex(SLOP_CARD), 0);
  lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
  lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_TOP, 0);
  lv_obj_set_style_border_width(bar, 1, 0);
  lv_obj_set_style_border_color(bar, lv_color_white(), 0);
  lv_obj_set_style_border_opa(bar, 0x1A, 0);
  for (uint32_t i = 0; i < 5; i++) {
    lv_obj_t* btn = tabButton(tv, i);
    if (btn == NULL) continue;
    lv_obj_set_style_pad_all(btn, 0, 0);
    // the theme marks the active tab with a thick border, which pushed the
    // icon down over its label; the glow ring marks it instead
    lv_obj_set_style_border_width(btn, 0, LV_STATE_CHECKED);
    lv_obj_set_style_pad_all(btn, 0, LV_STATE_CHECKED);
    lv_obj_set_style_border_width(btn, 0, LV_STATE_FOCUS_KEY);
    lv_obj_t* lbl = lv_obj_get_child(btn, 0);   // stays child 0: the unread badge edits it
    lv_obj_set_style_text_font(lbl, slopFont(10), 0);
    lv_obj_set_width(lbl, 60);
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(lbl, LV_ALIGN_BOTTOM_MID, 0, -3);

    lv_obj_t* circle = lv_obj_create(btn);
    lv_obj_remove_style_all(circle);
    lv_obj_set_size(circle, 26, 26);
    lv_obj_align(circle, LV_ALIGN_TOP_MID, 0, 3);
    lv_obj_set_style_radius(circle, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(circle, lv_color_hex(kTabs[i].tint), 0);
    lv_obj_set_style_bg_opa(circle, LV_OPA_40, 0);
    lv_obj_set_style_border_opa(circle, LV_OPA_TRANSP, 0);
    lv_obj_set_style_shadow_opa(circle, LV_OPA_TRANSP, 0);
    lv_obj_remove_flag(circle, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(circle, LV_OBJ_FLAG_SCROLLABLE);
    tab_circles[i] = circle;
    if (i == SLOP_TAB_HOME) {   // the AI tab is "premium": secondary gradient
      slopGradientBg(btn, SLOP_PINK, SLOP_PURPLE, LV_GRAD_DIR_VER);
      lv_obj_set_style_bg_opa(btn, LV_OPA_40, 0);
    }

    // 1.5 px Lucide strokes at 14 px, in secondary gray: a smudge
    lv_obj_t* icon = lv_label_create(circle);
    lv_label_set_text(icon, kTabs[i].glyph);
    lv_obj_set_style_text_font(icon, &slop_lucide_14, 0);
    lv_obj_set_style_text_color(icon, lv_color_hex(SLOP_TEXT_2), 0);
    lv_obj_center(icon);
  }
}

static void ringTo(uint32_t active) {
  for (uint32_t i = 0; i < 5; i++) {
    if (tab_circles[i] == NULL) continue;
    lv_anim_delete(tab_circles[i], NULL);
    lv_obj_set_style_border_opa(tab_circles[i], LV_OPA_TRANSP, 0);
    lv_obj_set_style_shadow_opa(tab_circles[i], LV_OPA_TRANSP, 0);
  }
  if (active < 5 && tab_circles[active] != NULL) slopPulse(tab_circles[active], SLOP_CYAN);
}

void slopSetChatsBadge(lv_obj_t* tv, int unread) {
  lv_obj_t* btn = tabButton(tv, SLOP_TAB_CHATS);
  lv_obj_t* lbl = btn != NULL ? lv_obj_get_child(btn, 0) : NULL;
  if (lbl == NULL) return;
  if (unread > 0) lv_label_set_text_fmt(lbl, "Chat (%d)", unread);
  else lv_label_set_text(lbl, "Chat");
}

void slopTabChanged(lv_obj_t* tv) {
  uint32_t active = lv_tabview_get_tab_active(tv);
  ringTo(active);
  lv_obj_t* page = lv_obj_get_child(lv_tabview_get_content(tv), (int32_t) active);
  if (page == NULL) return;
  slopTranslateIn(page);   // slide-in on every screen transition
  if (active == SLOP_TAB_CONTACTS) slopShimmer(page, 32);   // below the filter chips
  if (active == SLOP_TAB_HOME) slopDashboardRefresh(true);
}

// ------------------------------------------------------------- top bar ----
// signal (last packet's RSSI), battery: real numbers, never animated
void slopStatusBar(lv_obj_t* left, lv_obj_t* right, const char* clock, int batt_pct, bool charging) {
  lv_label_set_text(left, clock);
  const char* bsym = charging ? LV_SYMBOL_CHARGE
                   : batt_pct > 80 ? LV_SYMBOL_BATTERY_FULL
                   : batt_pct > 55 ? LV_SYMBOL_BATTERY_3
                   : batt_pct > 30 ? LV_SYMBOL_BATTERY_2
                   : batt_pct > 10 ? LV_SYMBOL_BATTERY_1 : LV_SYMBOL_BATTERY_EMPTY;
  int rssi = (int) radio_driver.getLastRSSI();
  if (rssi < 0) lv_label_set_text_fmt(right, "%d dBm  %s %d%%", rssi, bsym, batt_pct);
  else lv_label_set_text_fmt(right, "%s %d%%", bsym, batt_pct);
}

// ------------------------------------------------------------ dashboard ----
static struct {
  lv_obj_t* tabview;
  lv_obj_t* node_count;
  lv_obj_t* stat_val[3];
  lv_obj_t* health_pct;
  lv_obj_t* health_bar;
  lv_obj_t* rssi;
  lv_obj_t* insight;
} dash;

static const char* const kStatFmt[3] = {"%d", "%d", "%dm"};

static lv_obj_t* glassCard(lv_obj_t* parent, int32_t w) {
  lv_obj_t* c = lv_obj_create(parent);
  lv_obj_set_size(c, w, LV_SIZE_CONTENT);
  lv_obj_set_style_bg_color(c, lv_color_hex(SLOP_CARD), 0);
  lv_obj_set_style_bg_opa(c, 190, 0);   // "glass": the blobs show through
  lv_obj_set_style_radius(c, 16, 0);
  lv_obj_set_style_border_width(c, 1, 0);
  lv_obj_set_style_border_color(c, lv_color_white(), 0);
  lv_obj_set_style_border_opa(c, 0x1A, 0);
  lv_obj_set_style_shadow_width(c, 24, 0);
  lv_obj_set_style_shadow_offset_y(c, 8, 0);
  lv_obj_set_style_shadow_color(c, lv_color_black(), 0);
  lv_obj_set_style_shadow_opa(c, LV_OPA_60, 0);
  lv_obj_set_style_pad_all(c, 24, 0);   // 24 px padding, on a 320 px screen
  lv_obj_set_style_pad_row(c, 4, 0);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(c, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_remove_flag(c, LV_OBJ_FLAG_SCROLLABLE);
  return c;
}

static lv_obj_t* label(lv_obj_t* parent, const char* text, const lv_font_t* font, uint32_t color) {
  lv_obj_t* l = lv_label_create(parent);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  return l;
}

// truncate to one line with "...": LONG_DOT only cuts at the label's height
static void oneLine(lv_obj_t* l) {
  lv_obj_set_width(l, LV_PCT(100));
  lv_obj_set_height(l, lv_font_get_line_height(lv_obj_get_style_text_font(l, 0)));
  lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
}

static lv_obj_t* sectionLabel(lv_obj_t* parent, const char* caps) {
  lv_obj_t* l = label(parent, caps, slopFont(10), SLOP_TEXT_2);
  lv_obj_set_style_text_letter_space(l, 4, 0);   // M E S H  S T A T U S
  return l;
}

static void blobDrift(void* var, int32_t v) {
  // whole pixels only, two at a time: the blob creeps instead of redrawing every frame
  lv_obj_t* b = (lv_obj_t*) var;
  if (LV_ABS(lv_obj_get_x(b) - v) < 2) return;
  lv_obj_set_x(b, v);
}

static void addBlob(lv_obj_t* page, uint32_t color, int32_t x, int32_t y, uint32_t period) {
  lv_obj_t* b = lv_image_create(page);
  lv_image_set_src(b, &slop_blob);
  lv_image_set_scale(b, 384);
  lv_obj_set_style_image_recolor(b, lv_color_hex(color), 0);
  lv_obj_set_style_image_recolor_opa(b, LV_OPA_COVER, 0);
  lv_obj_add_flag(b, LV_OBJ_FLAG_FLOATING);
  lv_obj_remove_flag(b, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_pos(b, x, y);

  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, b);
  lv_anim_set_exec_cb(&a, blobDrift);
  lv_anim_set_values(&a, x, x + 60);
  lv_anim_set_duration(&a, period);
  lv_anim_set_playback_duration(&a, period);
  lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
  lv_anim_start(&a);
}

static void insight_cb(lv_event_t* e) {
  LV_UNUSED(e);
  ui->showToast(E_ROBOT " Regenerating insights... " E_SPARKLES);
  slopDashboardRefresh(true);
}
static void ultra_cb(lv_event_t* e) {
  LV_UNUSED(e);
  ui->showToast(E_ZAP " Already at maximum ultra " E_ZAP);
}
static void get_started_cb(lv_event_t* e) {
  LV_UNUSED(e);
  lv_tabview_set_active(dash.tabview, SLOP_TAB_CHATS, LV_ANIM_OFF);
  lv_obj_send_event(dash.tabview, LV_EVENT_VALUE_CHANGED, NULL);   // same path as tapping the tab
}

// Hot takes: rotating shade, aimed at the whole genre (and at ourselves), never
// at anyone in particular.
static const char* const kHotTakes[] = {
  "This is why you can't buy RAM.",
  "Made by someone's dad who became a firmware developer after 20 years in real estate.",
  "Now with 40% more features nobody asked for.",
  "Benchmarked against nothing. Still winning.",
  "Our roadmap is vibes and a poll in the group chat.",
  "Every feature request merged. None of them reviewed.",
  "The AI is three if-statements in a trench coat.",
  "Other firmwares have features. We have gradients.",
  "Your battery called. It wants a divorce.",
  "If it compiles, it ships.",
  "Seed round pending. Please send packets.",
  "Changelog: fixed bugs, added bugs, renamed bugs.",
  "Disrupting the radio spectrum, one blob at a time.",
  "Ask about our enterprise tier (there is no enterprise tier).",
};
static constexpr int HOT_TAKES = sizeof(kHotTakes) / sizeof(kHotTakes[0]);
static lv_obj_t* hot_take = NULL;
static int hot_take_idx = 0;

static void hotTakeNext(lv_timer_t* t) {
  LV_UNUSED(t);
  if (hot_take == NULL || slopIsAsleep()) return;   // nobody is looking
  if (lv_tabview_get_tab_active(dash.tabview) != SLOP_TAB_HOME) return;
  hot_take_idx = (hot_take_idx + 1) % HOT_TAKES;
  lv_label_set_text(hot_take, kHotTakes[hot_take_idx]);
}

static void buildHeader(lv_obj_t* page) {
  lv_obj_t* row = lv_obj_create(page);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(row, 6, 0);
  slopGradientText(row, SLOP_APP_NAME " " E_SPARKLES, slopFont(24), SLOP_VIOLET, SLOP_BLUE);
  slopPill(row, "BETA " E_SPARKLES, SLOP_BETA, LV_OPA_20);

  lv_obj_t* hero = label(page, "Stay Connected.\nAnywhere. " E_SPARKLES, slopFont(20), SLOP_TEXT);
  lv_obj_set_width(hero, LV_PCT(100));

  lv_obj_t* take_card = glassCard(page, 300);
  lv_obj_set_style_pad_all(take_card, 10, 0);
  lv_obj_set_style_border_color(take_card, lv_color_hex(SLOP_GOLD), 0);
  lv_obj_set_style_border_opa(take_card, LV_OPA_60, 0);
  label(take_card, "HOT TAKE", slopFont(10), SLOP_GOLD);
  hot_take_idx = (int) lv_rand(0, HOT_TAKES - 1);
  hot_take = label(take_card, kHotTakes[hot_take_idx], slopFont(13), SLOP_TEXT);
  lv_obj_set_width(hot_take, LV_PCT(100));
  lv_label_set_long_mode(hot_take, LV_LABEL_LONG_WRAP);
  lv_timer_create(hotTakeNext, 7000, NULL);

  // the node count: 48 px bold, a third of the screen, "gradient" (solid purple)
  dash.node_count = label(page, "0", slopFont(48), SLOP_VIOLET);
  label(page, "nodes in your mesh", slopFont(11), SLOP_TEXT_2);
}

static void buildStats(lv_obj_t* page) {
  sectionLabel(page, "MESH STATUS");
  lv_obj_t* row = lv_obj_create(page);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, 300, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(row, 12, 0);   // only 12 px between cards
  static const char* const kNames[3] = {"Nodes Online", "Msgs Exchanged", "Uptime"};
  static const char* const kTrend[3] = {"vibes: high", "synergy: max", "grindset"};   // jokes, not data
  for (int i = 0; i < 3; i++) {
    lv_obj_t* card = glassCard(row, 92);   // 92 - 2 x 24 = 44 px for text
    lv_obj_t* name = label(card, kNames[i], slopFont(13), SLOP_TEXT_2);
    oneLine(name);   // "Nod...", "Msg...", "Upt..."
    dash.stat_val[i] = label(card, "0", slopFont(24), SLOP_TEXT);
    lv_obj_t* trend = label(card, kTrend[i], slopFontLight(), SLOP_TEXT_2);
    oneLine(trend);
    lv_obj_set_style_text_opa(trend, LV_OPA_50, 0);   // subtle. invisible, really
  }
}

static void buildHealth(lv_obj_t* page) {
  lv_obj_t* card = glassCard(page, 300);
  label(card, "Mesh Health " E_PURPLE_HEART, slopFont(18), SLOP_VIOLET);   // "gradient" text
  dash.health_pct = label(card, "0%", slopFont(28), SLOP_TEXT);
  label(card, "of your nodes heard in the last 24 h", slopFont(11), SLOP_TEXT_2);   // what the % really is
  dash.health_bar = lv_bar_create(card);
  lv_obj_set_size(dash.health_bar, LV_PCT(100), 8);
  lv_bar_set_range(dash.health_bar, 0, 100);

  lv_obj_t* online = lv_obj_create(card);
  lv_obj_remove_style_all(online);
  lv_obj_set_size(online, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(online, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(online, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(online, 8, 0);
  lv_obj_set_style_pad_ver(online, 6, 0);
  lv_obj_t* dot = lv_obj_create(online);
  lv_obj_remove_style_all(dot);
  lv_obj_set_size(dot, 8, 8);
  lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(dot, lv_color_hex(SLOP_CYAN), 0);
  lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
  slopPulse(dot, SLOP_CYAN);
  label(online, E_CHECK " Online: all systems operational", slopFont(11), SLOP_EMERALD);
  dash.rssi = label(card, "RSSI --- dBm", slopFontMono(), SLOP_TEXT_2);
}

static void buildInsights(lv_obj_t* page) {
  lv_obj_t* card = glassCard(page, 300);
  // gradient border, faked: pink border inside a purple outline
  lv_obj_set_style_border_width(card, 2, 0);
  lv_obj_set_style_border_color(card, lv_color_hex(SLOP_PINK), 0);
  lv_obj_set_style_border_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_outline_width(card, 2, 0);
  lv_obj_set_style_outline_color(card, lv_color_hex(SLOP_PURPLE), 0);
  lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(card, insight_cb, LV_EVENT_CLICKED, NULL);

  lv_obj_t* title = slopPill(card, "AI INSIGHTS", SLOP_TEXT, LV_OPA_TRANSP);
  slopGradientBg(title, SLOP_PINK, SLOP_PURPLE, LV_GRAD_DIR_HOR);   // secondary: "premium"
  lv_obj_set_style_text_letter_space(title, 2, 0);
  dash.insight = label(card, "", slopFont(12), SLOP_TEXT);
  lv_obj_set_width(dash.insight, LV_PCT(100));
  lv_label_set_long_mode(dash.insight, LV_LABEL_LONG_WRAP);
}

static void buildFooter(lv_obj_t* page) {
  lv_obj_t* ultra = lv_button_create(page);
  lv_obj_set_size(ultra, LV_SIZE_CONTENT, 30);
  slopGradientBg(ultra, SLOP_GOLD, SLOP_PINK, LV_GRAD_DIR_HOR);   // gold: extra premium
  lv_obj_add_event_cb(ultra, ultra_cb, LV_EVENT_CLICKED, NULL);
  lv_obj_t* ul = label(ultra, "Ultra Performance Mode: ON", slopFont(11), 0xFFFFFF);
  lv_obj_center(ul);

  lv_obj_t* go = lv_button_create(page);
  lv_obj_set_size(go, 200, 40);
  lv_obj_add_event_cb(go, get_started_cb, LV_EVENT_CLICKED, NULL);
  lv_obj_t* gl = label(go, "Get Started", slopFontSemi14(), 0xFFFFFF);
  lv_obj_center(gl);

  lv_obj_t* ach = lv_button_create(page);
  lv_obj_set_size(ach, 200, 36);
  slopGradientBg(ach, SLOP_GOLD, SLOP_PINK, LV_GRAD_DIR_HOR);
  lv_obj_add_event_cb(ach, [](lv_event_t*) { slopAchOpen(); }, LV_EVENT_CLICKED, NULL);
  lv_obj_t* al = label(ach, "Achievements", slopFontSemi14(), 0xFFFFFF);
  lv_obj_center(al);

  label(page, SLOP_VERSION " " SLOP_BULLET " Made with " E_PURPLE_HEART, slopFont(11), SLOP_TEXT_2);
  label(page, "Not affiliated with anyone who knows what they're doing.", slopFont(10), SLOP_TEXT_2);
}

void slopBuildDashboard(lv_obj_t* page, lv_obj_t* tv) {
  dash.tabview = tv;
  lv_obj_add_flag(page, LV_OBJ_FLAG_USER_1);   // built here: the polish pass leaves it alone
  lv_obj_set_style_pad_hor(page, 10, 0);
  lv_obj_set_style_pad_ver(page, 12, 0);
  lv_obj_set_flex_flow(page, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(page, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_row(page, 12, 0);
  lv_obj_set_scrollbar_mode(page, LV_SCROLLBAR_MODE_OFF);

  // two out-of-focus blobs drift behind it all
  addBlob(page, SLOP_VIOLET, -40, -10, 9000);
  addBlob(page, SLOP_BLUE, 150, 60, 12000);

  buildHeader(page);
  buildStats(page);
  buildHealth(page);
  buildInsights(page);
  buildFooter(page);
}

static int countMessages() {
  static uint8_t keys[24][6];
  int threads = chatStoreThreads(keys, 24);
  int total = 0;
  for (int t = 0; t < threads; t++) {
    for (int k = 0; k < CHAT_STORE_SIZE && chatStoreGet(keys[t], k) != NULL; k++) total++;
  }
  return total;
}

static void countNodes(int* total, int* heard_day) {
  *total = 0;
  *heard_day = 0;
  uint32_t now = rtc_clock.getCurrentTime();
  for (int idx = MAX_ANON_CONTACTS; idx < the_mesh.getTotalContactSlots(); idx++) {
    ContactInfo c;
    if (!the_mesh.getContactByIdx(idx, c)) break;
    if (c.name[0] == 0) continue;
    (*total)++;
    if (c.last_advert_timestamp > 0 && now - c.last_advert_timestamp < 86400) (*heard_day)++;
  }
}

static void setNumber(lv_obj_t* l, int32_t v, const char* fmt, bool animate) {
  if (animate) slopCountUp(l, v, fmt);
  else if (lv_anim_get(l, NULL) == NULL) lv_label_set_text_fmt(l, fmt, (int) v);
}

void slopDashboardRefresh(bool animate) {
  if (dash.node_count == NULL) return;
  int nodes, heard;
  countNodes(&nodes, &heard);
  int msgs = countMessages();
  int uptime_min = (int)(millis() / 60000);
  int health = nodes > 0 ? heard * 100 / nodes : 0;   // the hype is in the copy, not the number

  setNumber(dash.node_count, nodes, "%d", animate);
  int32_t stats[3] = {heard, msgs, uptime_min};
  for (int i = 0; i < 3; i++) setNumber(dash.stat_val[i], stats[i], kStatFmt[i], animate);
  setNumber(dash.health_pct, health, "%d%%", animate);
  lv_bar_set_value(dash.health_bar, health, animate ? LV_ANIM_ON : LV_ANIM_OFF);
  lv_label_set_text_fmt(dash.rssi, "RSSI %d dBm  SNR %d dB", (int) radio_driver.getLastRSSI(),
                        (int) radio_driver.getLastSNR());
  lv_label_set_text_fmt(dash.insight,
                        E_STAR " Your mesh is thriving! %d nodes are vibing and %d messages have "
                        "been exchanged. Engagement is off the charts. Consider sending more "
                        "messages to boost synergy " E_SPARKLES,
                        nodes, msgs);
}

// ------------------------------------------------------------ overlays ----
lv_obj_t* slopTabview() { return dash.tabview; }

// Encryption badge. It sits in the top bar and the chat header, where there is
// room for it, rather than floating over every screen's title.
lv_obj_t* slopE2eeBadge(lv_obj_t* parent) {
  lv_obj_t* badge = slopPill(parent, "E2EE", SLOP_BG, LV_OPA_40);
  lv_obj_set_style_text_color(badge, lv_color_white(), 0);
  lv_obj_align(badge, LV_ALIGN_CENTER, 0, 0);
  return badge;
}

void slopBuildOverlays(lv_obj_t* map_page) {
  lv_obj_t* gm = slopPill(map_page, "Global Mesh", SLOP_BLUE, LV_OPA_40);
  lv_obj_set_style_text_color(gm, lv_color_white(), 0);
  lv_obj_add_flag(gm, LV_OBJ_FLAG_FLOATING);
  lv_obj_align(gm, LV_ALIGN_BOTTOM_MID, 0, -4);

  lv_timer_t* t = lv_timer_create([](lv_timer_t*) { slopDashboardRefresh(true); }, 2600, NULL);
  lv_timer_set_repeat_count(t, 1);   // count-up once the boot screen lifts
#ifdef SLOP_SNAPSHOT_TOUR
  slopTourStart();
#endif
}

// ---------------------------------------------------------- boot screen ----
void slopBuildSplash(lv_obj_t* splash, const char* version) {
  lv_obj_add_flag(splash, LV_OBJ_FLAG_USER_1);
  lv_obj_set_style_pad_all(splash, 0, 0);
  lv_obj_t* art = lv_image_create(splash);
  lv_image_set_src(art, &slop_splash);
  lv_obj_align(art, LV_ALIGN_CENTER, 0, 0);

  lv_obj_t* beta = slopPill(splash, "BETA " E_SPARKLES, SLOP_BETA, LV_OPA_60);
  lv_obj_set_style_text_color(beta, lv_color_white(), 0);
  lv_obj_align(beta, LV_ALIGN_TOP_RIGHT, -6, 6);

  // fake loader: the firmware is already up, this just looks busy
  lv_obj_t* strip = lv_obj_create(splash);
  lv_obj_remove_style_all(strip);
  lv_obj_set_size(strip, 320, 30);
  lv_obj_align(strip, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_set_style_bg_color(strip, lv_color_hex(SLOP_BG), 0);
  lv_obj_set_style_bg_opa(strip, LV_OPA_70, 0);
  lv_obj_t* msg = lv_label_create(strip);
  lv_label_set_text_fmt(msg, E_ROCKET " Downloading more RAM... " E_ROBOT "   %s", version);
  lv_obj_set_style_text_font(msg, slopFont(10), 0);
  lv_obj_set_style_text_color(msg, lv_color_white(), 0);
  lv_obj_align(msg, LV_ALIGN_TOP_MID, 0, 3);
  lv_obj_t* bar = lv_bar_create(strip);
  lv_obj_set_size(bar, 220, 5);
  lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, -5);
  lv_obj_set_style_anim_duration(bar, 2200, 0);
  lv_bar_set_value(bar, 100, LV_ANIM_ON);
}

void slopContactId(lv_obj_t* detail_scr, const uint8_t* pub_key) {
  static lv_obj_t* id_lbl = NULL;
  if (id_lbl == NULL) {
    id_lbl = lv_label_create(detail_scr);
    lv_obj_set_style_text_font(id_lbl, slopFontMono(), 0);   // looks technical
    lv_obj_set_style_text_color(id_lbl, lv_color_hex(SLOP_CYAN), 0);
    lv_obj_align(id_lbl, LV_ALIGN_TOP_RIGHT, 0, 2);
  }
  lv_label_set_text_fmt(id_lbl, "0x%02X%02X%02X%02X", pub_key[0], pub_key[1], pub_key[2], pub_key[3]);
}

#endif   // UI_SLOP_OS
