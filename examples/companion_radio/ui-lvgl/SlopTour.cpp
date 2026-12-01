// Dev only (-D SLOP_SNAPSHOT_TOUR, env LilyGo_TDeck_slop_tour): after boot the
// UI steps itself through every screen and streams a screenshot of each over
// USB serial, so layout can be checked without photographing the panel.
// Nothing is sent over the radio and nothing is saved.
//
// Frame format, per screen:  "\nSLOPSNAP <name> <layer> <w> <h> <stride> <bytes>\n"
// followed by <bytes> of raw pixels. layer "scr" is RGB565 (the screen),
// layer "top" is ARGB8888 (overlays on the top layer, to composite on top).

#if defined(UI_SLOP_OS) && defined(SLOP_SNAPSHOT_TOUR)

#include "UICommon.h"
#include "SlopOS.h"

#ifndef SLOP_TOUR_FIRST_STEP
  #define SLOP_TOUR_FIRST_STEP 0
#endif
static int tour_step = SLOP_TOUR_FIRST_STEP;
static const char* tour_pending = NULL;   // screen to capture on the next tick

static void dumpLayer(const char* name, const char* layer, lv_obj_t* obj, lv_color_format_t cf) {
  lv_draw_buf_t* buf = lv_snapshot_take(obj, cf);
  if (buf == NULL) {
    Serial.printf("\nSLOPERR %s %s snapshot failed\n", name, layer);
    return;
  }
  Serial.printf("\nSLOPSNAP %s %s %u %u %u %u\n", name, layer, (unsigned) buf->header.w,
                (unsigned) buf->header.h, (unsigned) buf->header.stride, (unsigned) buf->data_size);
  Serial.write(buf->data, buf->data_size);
  Serial.flush();
  lv_draw_buf_destroy(buf);
}

static void capture(const char* name) {
  dumpLayer(name, "scr", lv_screen_active(), LV_COLOR_FORMAT_RGB565);
  dumpLayer(name, "top", lv_layer_top(), LV_COLOR_FORMAT_ARGB8888);
}

static lv_obj_t* page(uint32_t tab) {
  return lv_obj_get_child(lv_tabview_get_content(slopTabview()), (int32_t) tab);
}

static void showTab(uint32_t tab) {
  lv_tabview_set_active(slopTabview(), tab, LV_ANIM_OFF);
  lv_obj_send_event(slopTabview(), LV_EVENT_VALUE_CHANGED, NULL);
}

static void hidePanels() {
  if (threadOpen()) ui->closeThread();
  lv_obj_t* roots[] = {lv_screen_active(), lv_layer_top()};
  for (lv_obj_t* r : roots) {
    for (uint32_t i = 0; i < lv_obj_get_child_count(r); i++) {
      lv_obj_t* c = lv_obj_get_child(r, (int32_t) i);
      if (lv_obj_get_style_width(c, 0) == 320 && lv_obj_get_style_height(c, 0) == 240 &&
          lv_obj_get_style_bg_opa(c, 0) >= LV_OPA_50) {
        lv_obj_add_flag(c, LV_OBJ_FLAG_HIDDEN);
      }
    }
  }
}

// press the clickable parent of the first label containing `needle`
static bool clickLabel(lv_obj_t* root, const char* needle) {
  struct Find { const char* needle; lv_obj_t* hit; } f = {needle, NULL};
  lv_obj_tree_walk(root, [](lv_obj_t* o, void* u) -> lv_obj_tree_walk_res_t {
    Find* f = (Find*) u;
    if (f->hit == NULL && lv_obj_check_type(o, &lv_label_class) &&
        strstr(lv_label_get_text(o), f->needle) != NULL) {
      f->hit = o;
    }
    return LV_OBJ_TREE_WALK_NEXT;
  }, &f);
  for (lv_obj_t* p = f.hit; p != NULL; p = lv_obj_get_parent(p)) {
    if (lv_obj_has_flag(p, LV_OBJ_FLAG_CLICKABLE)) {
      lv_obj_send_event(p, LV_EVENT_CLICKED, NULL);
      return true;
    }
  }
  return false;
}

static int firstContactIdx() {
  for (int idx = MAX_ANON_CONTACTS; idx < the_mesh.getTotalContactSlots(); idx++) {
    ContactInfo c;
    if (!the_mesh.getContactByIdx(idx, c)) break;
    if (c.name[0] != 0) return idx;
  }
  return -1;
}

