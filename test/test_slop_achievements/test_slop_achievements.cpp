#include <gtest/gtest.h>
#include <string>

#include "../../examples/companion_radio/ui-lvgl/SlopAchievements.h"

using slopach::Event;
using slopach::Id;
using slopach::Stats;

static uint32_t bit(Id id) { return 1u << static_cast<int>(id); }

static Stats apply(Stats s, Event e, uint32_t value, int times = 1) {
  for (int i = 0; i < times; i++) s = slopach::record(s, e, value).stats;
  return s;
}

TEST(SlopAchievements, StartsWithNothingUnlocked) {
  Stats s{};
  for (int i = 0; i < slopach::COUNT; i++) EXPECT_FALSE(slopach::isUnlocked(s, i));
  EXPECT_EQ(0u, s.xp);
  EXPECT_EQ(1u, slopach::level(s.xp));
}

TEST(SlopAchievements, RecordDoesNotChangeTheInput) {
  Stats s{};
  auto r = slopach::record(s, Event::DmSent, 5);
  EXPECT_EQ(0u, s.dms);
  EXPECT_EQ(1u, r.stats.dms);
}

TEST(SlopAchievements, FirstDmUnlocksFirstPromptOnlyOnce) {
  auto r = slopach::record(Stats{}, Event::DmSent, 5);
  EXPECT_EQ(bit(Id::FirstPrompt), r.newly);
  auto again = slopach::record(r.stats, Event::DmSent, 5);
  EXPECT_EQ(0u, again.newly & bit(Id::FirstPrompt));
}

TEST(SlopAchievements, FirstChannelMessageUnlocksDisruptingAndFirstPrompt) {
  auto r = slopach::record(Stats{}, Event::ChannelSent, 5);
  EXPECT_EQ(bit(Id::FirstPrompt) | bit(Id::Disrupting), r.newly);
}

TEST(SlopAchievements, TenDmsShipToProd) {
  Stats s = apply(Stats{}, Event::DmSent, 5, 9);
  EXPECT_FALSE(slopach::isUnlocked(s, static_cast<int>(Id::ShippedToProd)));
  auto r = slopach::record(s, Event::DmSent, 5);
  EXPECT_NE(0u, r.newly & bit(Id::ShippedToProd));
}

TEST(SlopAchievements, FiftyMessagesOfAnyKindMakeA10xEngineer) {
  Stats s = apply(Stats{}, Event::DmSent, 5, 25);
  s = apply(s, Event::ChannelSent, 5, 24);
  EXPECT_FALSE(slopach::isUnlocked(s, static_cast<int>(Id::TenX)));
  s = apply(s, Event::ChannelSent, 5);
  EXPECT_TRUE(slopach::isUnlocked(s, static_cast<int>(Id::TenX)));
}

TEST(SlopAchievements, LongMessageExceedsTheContextWindow) {
  EXPECT_EQ(0u, slopach::record(Stats{}, Event::DmSent, 99).stats.long_msgs);
  auto r = slopach::record(Stats{}, Event::DmSent, 100);
  EXPECT_EQ(1u, r.stats.long_msgs);
  EXPECT_NE(0u, r.newly & bit(Id::ContextWindow));
}

TEST(SlopAchievements, AckFailureEchoAndKeysCount) {
  EXPECT_NE(0u, slopach::record(Stats{}, Event::Ack, 0).newly & bit(Id::VibeCheck));
  EXPECT_NE(0u, slopach::record(Stats{}, Event::Failed, 0).newly & bit(Id::Hallucination));
  Stats s = apply(Stats{}, Event::Echo, 0, 9);
  EXPECT_FALSE(slopach::isUnlocked(s, static_cast<int>(Id::GoingViral)));
  EXPECT_TRUE(slopach::isUnlocked(apply(s, Event::Echo, 0), static_cast<int>(Id::GoingViral)));
  s = apply(Stats{}, Event::Key, 0, 999);
  EXPECT_FALSE(slopach::isUnlocked(s, static_cast<int>(Id::PromptEngineer)));
  EXPECT_TRUE(slopach::isUnlocked(apply(s, Event::Key, 0), static_cast<int>(Id::PromptEngineer)));
}

TEST(SlopAchievements, TouchGrassNeedsAFullHourOff) {
  EXPECT_EQ(0u, slopach::record(Stats{}, Event::ScreenOff, 3599999).newly);
  EXPECT_NE(0u, slopach::record(Stats{}, Event::ScreenOff, 3600000).newly & bit(Id::TouchGrass));
}

TEST(SlopAchievements, GamesTrackPlaysAndBestScore) {
  auto r = slopach::record(Stats{}, Event::GamePlayed, 60);
  EXPECT_EQ(bit(Id::Gamified), r.newly);
  EXPECT_EQ(60u, r.stats.best_score);
  r = slopach::record(r.stats, Event::GamePlayed, 40);
  EXPECT_EQ(60u, r.stats.best_score);   // best, not last
  r = slopach::record(r.stats, Event::GamePlayed, 95);
  EXPECT_NE(0u, r.newly & bit(Id::ProductMarketFit));
}

TEST(SlopAchievements, UnlocksAddBonusXp) {
  auto r = slopach::record(Stats{}, Event::DmSent, 5);   // 10 for the DM, 100 for the unlock
  EXPECT_EQ(110u, r.stats.xp);
  r = slopach::record(r.stats, Event::DmSent, 5);
  EXPECT_EQ(120u, r.stats.xp);
}

TEST(SlopAchievements, LevelsAndProgress) {
  EXPECT_EQ(1u, slopach::level(0));
  EXPECT_EQ(1u, slopach::level(249));
  EXPECT_EQ(2u, slopach::level(250));
  EXPECT_EQ(0u, slopach::levelProgressPct(250));
  EXPECT_EQ(50u, slopach::levelProgressPct(375));
}

TEST(SlopAchievements, UnlockedCount) {
  Stats s = slopach::record(Stats{}, Event::ChannelSent, 120).stats;
  EXPECT_EQ(3, slopach::unlockedCount(s));   // first prompt, disrupting, context window
}

TEST(SlopGame, ScoreIsHundredAtTheCentreAndZeroAtTheEdges) {
  EXPECT_EQ(100, slopach::gameScore(50, 100));
  EXPECT_EQ(0, slopach::gameScore(0, 100));
  EXPECT_EQ(0, slopach::gameScore(100, 100));
  EXPECT_EQ(50, slopach::gameScore(25, 100));
  EXPECT_EQ(0, slopach::gameScore(-10, 100));   // out of range clamps
  EXPECT_EQ(0, slopach::gameScore(5, 0));       // degenerate span
}

TEST(SlopAchievements, EveryAchievementHasCopy) {
  for (int i = 0; i < slopach::COUNT; i++) {
    ASSERT_NE(nullptr, slopach::info(i).title);
    ASSERT_NE(nullptr, slopach::info(i).blurb);
    EXPECT_GT(std::string(slopach::info(i).title).size(), 0u);
  }
  EXPECT_STREQ("", slopach::info(-1).title);
  EXPECT_STREQ("", slopach::info(slopach::COUNT).title);
}

int main(int argc, char **argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
