// Slop OS gamification: the send mini-game, achievement tracking (rules in
// SlopAchievements.h), unlock toasts and the Achievements screen.
//
// The mini-game is decoration. It opens only after a message has already been
// handed to the radio, never touches the send or its retries, and any key,
// click or tap ends it.

#ifdef UI_SLOP_OS

#include "UICommon.h"
#include "SlopOS.h"
#include "SlopSound.h"

using slopach::Event;

// ------------------------------------------------------------ state + save ----
static slopach::Stats stats = {};
static bool stats_dirty = false;
static unsigned long next_save_at = 0;
static constexpr uint32_t ACH_MAGIC = 0x31414C53;   // "SLA1"
static const char* const ACH_FILE = "/slopach.bin";

static bool game_enabled = true;

static void achSave() {
  File f = SPIFFS.open(ACH_FILE, "w");
  if (!f) return;
  f.write((const uint8_t*) &ACH_MAGIC, sizeof(ACH_MAGIC));
  f.write((const uint8_t*) &stats, sizeof(stats));
  f.close();
  stats_dirty = false;
}

void slopAchLoad() {
  game_enabled = prefReadInt("/slopgame", 1) != 0;
  File f = SPIFFS.open(ACH_FILE, "r");
  if (!f) return;
  uint32_t magic = 0;
  slopach::Stats loaded = {};
  bool ok = f.read((uint8_t*) &magic, sizeof(magic)) == sizeof(magic) && magic == ACH_MAGIC &&
            f.read((uint8_t*) &loaded, sizeof(loaded)) == sizeof(loaded);
  f.close();
  if (ok) stats = loaded;
}

bool slopGameEnabled() { return game_enabled; }
void slopSetGameEnabled(bool on) {
  game_enabled = on;
  prefWriteInt("/slopgame", on ? 1 : 0);
}

// ------------------------------------------------------------ unlock toasts ----
static uint32_t pending_unlocks = 0;
static unsigned long next_unlock_toast = 0;

static void chiptune() {
  if (ui == NULL || ui->nodePrefs() == NULL || ui->nodePrefs()->buzzer_quiet) return;   // Sounds off
  if (soundPcmBusy()) return;
  static const uint16_t notes[] = {1319, 1568, 2093, 2637};
  for (uint16_t f : notes) soundBeep(f, 55);
}

static void showNextUnlock() {
  for (int i = 0; i < slopach::COUNT; i++) {
    if (!(pending_unlocks & (1u << i))) continue;
    pending_unlocks &= ~(1u << i);
    char msg[160];
    snprintf(msg, sizeof(msg), "Achievement unlocked! " E_PARTY "\n%s\nYou're in the top 1%% of mesh innovators",
             slopach::info(i).title);
    ui->showToast(msg);
    chiptune();
    return;
  }
}

void slopAch(slopach::Event e, uint32_t value) {
  slopach::Result r = slopach::record(stats, e, value);
  stats = r.stats;
  stats_dirty = true;
  if (r.newly != 0) {
    pending_unlocks |= r.newly;
    // after whatever toast this event already raised ("Message sent...")
    if (next_unlock_toast < millis() + 2300) next_unlock_toast = millis() + 2300;
    achSave();
  }
}

// ---------------------------------------------------------------- mini-game ----
static lv_obj_t* game = NULL;
static lv_obj_t* game_track = NULL;
static lv_obj_t* game_marker = NULL;
static lv_obj_t* game_title = NULL;
static lv_obj_t* game_hint = NULL;
static lv_timer_t* game_timer = NULL;
static bool game_running = false;   // marker sweeping, waiting for a hit
static constexpr int32_t TRACK_W = 256;
static constexpr int32_t MARKER_W = 8;
static constexpr int32_t SPAN = TRACK_W - MARKER_W;

struct GameCopy { const char* title; const char* verb; };
static const GameCopy kGames[] = {
  {"Hit the perfect transmission window " E_SPARKLES, "Transmission window"},
  {"Boost your packet " E_ROCKET, "Packet boost"},
  {"Optimize the AI routing " E_ROBOT, "Routing optimization"},
  {"Pump the mesh vibes " E_FIRE, "Vibe pump"},
};
static int game_variant = 0;

