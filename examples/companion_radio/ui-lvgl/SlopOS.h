#pragma once

// Slop OS: an opt-in, deliberately over-the-top "vibe-coded" skin for the
// LVGL UI (-D UI_SLOP_OS=1, env LilyGo_TDeck_slop_lvgl). The mesh firmware and
// every screen's behaviour stay the same; only the look goes full slop.
// Without the flag this header is empty and SlopOS*.cpp compile to nothing.

#ifdef UI_SLOP_OS

#include <lvgl.h>
#include <stdint.h>
#include "SlopAchievements.h"

#define SLOP_APP_NAME "Slop OS"
#define SLOP_VERSION  "v3.0.0-ultra"

// Palette, sampled from the boot screen art (slop/splash.jpg): the median of
// its saturated pixels per hue band, and of its darkest ones for the background.
#define SLOP_VIOLET   0xBA63E5   // primary gradient start: neon violet
#define SLOP_BLUE     0x53ADE3   // primary gradient end: sky-blue glow
#define SLOP_PINK     0xE566D9   // secondary gradient start: hot magenta
#define SLOP_PURPLE   0x8964E4   // secondary gradient end
#define SLOP_GOLD     0xEEBD75   // the wizard's and the lion's gold
#define SLOP_BG       0x1B072F   // deep indigo space, never true black
#define SLOP_CARD     0x2C194C
#define SLOP_CYAN     0x62D7F1   // accent glow: the window frame's neon
#define SLOP_EMERALD  0x10B981   // every green check (the art has no green to spare)
#define SLOP_TEXT     0xEAE4F6
#define SLOP_TEXT_2   0x8A8CBD   // unreadable in sunlight, as designed
#define SLOP_BETA     0xBA63E5

// Emoji. The fonts carry none of these, so LVGL draws its placeholder box.
#define E_ROCKET       "\xF0\x9F\x9A\x80"   // U+1F680
#define E_SPARKLES     "\xE2\x9C\xA8"       // U+2728
#define E_LOCK         "\xF0\x9F\x94\x92"   // U+1F512
#define E_ZAP          "\xE2\x9A\xA1"       // U+26A1
#define E_SATELLITE    "\xF0\x9F\x93\xA1"   // U+1F4E1
#define E_GLOBE        "\xF0\x9F\x8C\x90"   // U+1F310
#define E_ROBOT        "\xF0\x9F\xA4\x96"   // U+1F916
#define E_SPEECH       "\xF0\x9F\x92\xAC"   // U+1F4AC
#define E_PARTY        "\xF0\x9F\x8E\x89"   // U+1F389
#define E_FIRE         "\xF0\x9F\x94\xA5"   // U+1F525
#define E_PURPLE_HEART "\xF0\x9F\x92\x9C"   // U+1F49C
#define E_CHECK        "\xE2\x9C\x85"       // U+2705
#define E_STAR         "\xF0\x9F\x8C\x9F"   // U+1F31F
#define SLOP_BULLET    "\xE2\x80\xA2"       // U+2022 (this one is in the font)

// tab order on the slop build (the AI dashboard is tab 0)
enum SlopTab { SLOP_TAB_HOME = 0, SLOP_TAB_CHATS, SLOP_TAB_CONTACTS, SLOP_TAB_MAP, SLOP_TAB_SETTINGS };

// ---- fonts (SlopOS.cpp) ----
const lv_font_t* slopFont(int px);    // 10 11 12 13 14 16 20 regular; 18 24 28 32 semibold; 48 bold digits
const lv_font_t* slopFontSemi14();
const lv_font_t* slopFontLight();     // 300 weight, 11 px: "subtle" captions
const lv_font_t* slopFontMono();      // JetBrains Mono 12: node IDs, RSSI

// ---- theme + whole-tree polish (SlopOS.cpp) ----
void slopThemeInstall(lv_display_t* disp);     // right after lv_theme_default_init
void slopPolishTree(lv_obj_t* settings_tab);   // after every screen is built: cards, icons, copy
void slopSetAsleep(bool asleep);               // screen off: animations stop drawing
bool slopIsAsleep();
void slopPulse(lv_obj_t* obj, uint32_t color); // glow ring that breathes in and out
void slopSlideIn(lv_obj_t* obj);               // screen transition
void slopWatchPanels();                        // every full-screen panel slides in, random font size
void slopTranslateIn(lv_obj_t* obj);           // tab transition (cheaper, translate only)
void slopCountUp(lv_obj_t* label, int32_t target, const char* fmt);
void slopConfetti();
void slopShimmer(lv_obj_t* page, int32_t top);   // fake 1.5 s skeleton loader
void slopTypingDots(lv_obj_t* parent);           // "..." that is always typing
void slopEmptyState(lv_obj_t* parent);           // waving at a satellite
lv_obj_t* slopGradientText(lv_obj_t* parent, const char* text, const lv_font_t* font,
                           uint32_t from, uint32_t to);
lv_obj_t* slopPill(lv_obj_t* parent, const char* text, uint32_t color, lv_opa_t bg_opa);
void slopGradientBg(lv_obj_t* obj, uint32_t from, uint32_t to, lv_grad_dir_t dir);
void slopToastStyle(lv_obj_t* toast, lv_obj_t* label);
const char* slopToastText(const char* text);   // copy upgrades ("Setup complete" -> "...! 🎉")

// ---- shell, tab bar, dashboard (SlopShell.cpp) ----
void slopBuildTabBar(lv_obj_t* tabview);
void slopTabChanged(lv_obj_t* tabview);         // ring follows, page slides, shimmer, count-up
void slopSetChatsBadge(lv_obj_t* tabview, int unread);
void slopBuildDashboard(lv_obj_t* page, lv_obj_t* tabview);
void slopDashboardRefresh(bool animate);
void slopStatusBar(lv_obj_t* left, lv_obj_t* right, const char* clock, int batt_pct, bool charging);
void slopBuildOverlays(lv_obj_t* map_page);    // Global Mesh pill, boot count-up
lv_obj_t* slopE2eeBadge(lv_obj_t* parent);      // the encryption badge (top bar, chat header)
lv_obj_t* slopTabview();
#ifdef SLOP_SNAPSHOT_TOUR
void slopTourStart();                           // dev only: screenshots of every screen over USB
#endif
void slopBuildSplash(lv_obj_t* splash, const char* version);
void slopContactId(lv_obj_t* detail_scr, const uint8_t* pub_key);

// ---- send mini-game + achievements (SlopGame.cpp) ----
void slopAchLoad();                               // saved progress + game pref, at boot
void slopGameBuild();                             // mini-game overlay + Achievements screen
void slopAch(slopach::Event e, uint32_t value);   // count an event, queue unlock toasts
void slopAchTick();                               // loop: unlock toasts, debounced save
void slopAchOpen();                               // the Achievements screen
void slopGameStart();                             // after a send (the send already happened)
bool slopGameActive();
// Input while the game shows: a select (Enter / space / click) during the sweep
// locks the score in and is consumed (true). Anything else just closes the
// game and returns false, so that key still types or presses as usual.
bool slopGameInput(bool select);
void slopGameDismiss();
bool slopGameEnabled();
void slopSetGameEnabled(bool on);

#endif   // UI_SLOP_OS
