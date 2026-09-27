#include "services/dto/ReadingGoalDTO.hpp"

using Qt::StringLiterals::operator""_s;

namespace readary::services {

bool ReadingGoalDTO::isKnown(GoalMetric metric) {
  return static_cast<std::uint8_t>(metric) < static_cast<std::uint8_t>(GoalMetric::Count);
}

bool ReadingGoalDTO::isKnown(GoalPeriod period) {
  return static_cast<std::uint8_t>(period) < static_cast<std::uint8_t>(GoalPeriod::Count);
}

bool ReadingGoalDTO::isValid() const {
  if (!isKnown(metric) || !isKnown(period) || target <= 0 || progress < 0) {
    return false;
  }
  if (metric == GoalMetric::Custom && title.trimmed().isEmpty()) {
    return false;
  }
  if (repeatEvery < 1 || repeatEvery > kMaxRepeatEvery || !startsOn.isValid()) {
    return false;
  }
  if (endsOn.isValid() && endsOn < startsOn) {
    return false;
  }
  return isRecurring() || endsOn.isValid();
}

ReadingGoalDTO ReadingGoalDTO::fromMap(const QVariantMap &data) {
  ReadingGoalDTO dto;
  dto.id = data.value(u"id"_s).toLongLong();
  dto.metric = static_cast<GoalMetric>(data.value(u"metric"_s).toInt());
  dto.period = static_cast<GoalPeriod>(data.value(u"period"_s).toInt());
  dto.repeatEvery = data.value(u"repeat_every"_s).toInt();
  dto.target = data.value(u"target"_s).toInt();
  dto.title = data.value(u"title"_s).toString();
  dto.startsOn = QDate::fromString(data.value(u"starts_on"_s).toString(), Qt::ISODate);
  dto.endsOn = QDate::fromString(data.value(u"ends_on"_s).toString(), Qt::ISODate);
  dto.progress = data.value(u"progress"_s).toInt();
  dto.createdAt = QDateTime::fromString(data.value(u"created_at"_s).toString(), Qt::ISODate);
  return dto;
}

} // namespace readary::services
