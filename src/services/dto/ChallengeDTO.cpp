#include "services/dto/ChallengeDTO.hpp"

using Qt::StringLiterals::operator""_s;

namespace readary::services {

QString CustomChallengeDTO::keyOf(qint64 id) { return u"custom:"_s + QString::number(id); }

QString CustomChallengeDTO::key() const { return keyOf(id); }

bool CustomChallengeDTO::isCreatable(ChallengeMetric metric) {
  return static_cast<std::uint8_t>(metric) <= static_cast<std::uint8_t>(ChallengeMetric::AuthorBooks);
}

bool CustomChallengeDTO::needsFilter(ChallengeMetric metric) {
  return metric == ChallengeMetric::GenreBooks || metric == ChallengeMetric::AuthorBooks;
}

bool CustomChallengeDTO::isValid() const {
  if (!isCreatable(metric) || target <= 0 || progress < 0 || title.trimmed().isEmpty()) {
    return false;
  }
  if (needsFilter(metric) && filter.trimmed().isEmpty()) {
    return false;
  }
  if (!startsOn.isValid()) {
    return false;
  }
  return !endsOn.isValid() || endsOn >= startsOn;
}

CustomChallengeDTO CustomChallengeDTO::fromMap(const QVariantMap &data) {
  CustomChallengeDTO dto;
  dto.id = data.value(u"id"_s).toLongLong();
  dto.title = data.value(u"title"_s).toString();
  dto.description = data.value(u"description"_s).toString();
  dto.icon = data.value(u"icon"_s).toString();
  dto.metric = static_cast<ChallengeMetric>(data.value(u"metric"_s).toInt());
  dto.target = data.value(u"target"_s).toInt();
  dto.filter = data.value(u"filter"_s).toString();
  dto.startsOn = QDate::fromString(data.value(u"starts_on"_s).toString(), Qt::ISODate);
  dto.endsOn = QDate::fromString(data.value(u"ends_on"_s).toString(), Qt::ISODate);
  dto.progress = data.value(u"progress"_s).toInt();
  dto.createdAt = QDateTime::fromString(data.value(u"created_at"_s).toString(), Qt::ISODate);
  return dto;
}

} // namespace readary::services
