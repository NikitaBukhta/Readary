#ifndef READARY_SERVICES_READINGGOALDTO_HPP
#define READARY_SERVICES_READINGGOALDTO_HPP

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QVariantMap>
#include <QtTypes>

#include <cstdint>

namespace readary::services {

// Integer coding mirrors the `metric` / `period` columns of goals.
enum class GoalMetric : std::uint8_t {
  Books,
  Pages,
  Minutes,
  Custom,
  Count,
};

enum class GoalPeriod : std::uint8_t {
  Week,
  Month,
  Year,
  Custom,
  Day,
  Count,
};

struct ReadingGoalDTO {
  qint64 id = 0;
  GoalMetric metric = GoalMetric::Books;
  GoalPeriod period = GoalPeriod::Month;
  int repeatEvery = 1;
  int target = 0;
  QString title;
  QDate startsOn;
  QDate endsOn;
  int progress = 0;
  QDateTime createdAt;

  static constexpr int kMaxRepeatEvery = 999;

  bool isRecurring() const { return period != GoalPeriod::Custom; }
  bool isValid() const;

  static bool isKnown(GoalMetric metric);
  static bool isKnown(GoalPeriod period);
  static ReadingGoalDTO fromMap(const QVariantMap &data);

  friend bool operator==(const ReadingGoalDTO &, const ReadingGoalDTO &) = default;
};

} // namespace readary::services

#endif // READARY_SERVICES_READINGGOALDTO_HPP
