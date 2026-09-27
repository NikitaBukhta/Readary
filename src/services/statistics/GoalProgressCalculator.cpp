#include "services/statistics/GoalProgressCalculator.hpp"

#include "services/statistics/ReadingStatisticsCalculator.hpp"
#include "services/statistics/StatisticsPeriods.hpp"

#include <algorithm>

namespace {

using readary::services::BookDTO;
using readary::services::GoalMetric;
using readary::services::GoalPeriod;
using readary::services::ReadingGoalDTO;
using readary::services::ReadingSessionDTO;
using readary::services::ReadingStatisticsCalculator;
using readary::services::StatisticsRange;

constexpr int g_secondsPerMinute = 60;
constexpr int g_daysPerWeek = 7;
constexpr int g_monthsPerYear = 12;

int measured(const ReadingGoalDTO &goal, const QList<BookDTO> &books, const QList<ReadingSessionDTO> &sessions,
             const StatisticsRange &range) {
  if (goal.metric == GoalMetric::Custom) {
    return goal.progress;
  }
  const auto stats = ReadingStatisticsCalculator::compute(books, sessions, range);
  switch (goal.metric) {
  case GoalMetric::Books:
    return stats.booksFinished;
  case GoalMetric::Pages:
    return stats.pagesRead;
  case GoalMetric::Minutes:
    return stats.totalSeconds / g_secondsPerMinute;
  case GoalMetric::Custom:
  case GoalMetric::Count:
    break;
  }
  return 0;
}

int ceilDiv(int numerator, int denominator) {
  return denominator > 0 ? (numerator + denominator - 1) / denominator : 0;
}

// Weeks start on Monday, months and years on their first day, whatever day of
// them the goal was set on — "every 2 weeks" from a Wednesday still runs
// Monday to Sunday.
QDate firstDay(const ReadingGoalDTO &goal) {
  const QDate anchor = goal.startsOn;
  switch (goal.period) {
  case GoalPeriod::Week:
    return anchor.addDays(1 - anchor.dayOfWeek());
  case GoalPeriod::Month:
    return QDate{anchor.year(), anchor.month(), 1};
  case GoalPeriod::Year:
    return QDate{anchor.year(), 1, 1};
  case GoalPeriod::Day:
  case GoalPeriod::Custom:
  case GoalPeriod::Count:
    break;
  }
  return anchor;
}

int occurrenceIndex(const ReadingGoalDTO &goal, QDate day) {
  const QDate first = firstDay(goal);
  if (day < first) {
    return 0;
  }
  const int every = std::max(1, goal.repeatEvery);
  switch (goal.period) {
  case GoalPeriod::Week:
    return static_cast<int>(first.daysTo(day) / (static_cast<qint64>(g_daysPerWeek) * every));
  case GoalPeriod::Month:
    return (((day.year() - first.year()) * g_monthsPerYear) + day.month() - first.month()) / every;
  case GoalPeriod::Year:
    return (day.year() - first.year()) / every;
  case GoalPeriod::Day:
  case GoalPeriod::Custom:
  case GoalPeriod::Count:
    break;
  }
  return static_cast<int>(first.daysTo(day) / every);
}

} // namespace

namespace readary::services {

StatisticsRange GoalProgressCalculator::occurrence(const ReadingGoalDTO &goal, int index) {
  if (!goal.isRecurring()) {
    return StatisticsPeriods::custom(goal.startsOn, goal.endsOn);
  }
  const int every = std::max(1, goal.repeatEvery);
  const int step = every * std::max(0, index);
  const QDate first = firstDay(goal);

  QDate from;
  QDate next;
  switch (goal.period) {
  case GoalPeriod::Week:
    from = first.addDays(static_cast<qint64>(g_daysPerWeek) * step);
    next = from.addDays(static_cast<qint64>(g_daysPerWeek) * every);
    break;
  case GoalPeriod::Month:
    from = first.addMonths(step);
    next = from.addMonths(every);
    break;
  case GoalPeriod::Year:
    from = first.addYears(step);
    next = from.addYears(every);
    break;
  case GoalPeriod::Day:
  case GoalPeriod::Custom:
  case GoalPeriod::Count:
    from = first.addDays(step);
    next = from.addDays(every);
    break;
  }
  return StatisticsPeriods::custom(from, next.addDays(-1));
}

StatisticsRange GoalProgressCalculator::rangeOf(const ReadingGoalDTO &goal, QDate today) {
  if (!goal.isRecurring()) {
    return StatisticsPeriods::custom(goal.startsOn, goal.endsOn);
  }
  const bool ended = goal.endsOn.isValid() && today > goal.endsOn;
  StatisticsRange range = occurrence(goal, occurrenceIndex(goal, ended ? goal.endsOn : today));
  if (goal.endsOn.isValid() && range.to > goal.endsOn) {
    range = StatisticsPeriods::custom(range.from, goal.endsOn);
  }
  return range;
}

GoalProgressDTO GoalProgressCalculator::compute(const ReadingGoalDTO &goal, const QList<BookDTO> &books,
                                                const QList<ReadingSessionDTO> &sessions, QDate today) {
  const StatisticsRange range = rangeOf(goal, today);

  GoalProgressDTO progress{.goal = goal, .from = range.from, .to = range.to};
  progress.current = std::max(0, measured(goal, books, sessions, range));

  const int totalDays = static_cast<int>(range.from.daysTo(range.to)) + 1;
  const int daysBehind = std::clamp(static_cast<int>(range.from.daysTo(today)), 0, totalDays);
  progress.daysLeft = totalDays - daysBehind;
  progress.expected = static_cast<int>(static_cast<qint64>(goal.target) * daysBehind / std::max(1, totalDays));

  const int remaining = std::max(0, goal.target - progress.current);
  progress.perDayNeeded = ceilDiv(remaining, progress.daysLeft);

  if (remaining == 0) {
    progress.pace = GoalPace::Done;
  } else if (today > range.to) {
    progress.pace = GoalPace::Missed;
  } else if (today < range.from) {
    progress.pace = GoalPace::Upcoming;
  } else if (progress.current > progress.expected) {
    progress.pace = GoalPace::Ahead;
  } else if (progress.current == progress.expected) {
    progress.pace = GoalPace::OnTrack;
  } else {
    progress.pace = GoalPace::Behind;
  }
  return progress;
}

} // namespace readary::services