static void scrollTab(uint32_t tab, int32_t y) { lv_obj_scroll_to_y(page(tab), y, LV_ANIM_OFF); }

// one step: set a screen up; it is captured on the next tick, once animations settle
static const char* tourAction(int step) {
  switch (step) {
    case 0:  showTab(SLOP_TAB_HOME); return "01_home";
    case 1:  scrollTab(SLOP_TAB_HOME, 170); return "02_home_mid";
    case 2:  scrollTab(SLOP_TAB_HOME, 340); return "03_home_lower";
    case 3:  scrollTab(SLOP_TAB_HOME, 4000); return "04_home_bottom";
    case 4:  showTab(SLOP_TAB_CHATS); return "05_chats";
    case 5:  showTab(SLOP_TAB_CONTACTS); return "06_nodes";
    case 6:  showTab(SLOP_TAB_MAP); return "07_map";
    case 7:  showTab(SLOP_TAB_SETTINGS); return "08_settings";
    case 8:  scrollTab(SLOP_TAB_SETTINGS, 150); return "09_settings_2";
    case 9:  scrollTab(SLOP_TAB_SETTINGS, 300); return "10_settings_3";
    case 10: scrollTab(SLOP_TAB_SETTINGS, 450); return "11_settings_4";
    case 11: scrollTab(SLOP_TAB_SETTINGS, 600); return "12_settings_5";
    case 12: scrollTab(SLOP_TAB_SETTINGS, 750); return "13_settings_6";
    case 13: scrollTab(SLOP_TAB_SETTINGS, 900); return "14_settings_7";
    case 14: scrollTab(SLOP_TAB_SETTINGS, 4000); return "15_settings_bottom";
    case 15: {
      ChannelDetails ch;
      uint8_t key[6];
      makeChannelKey(0, key);
      if (the_mesh.getChannel(0, ch) && ch.name[0]) ui->openThread(key, ch.name);
      return "16_thread_channel";
    }
    case 16: {
      hidePanels();
      int idx = firstContactIdx();
      if (idx >= 0) ui->openContactDetail(idx);
      return "17_contact_detail";
    }
    case 17: hidePanels(); aboutOpen(); return "18_about";
    case 18: hidePanels(); wizardOpen(); return "19_wizard";
    case 19: hidePanels(); showTab(SLOP_TAB_CHATS); clickLabel(page(SLOP_TAB_CHATS), "Add channel"); return "20_add_channel";
    case 20: hidePanels(); qrEditorOpen(); return "21_quick_replies";
    case 21: hidePanels(); showTab(SLOP_TAB_SETTINGS); clickLabel(page(SLOP_TAB_SETTINGS), "Radio settings"); return "22_radio_settings";
    case 22: hidePanels(); clickLabel(page(SLOP_TAB_SETTINGS), "Node name"); return "23_node_name";
    case 23: {
      hidePanels();
      int idx = firstContactIdx();
      if (idx >= 0) contactPathOpen(idx);
      return "24_path";
    }
    case 24: hidePanels(); ui->showToast("Message sent successfully! " E_PARTY); return "25_toast";
    // the game is only opened, never played: the tour must not award or save anything
    case 25: hidePanels(); showTab(SLOP_TAB_CHATS); slopGameStart(); return "26_mini_game";
    case 26: slopGameDismiss(); slopAchOpen(); return "27_achievements";
    default: hidePanels(); showTab(SLOP_TAB_HOME); return NULL;
  }
}

static void tourTick(lv_timer_t* t) {
  if (tour_pending != NULL) capture(tour_pending);
  tour_pending = tourAction(tour_step++);
  if (tour_pending == NULL) {
    Serial.printf("\nSLOPDONE\n");
    lv_timer_delete(t);
    return;
  }
  lv_timer_reset(t);   // the capture took a while: give this screen a full period to settle
}

void slopTourStart() {
  lv_timer_t* t = lv_timer_create(tourTick, 1900, NULL);
  lv_timer_set_period(t, 1900);
  lv_timer_reset(t);
  // first step after the boot screen and the dashboard count-up
  lv_timer_pause(t);
  lv_timer_t* kick = lv_timer_create([](lv_timer_t* k) {
    lv_timer_resume((lv_timer_t*) lv_timer_get_user_data(k));
  }, 6000, t);
  lv_timer_set_repeat_count(kick, 1);
}

#endif   // UI_SLOP_OS && SLOP_SNAPSHOT_TOUR