static void gameClose() {
  if (game_timer != NULL) { lv_timer_delete(game_timer); game_timer = NULL; }
  if (game_marker != NULL) lv_anim_delete(game_marker, NULL);
  if (game != NULL) lv_obj_add_flag(game, LV_OBJ_FLAG_HIDDEN);
  game_running = false;
}

static void gameTimeout(lv_timer_t* t) {
  LV_UNUSED(t);
  game_timer = NULL;   // one-shot: LVGL deletes it
  gameClose();
}

static void closeLater(uint32_t ms) {
  if (game_timer != NULL) lv_timer_delete(game_timer);
  game_timer = lv_timer_create(gameTimeout, ms, NULL);
  lv_timer_set_repeat_count(game_timer, 1);
}

static const char* rankFor(int score) {
  if (score >= 95) return "S-tier. Ship it to prod.";
  if (score >= 80) return "Senior engineer energy.";
  if (score >= 50) return "Solid MVP.";
  if (score >= 20) return "Needs more prompting.";
  return "Hallucinated, but confidently.";
}

void slopGameHit() {
  if (!game_running) return;
  game_running = false;
  lv_anim_delete(game_marker, NULL);
  int score = slopach::gameScore(lv_obj_get_x(game_marker), SPAN);
  lv_label_set_text_fmt(game_title, "%s: %d%% synergy", kGames[game_variant].verb, score);
  lv_label_set_text(game_hint, rankFor(score));
  slopAch(Event::GamePlayed, (uint32_t) score);
  closeLater(1500);
}

void slopGameDismiss() { gameClose(); }

bool slopGameInput(bool select) {
  if (!slopGameActive()) return false;
  if (select && game_running) {
    slopGameHit();
    return true;
  }
  gameClose();
  return false;
}

bool slopGameActive() { return game != NULL && !lv_obj_has_flag(game, LV_OBJ_FLAG_HIDDEN); }

static void game_tap_cb(lv_event_t* e) {
  LV_UNUSED(e);
  if (game_running) slopGameHit();
  else gameClose();
}

static void markerX(void* var, int32_t v) { lv_obj_set_x((lv_obj_t*) var, v); }

