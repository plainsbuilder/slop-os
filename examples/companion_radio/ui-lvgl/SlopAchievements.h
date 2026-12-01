#pragma once

// Slop OS achievements: counters, unlock rules, XP and levels, plus the send
// mini-game's scoring. Pure logic, no LVGL or Arduino, so it is unit-tested
// natively (test/test_slop_achievements). SlopGame.cpp does the UI and saving.

#include <stdint.h>

namespace slopach {

enum class Event : uint8_t {
  DmSent,        // value = message length
  ChannelSent,   // value = message length
  Ack,           // a DM was delivered
  Failed,        // a send failed or was never acknowledged
  Echo,          // a repeater was heard re-sending our message
  Key,           // a key typed on the keyboard
  ScreenOff,     // value = how long the screen was off, in ms
  GamePlayed,    // value = score, 0..100
};

enum class Id : uint8_t {
  FirstPrompt, Disrupting, ShippedToProd, TenX, VibeCheck, Hallucination,
  ContextWindow, PromptEngineer, GoingViral, TouchGrass, Gamified, ProductMarketFit,
};
constexpr int COUNT = 12;

struct Stats {
  uint32_t dms;
  uint32_t channel_msgs;
  uint32_t acks;
  uint32_t failures;
  uint32_t long_msgs;
  uint32_t keys;
  uint32_t echoes;
  uint32_t games;
  uint32_t best_score;
  uint32_t grass;
  uint32_t xp;
  uint32_t unlocked;   // bit per Id
};

struct Achievement {
  const char* title;
  const char* blurb;
};

struct Result {
  Stats stats;
  uint32_t newly;   // bits unlocked by this event
};

constexpr uint32_t LONG_MESSAGE = 100;        // characters
constexpr uint32_t GRASS_MS = 3600000;        // one hour, screen off
constexpr uint32_t XP_PER_LEVEL = 250;
constexpr uint32_t XP_UNLOCK = 100;

inline const Achievement& info(int i) {
  static const Achievement kAll[COUNT] = {
    {"First Prompt Sent", "Your first message hit the mesh. Groundbreaking."},
    {"Disrupting Mesh Networks", "First channel post. The industry will never recover."},
    {"Shipped to Prod", "10 DMs sent. No tests, no problem."},
    {"10x Mesh Engineer", "50 messages sent. Output up 10x (citation needed)."},
    {"Vibe Check Passed", "A message was actually delivered. Wild."},
    {"Hallucination Detected", "A message never arrived. Probably fine."},
    {"Context Window Exceeded", "Sent 100+ characters. Tokens were harmed."},
    {"Prompt Engineer", "1,000 keys typed. Put it on LinkedIn."},
    {"Going Viral", "Repeaters echoed you 10 times. Thought leader energy."},
    {"Touch Grass", "Screen off for an hour. Inference paused."},
    {"Gamified Engagement", "Played the send mini-game. Retention up 400%."},
    {"Product-Market Fit", "Scored 95+ in the mini-game. Raise a seed round."},
  };
  static const Achievement kNone = {"", ""};
  return (i >= 0 && i < COUNT) ? kAll[i] : kNone;
}

inline bool isUnlocked(const Stats& s, int i) {
  return i >= 0 && i < COUNT && (s.unlocked & (1u << i)) != 0;
}

inline int unlockedCount(const Stats& s) {
  int n = 0;
  for (int i = 0; i < COUNT; i++) n += isUnlocked(s, i) ? 1 : 0;
  return n;
}

inline uint32_t earnedBits(const Stats& s) {
  const uint32_t sent = s.dms + s.channel_msgs;
  uint32_t b = 0;
  auto set = [&b](Id id, bool cond) { if (cond) b |= 1u << static_cast<int>(id); };
  set(Id::FirstPrompt, sent >= 1);
  set(Id::Disrupting, s.channel_msgs >= 1);
  set(Id::ShippedToProd, s.dms >= 10);
  set(Id::TenX, sent >= 50);
  set(Id::VibeCheck, s.acks >= 1);
  set(Id::Hallucination, s.failures >= 1);
  set(Id::ContextWindow, s.long_msgs >= 1);
  set(Id::PromptEngineer, s.keys >= 1000);
  set(Id::GoingViral, s.echoes >= 10);
  set(Id::TouchGrass, s.grass >= 1);
  set(Id::Gamified, s.games >= 1);
  set(Id::ProductMarketFit, s.best_score >= 95);
  return b;
}

// Returns the stats after `e`, and which achievements it unlocked. The input is
// left untouched.
inline Result record(const Stats& in, Event e, uint32_t value) {
  Stats s = in;
  switch (e) {
    case Event::DmSent:
    case Event::ChannelSent:
      if (e == Event::DmSent) s.dms++;
      else s.channel_msgs++;
      if (value >= LONG_MESSAGE) s.long_msgs++;
      s.xp += 10;
      break;
    case Event::Ack:        s.acks++; s.xp += 15; break;
    case Event::Failed:     s.failures++; s.xp += 5; break;   // learning from failure
    case Event::Echo:       s.echoes++; s.xp += 2; break;
    case Event::Key:        s.keys++; break;
    case Event::ScreenOff:  if (value >= GRASS_MS) s.grass++; break;
    case Event::GamePlayed:
      s.games++;
      if (value > s.best_score) s.best_score = value;
      s.xp += value / 5;
      break;
  }
  const uint32_t newly = earnedBits(s) & ~s.unlocked;
  for (int i = 0; i < COUNT; i++) {
    if (newly & (1u << i)) s.xp += XP_UNLOCK;
  }
  s.unlocked |= newly;
  return Result{s, newly};
}

inline uint32_t level(uint32_t xp) { return xp / XP_PER_LEVEL + 1; }
inline uint32_t levelProgressPct(uint32_t xp) { return (xp % XP_PER_LEVEL) * 100 / XP_PER_LEVEL; }

// a number that sounds important
inline uint32_t synergyScore(const Stats& s) {
  return s.xp * 3 + static_cast<uint32_t>(unlockedCount(s)) * 1337;
}

// Mini-game: a marker sweeps 0..span; 100 for stopping it dead centre, falling
// off linearly to 0 at either end.
inline int gameScore(int32_t pos, int32_t span) {
  if (span <= 0 || pos < 0 || pos > span) return 0;
  const int32_t half = span / 2;
  const int32_t off = pos > half ? pos - half : half - pos;
  const int32_t score = 100 - off * 100 / (half > 0 ? half : 1);
  return score < 0 ? 0 : static_cast<int>(score);
}

}   // namespace slopach
