#pragma once

// Slop OS audio: the boot sound and the "brainrot" alert clips (slop/slop_meme.c),
// played by a background task so the UI and the mesh never wait on them.

#ifdef UI_SLOP_OS

#include <stdint.h>

#define SLOP_MEME_TONES 4   // alert styles after the six built-in ones

// T-Deck backend (TDeckSound.cpp): plays mono 16-bit samples without blocking.
// gain_q8: 256 = as stored. Ignored (returns false) while another clip plays.
bool soundPlayPcm(const int16_t* samples, uint32_t count, uint32_t rate, uint16_t gain_q8);
bool soundPcmBusy();

// SoundTones.cpp
bool slopMemeAudio();              // false in a build without the local clip asset
void slopPlayMemeTone(int clip);   // 0..SLOP_MEME_TONES-1, at alert volume
void slopPlayBootSound();          // the whole clip, full blast
bool slopBootSoundEnabled();       // Settings switch, on by default
void slopSetBootSound(bool on);

#endif
