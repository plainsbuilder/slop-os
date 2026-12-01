// Alert tones for the LVGL UI, played through the variant's soundBeep().

#include <helpers/ui/Sound.h>

#include <Arduino.h>
#include <SPIFFS.h>

// selectable alert melodies; {0,0} terminates a style early
struct ToneNote { uint16_t freq; uint16_t ms; };
static const ToneNote TONE_STYLES[SOUND_TONE_STYLES][5] = {
  {{880, 90}, {1175, 120}, {0, 0}},                          // Classic
  {{1400, 40}, {1800, 40}, {2200, 60}, {0, 0}},              // Chirp
  {{1319, 140}, {988, 180}, {0, 0}},                         // Ding dong
  {{1568, 45}, {1245, 45}, {1568, 45}, {1245, 90}, {0, 0}},  // Trill
  {{659, 70}, {880, 70}, {1175, 70}, {1568, 110}, {0, 0}},   // Rise
  {{1047, 120}, {523, 120}, {1047, 120}, {0, 0}},            // Alarm
};
static int tone_style = 0;

#ifdef UI_SLOP_OS
#include "SlopSound.h"
#define TONE_STYLE_COUNT (SOUND_TONE_STYLES + (slopMemeAudio() ? SLOP_MEME_TONES : 0))   // + the brainrot clips

// The clips (slop/slop_meme.c) are a local, git-ignored asset: weak references
// leave these NULL in a build without them, and the audio options disappear.
extern "C" {
extern const int16_t* const slop_meme_samples __attribute__((weak));
extern const uint32_t slop_meme_count __attribute__((weak));
extern const uint32_t slop_meme_rate __attribute__((weak));
extern const uint32_t slop_meme_clips[SLOP_MEME_TONES][2] __attribute__((weak));
}

bool slopMemeAudio() {
  const volatile void* p = &slop_meme_count;   // volatile: keep the weak check at run time
  return p != NULL;
}

#define MEME_ALERT_GAIN 96   // alerts at ~3/8 of the boot level
#define MEME_BOOT_GAIN  256  // the boot sound plays exactly as stored: full blast

void slopPlayMemeTone(int clip) {
  if (clip < 0 || clip >= SLOP_MEME_TONES || !slopMemeAudio()) return;
  soundPlayPcm(slop_meme_samples + slop_meme_clips[clip][0], slop_meme_clips[clip][1], slop_meme_rate,
               MEME_ALERT_GAIN);
}

static bool boot_sound = true;   // on out of the box; the Settings switch turns it off
static bool boot_sound_loaded = false;

bool slopBootSoundEnabled() {
  if (!boot_sound_loaded) {
    File f = SPIFFS.open("/bootsnd", "r");
    if (f) { boot_sound = f.parseInt() == 1; f.close(); }
    boot_sound_loaded = true;
  }
  return boot_sound;
}

void slopSetBootSound(bool on) {
  boot_sound = on;
  boot_sound_loaded = true;
  File f = SPIFFS.open("/bootsnd", "w");
  if (f) { f.print(on ? 1 : 0); f.close(); }
}

void slopPlayBootSound() {
  if (slopMemeAudio() && slopBootSoundEnabled()) soundPlayPcm(slop_meme_samples, slop_meme_count, slop_meme_rate, MEME_BOOT_GAIN);
}
#else
#define TONE_STYLE_COUNT SOUND_TONE_STYLES
#endif

void soundLoadTonePref() {
  File f = SPIFFS.open("/tone", "r");
  if (f) {
    int v = f.parseInt();
    f.close();
    if (v >= 0 && v < TONE_STYLE_COUNT) tone_style = v;
  }
}

void soundSetToneStyle(int style) {
  if (style < 0 || style >= TONE_STYLE_COUNT) return;
  tone_style = style;
  File f = SPIFFS.open("/tone", "w");
  if (f) {
    f.print(style);
    f.close();
  }
}

int soundGetToneStyle() { return tone_style; }

void soundMessageTone() {
#ifdef UI_SLOP_OS
  if (tone_style >= SOUND_TONE_STYLES) { slopPlayMemeTone(tone_style - SOUND_TONE_STYLES); return; }
#endif
  const ToneNote* n = TONE_STYLES[tone_style];
  for (int i = 0; i < 5 && n[i].freq != 0; i++) soundBeep(n[i].freq, n[i].ms);
}

void soundChannelTone() {
  // softer cousin of the chosen alert: first note, dropped a fourth
#ifdef UI_SLOP_OS
  if (tone_style >= SOUND_TONE_STYLES) { slopPlayMemeTone(tone_style - SOUND_TONE_STYLES); return; }
#endif
  soundBeep(TONE_STYLES[tone_style][0].freq * 3 / 4, 100);
}

void soundAckTone()     { soundBeep(1568, 50); }
