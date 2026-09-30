#include "services/challenges/ChallengeCatalog.hpp"

#include <algorithm>

using Qt::StringLiterals::operator""_s;

namespace readary::services {

namespace {

using Category = ChallengeCategory;
using Metric = ChallengeMetric;

constexpr int g_week = 7;
constexpr int g_quarter = 90;
constexpr int g_year = 365;
constexpr int g_tomePages = 500;
constexpr int g_brickPages = 1000;
constexpr int g_shortPages = 150;
constexpr int g_classicYear = 1900;
constexpr int g_perfectRating = 10;
constexpr int g_comebackGap = 30;

QList<ChallengeDefinition> makeCatalog() {
  return {
      // Milestones
      {.key = u"bookworm"_s,
       .category = Category::Milestones,
       .metric = Metric::BooksFinished,
       .tiers = {1, 5, 10, 25, 50, 100},
       .icon = u"📚"_s,
       .basePoints = 10},
      {.key = u"pages"_s,
       .category = Category::Milestones,
       .metric = Metric::PagesRead,
       .tiers = {100, 1000, 5000, 10000, 25000, 50000},
       .icon = u"📄"_s,
       .basePoints = 10},
      {.key = u"hours"_s,
       .category = Category::Milestones,
       .metric = Metric::MinutesRead,
       .tiers = {60, 600, 1500, 3000, 6000},
       .icon = u"⏳"_s,
       .basePoints = 10},
      {.key = u"collector"_s,
       .category = Category::Milestones,
       .metric = Metric::LibrarySize,
       .tiers = {10, 25, 50, 100, 250},
       .icon = u"🏛️"_s,
       .basePoints = 5},
      {.key = u"dreamer"_s,
       .category = Category::Milestones,
       .metric = Metric::WishlistSize,
       .tiers = {5, 20},
       .icon = u"🌠"_s,
       .basePoints = 5},

      // Habits
      {.key = u"streak"_s,
       .category = Category::Habits,
       .metric = Metric::ReadingStreak,
       .tiers = {3, 7, 14, 30, 100, 365},
       .icon = u"🔥"_s,
       .basePoints = 15},
      {.key = u"early_bird"_s,
       .category = Category::Habits,
       .metric = Metric::MorningStreak,
       .tiers = {3, 7, 21},
       .icon = u"🌅"_s,
       .basePoints = 20},
      {.key = u"night_owl"_s,
       .category = Category::Habits,
       .metric = Metric::NightSessions,
       .tiers = {5, 20, 50},
       .icon = u"🦉"_s,
       .basePoints = 15},
      {.key = u"weekender"_s,
       .category = Category::Habits,
       .metric = Metric::WeekendDays,
       .tiers = {5, 20, 52},
       .icon = u"🛋️"_s,
       .basePoints = 10},
      {.key = u"all_week"_s,
       .category = Category::Habits,
       .metric = Metric::Weekdays,
       .tiers = {g_week},
       .icon = u"📅"_s,
       .basePoints = 20},
      {.key = u"all_year"_s,
       .category = Category::Habits,
       .metric = Metric::CalendarMonths,
       .tiers = {12},
       .icon = u"🗓️"_s,
       .basePoints = 50},

      // Explorer
      {.key = u"genre_tourist"_s,
       .category = Category::Explorer,
       .metric = Metric::DistinctGenres,
       .tiers = {3, 5, 10, 20},
       .icon = u"🌍"_s,
       .basePoints = 15},
      {.key = u"authors"_s,
       .category = Category::Explorer,
       .metric = Metric::DistinctAuthors,
       .tiers = {5, 15, 30, 50},
       .icon = u"✍️"_s,
       .basePoints = 15},
      {.key = u"fan"_s,
       .category = Category::Explorer,
       .metric = Metric::SameAuthorBooks,
       .tiers = {3, 5, 10},
       .icon = u"💖"_s,
       .basePoints = 15},
      {.key = u"polyglot"_s,
       .category = Category::Explorer,
       .metric = Metric::Languages,
       .tiers = {2, 3, 5},
       .icon = u"🗣️"_s,
       .basePoints = 20},
      {.key = u"time_traveller"_s,
       .category = Category::Explorer,
       .metric = Metric::ClassicBooks,
       .param = g_classicYear,
       .tiers = {1, 5},
       .icon = u"📜"_s,
       .basePoints = 20},
      {.key = u"fresh_ink"_s,
       .category = Category::Explorer,
       .metric = Metric::NewReleases,
       .tiers = {1, 5},
       .icon = u"🗞️"_s,
       .basePoints = 15},

      // Feats
      {.key = u"sprint"_s,
       .category = Category::Feats,
       .metric = Metric::BooksInWindow,
       .param = g_week,
       .tiers = {2, 3, 5},
       .icon = u"⚡"_s,
       .basePoints = 25},
      {.key = u"marathon"_s,
       .category = Category::Feats,
       .metric = Metric::BooksInWindow,
       .param = g_quarter,
       .tiers = {5, 10, 20},
       .icon = u"🏅"_s,
       .basePoints = 25},
      {.key = u"book_year"_s,
       .category = Category::Feats,
       .metric = Metric::BooksInWindow,
       .param = g_year,
       .tiers = {12, 24, 52},
       .icon = u"🏆"_s,
       .basePoints = 40},
      {.key = u"heavyweight"_s,
       .category = Category::Feats,
       .metric = Metric::LongBooks,
       .param = g_tomePages,
       .tiers = {1, 5},
       .icon = u"🏋️"_s,
       .basePoints = 20},
      {.key = u"brick"_s,
       .category = Category::Feats,
       .metric = Metric::LongBooks,
       .param = g_brickPages,
       .tiers = {1},
       .icon = u"🧱"_s,
       .basePoints = 40},
      {.key = u"short_stories"_s,
       .category = Category::Feats,
       .metric = Metric::ShortBooks,
       .param = g_shortPages,
       .tiers = {5, 15},
       .icon = u"☕"_s,
       .basePoints = 15},
      {.key = u"deep_dive"_s,
       .category = Category::Feats,
       .metric = Metric::PagesInSession,
       .tiers = {50, 100, 200},
       .icon = u"🤿"_s,
       .basePoints = 15},
      {.key = u"zen"_s,
       .category = Category::Feats,
       .metric = Metric::MinutesInSession,
       .tiers = {60, 120, 240},
       .icon = u"🧘"_s,
       .basePoints = 15},
      {.key = u"big_day"_s,
       .category = Category::Feats,
       .metric = Metric::PagesInDay,
       .tiers = {100, 250, 500},
       .icon = u"🚀"_s,
       .basePoints = 20},
      {.key = u"one_sitting"_s,
       .category = Category::Feats,
       .metric = Metric::OneDayFinish,
       .tiers = {1, 5},
       .icon = u"💨"_s,
       .basePoints = 25},
      {.key = u"critic"_s,
       .category = Category::Feats,
       .metric = Metric::RatedBooks,
       .param = 1,
       .tiers = {5, 25, 50},
       .icon = u"🧐"_s,
       .basePoints = 10},

      // Secret — shown as locked until the first tier lands.
      {.key = u"perfect_ten"_s,
       .category = Category::Secret,
       .metric = Metric::RatedBooks,
       .param = g_perfectRating,
       .tiers = {1},
       .icon = u"💯"_s,
       .basePoints = 30,
       .secret = true},
      {.key = u"comeback"_s,
       .category = Category::Secret,
       .metric = Metric::Comeback,
       .param = g_comebackGap,
       .tiers = {1},
       .icon = u"🤗"_s,
       .basePoints = 30,
       .secret = true},
      {.key = u"new_year"_s,
       .category = Category::Secret,
       .metric = Metric::NewYearReading,
       .tiers = {1},
       .icon = u"🎆"_s,
       .basePoints = 30,
       .secret = true},
      {.key = u"midnight"_s,
       .category = Category::Secret,
       .metric = Metric::MidnightSession,
       .tiers = {1},
       .icon = u"🌙"_s,
       .basePoints = 30,
       .secret = true},
  };
}

} // namespace

const QList<ChallengeDefinition> &ChallengeCatalog::builtIn() {
  static const QList<ChallengeDefinition> catalog = makeCatalog();
  return catalog;
}

const ChallengeDefinition *ChallengeCatalog::find(const QString &key) {
  const auto &catalog = builtIn();
  const auto found = std::ranges::find(catalog, key, &ChallengeDefinition::key);
  return found == catalog.cend() ? nullptr : &*found;
}

// Level n starts at kLevelStep * n(n-1)/2 XP: each level asks one step more
// than the last, so the early ones come quickly and the later ones take a while.
ChallengeCatalog::Level ChallengeCatalog::levelOf(int xp) {
  Level level;
  const int earned = std::max(0, xp);
  while (earned >= level.nextXp) {
    ++level.level;
    level.floorXp = level.nextXp;
    level.nextXp = level.floorXp + (kLevelStep * level.level);
  }
  return level;
}

} // namespace readary::services