static void gameBuild() {
  game = lv_obj_create(lv_layer_top());
  lv_obj_set_size(game, 300, 100);   // under half the screen: the nav keeps the thread
  lv_obj_align(game, LV_ALIGN_BOTTOM_MID, 0, -40);   // above the input row
  lv_obj_set_style_radius(game, 16, 0);
  slopGradientBg(game, SLOP_CARD, 0x3A1F66, LV_GRAD_DIR_VER);
  lv_obj_set_style_border_width(game, 2, 0);
  lv_obj_set_style_border_color(game, lv_color_hex(SLOP_PINK), 0);
  lv_obj_set_style_outline_width(game, 2, 0);
  lv_obj_set_style_outline_color(game, lv_color_hex(SLOP_PURPLE), 0);
  lv_obj_set_style_pad_all(game, 8, 0);
  lv_obj_remove_flag(game, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_event_cb(game, game_tap_cb, LV_EVENT_CLICKED, NULL);
  lv_obj_add_flag(game, LV_OBJ_FLAG_HIDDEN);

  game_title = lv_label_create(game);
  lv_obj_set_style_text_font(game_title, slopFontSemi14(), 0);
  lv_obj_set_style_text_color(game_title, lv_color_hex(SLOP_TEXT), 0);
  lv_obj_align(game_title, LV_ALIGN_TOP_MID, 0, 0);

  game_track = lv_obj_create(game);
  lv_obj_remove_style_all(game_track);
  lv_obj_set_size(game_track, TRACK_W, 18);
  lv_obj_align(game_track, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_style_radius(game_track, 9, 0);
  lv_obj_set_style_bg_color(game_track, lv_color_hex(SLOP_BG), 0);
  lv_obj_set_style_bg_opa(game_track, LV_OPA_COVER, 0);
  lv_obj_remove_flag(game_track, LV_OBJ_FLAG_CLICKABLE);

  lv_obj_t* zone = lv_obj_create(game_track);   // the "perfect window"
  lv_obj_remove_style_all(zone);
  lv_obj_set_size(zone, 40, 18);
  lv_obj_align(zone, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_style_radius(zone, 9, 0);
  slopGradientBg(zone, SLOP_PINK, SLOP_PURPLE, LV_GRAD_DIR_HOR);
  lv_obj_remove_flag(zone, LV_OBJ_FLAG_CLICKABLE);

  game_marker = lv_obj_create(game_track);
  lv_obj_remove_style_all(game_marker);
  lv_obj_set_size(game_marker, MARKER_W, 18);
  lv_obj_set_style_radius(game_marker, 4, 0);
  lv_obj_set_style_bg_color(game_marker, lv_color_hex(SLOP_CYAN), 0);
  lv_obj_set_style_bg_opa(game_marker, LV_OPA_COVER, 0);
  lv_obj_remove_flag(game_marker, LV_OBJ_FLAG_CLICKABLE);

  game_hint = lv_label_create(game);
  lv_obj_set_style_text_font(game_hint, slopFont(11), 0);
  lv_obj_set_style_text_color(game_hint, lv_color_hex(SLOP_TEXT_2), 0);
  lv_obj_align(game_hint, LV_ALIGN_BOTTOM_MID, 0, 0);
}

void slopGameStart() {
  if (!game_enabled || game == NULL || slopGameActive()) return;
  game_variant = (int) lv_rand(0, sizeof(kGames) / sizeof(kGames[0]) - 1);
  lv_label_set_text(game_title, kGames[game_variant].title);
  lv_label_set_text(game_hint, "Enter or click to lock in. Message already sent.");
  lv_obj_set_x(game_marker, 0);
  lv_obj_remove_flag(game, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(game);

  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, game_marker);
  lv_anim_set_exec_cb(&a, markerX);
  lv_anim_set_values(&a, 0, SPAN);
  lv_anim_set_duration(&a, 700);
  lv_anim_set_playback_duration(&a, 700);
  lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
  lv_anim_start(&a);
  game_running = true;
  closeLater(5000);   // nobody played: just go away
}

// ------------------------------------------------------- achievements screen ----
static lv_obj_t* ach_scr = NULL;
static lv_obj_t* ach_summary = NULL;
static lv_obj_t* ach_bar = NULL;
static lv_obj_t* ach_list = NULL;

static void ach_close_cb(lv_event_t* e) {
  LV_UNUSED(e);
  lv_obj_add_flag(ach_scr, LV_OBJ_FLAG_HIDDEN);
}

static void ach_row_cb(lv_event_t* e) {
  int i = (int)(intptr_t) lv_event_get_user_data(e);
  ui->showToast(slopach::isUnlocked(stats, i) ? slopach::info(i).blurb : "Locked. Keep vibing.");
}

static void achRefresh() {
  lv_label_set_text_fmt(ach_summary,
                        "Level %u  " SLOP_BULLET "  %u XP  " SLOP_BULLET "  %d/%d unlocked\nAI Synergy Score: %u",
                        (unsigned) slopach::level(stats.xp), (unsigned) stats.xp, slopach::unlockedCount(stats),
                        slopach::COUNT, (unsigned) slopach::synergyScore(stats));
  lv_bar_set_value(ach_bar, (int32_t) slopach::levelProgressPct(stats.xp), LV_ANIM_OFF);

  lv_obj_clean(ach_list);
  for (int i = 0; i < slopach::COUNT; i++) {
    bool got = slopach::isUnlocked(stats, i);
    lv_obj_t* row = lv_obj_create(ach_list);
    lv_obj_set_size(row, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_style_radius(row, 12, 0);
    lv_obj_set_style_bg_color(row, lv_color_hex(SLOP_CARD), 0);
    lv_obj_set_style_border_width(row, got ? 2 : 1, 0);
    lv_obj_set_style_border_color(row, lv_color_hex(got ? SLOP_GOLD : 0xFFFFFF), 0);
    lv_obj_set_style_border_opa(row, got ? LV_OPA_COVER : 0x1A, 0);
    lv_obj_set_style_pad_all(row, 6, 0);
    lv_obj_set_style_pad_row(row, 2, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);   // the trackball can land on it, so the list scrolls
    lv_obj_add_event_cb(row, ach_row_cb, LV_EVENT_CLICKED, (void*)(intptr_t) i);

    lv_obj_t* t = lv_label_create(row);
    lv_label_set_text_fmt(t, "%s %s", got ? LV_SYMBOL_OK : LV_SYMBOL_EYE_CLOSE, slopach::info(i).title);
    lv_obj_set_style_text_color(t, lv_color_hex(got ? SLOP_GOLD : SLOP_TEXT_2), 0);
    lv_obj_t* b = lv_label_create(row);
    lv_label_set_text(b, got ? slopach::info(i).blurb : "Locked");
    lv_obj_set_width(b, LV_PCT(100));
    lv_label_set_long_mode(b, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(b, slopFont(11), 0);
    lv_obj_set_style_text_color(b, lv_color_hex(got ? SLOP_TEXT : SLOP_TEXT_2), 0);
  }
}

static void achScreenBuild() {
  ach_scr = lv_obj_create(lv_layer_top());
  lv_obj_set_size(ach_scr, 320, 240);
  lv_obj_set_style_bg_color(ach_scr, lv_color_hex(SLOP_BG), 0);
  lv_obj_set_style_bg_opa(ach_scr, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(ach_scr, 0, 0);
  lv_obj_set_style_radius(ach_scr, 0, 0);
  lv_obj_set_style_pad_all(ach_scr, 8, 0);
  lv_obj_remove_flag(ach_scr, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(ach_scr, LV_OBJ_FLAG_HIDDEN);

  lv_obj_t* title = slopGradientText(ach_scr, "Achievements", slopFont(18), SLOP_GOLD, SLOP_PINK);
  lv_obj_align(title, LV_ALIGN_TOP_LEFT, 0, 2);

  lv_obj_t* close = lv_button_create(ach_scr);
  lv_obj_set_size(close, 80, 28);
  lv_obj_align(close, LV_ALIGN_TOP_RIGHT, 0, 0);
  lv_obj_add_event_cb(close, ach_close_cb, LV_EVENT_CLICKED, NULL);
  lv_obj_t* cl = lv_label_create(close);
  lv_label_set_text(cl, LV_SYMBOL_CLOSE " Close");
  lv_obj_center(cl);

  ach_summary = lv_label_create(ach_scr);
  lv_obj_set_width(ach_summary, 304);
  lv_obj_set_style_text_font(ach_summary, slopFont(12), 0);
  lv_obj_align(ach_summary, LV_ALIGN_TOP_LEFT, 0, 34);

  ach_bar = lv_bar_create(ach_scr);
  lv_obj_set_size(ach_bar, 304, 6);
  lv_obj_align(ach_bar, LV_ALIGN_TOP_LEFT, 0, 68);
  lv_bar_set_range(ach_bar, 0, 100);

  ach_list = lv_obj_create(ach_scr);
  lv_obj_remove_style_all(ach_list);
  lv_obj_set_size(ach_list, 304, 240 - 16 - 80);
  lv_obj_align(ach_list, LV_ALIGN_TOP_LEFT, 0, 80);
  lv_obj_set_flex_flow(ach_list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(ach_list, 6, 0);
  lv_obj_set_scroll_dir(ach_list, LV_DIR_VER);
}

void slopAchOpen() {
  if (ach_scr == NULL) return;
  achRefresh();
  lv_obj_scroll_to_y(ach_list, 0, LV_ANIM_OFF);
  lv_obj_remove_flag(ach_scr, LV_OBJ_FLAG_HIDDEN);
}

void slopGameBuild() {
  gameBuild();
  achScreenBuild();
}

// --------------------------------------------------------------------- loop ----
void slopAchTick() {
  if (pending_unlocks != 0 && millis() > next_unlock_toast) {
    showNextUnlock();
    next_unlock_toast = millis() + 2600;
  }
  if (stats_dirty && millis() > next_save_at) {   // keys and XP: at most every 20 s
    achSave();
    next_save_at = millis() + 20000;
  }
}

#endif   // UI_SLOP_OS
