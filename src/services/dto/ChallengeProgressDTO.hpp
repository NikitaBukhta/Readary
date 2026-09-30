#ifndef READARY_SERVICES_CHALLENGEPROGRESSDTO_HPP
#define READARY_SERVICES_CHALLENGEPROGRESSDTO_HPP

#include "services/dto/ChallengeDTO.hpp"

#include <QDate>
#include <QList>
#include <QString>
#include <QtTypes>

#include <algorithm>
#include <cstdint>

namespace readary::services {

enum class ChallengeSection : std::uint8_t {
  Active,
  Completed,
  Expired,
};

struct ChallengeProgressDTO {
  QString key;
  qint64 customId = 0;
  ChallengeCategory category = ChallengeCategory::Milestones;
  ChallengeMetric metric = ChallengeMetric::BooksFinished;
  int param = 0;
  QString filter;
  QString title;
  QString description;
  QString icon;
  bool secret = false;

  QList<int> tiers;
  QList<QDate> tierDates;
  int tiersAchieved = 0;
  int current = 0;
  int basePoints = 0;
  int points = 0;
  int nextPoints = 0;

  QDate startsOn;
  QDate endsOn;
  int daysLeft = -1;
  bool expired = false;

  bool pinned = false;
  int seenTiers = 0;

  bool isCustom() const { return customId > 0; }
  bool isCompleted() const { return !tiers.isEmpty() && tiersAchieved >= tiers.size(); }
  bool isHidden() const { return secret && tiersAchieved == 0; }
  bool isNew() const { return tiersAchieved > seenTiers; }
  int pointsFor(int tierIndex) const { return basePoints * (tierIndex + 1); }
  int target() const;
  QDate achievedOn() const;
  double ratio() const;
  ChallengeSection section() const;

  friend bool operator==(const ChallengeProgressDTO &, const ChallengeProgressDTO &) = default;
};

inline int ChallengeProgressDTO::target() const {
  if (tiers.isEmpty()) {
    return 0;
  }
  return tiers.at(std::min<qsizetype>(tiersAchieved, tiers.size() - 1));
}

inline QDate ChallengeProgressDTO::achievedOn() const {
  return tiersAchieved > 0 && tiersAchieved <= tierDates.size() ? tierDates.at(tiersAchieved - 1) : QDate{};
}

inline double ChallengeProgressDTO::ratio() const {
  const int goal = target();
  if (goal <= 0) {
    return 0.0;
  }
  return std::min(1.0, static_cast<double>(current) / goal);
}

inline ChallengeSection ChallengeProgressDTO::section() const {
  if (isCompleted()) {
    return ChallengeSection::Completed;
  }
  return expired ? ChallengeSection::Expired : ChallengeSection::Active;
}

} // namespace readary::services

#endif // READARY_SERVICES_CHALLENGEPROGRESSDTO_HPP
