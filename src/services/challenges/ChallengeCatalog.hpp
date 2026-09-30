#ifndef READARY_SERVICES_CHALLENGECATALOG_HPP
#define READARY_SERVICES_CHALLENGECATALOG_HPP

#include "services/dto/ChallengeDTO.hpp"

#include <QList>
#include <QString>

namespace readary::services {

// A built-in challenge: one ladder of tiers over a single measure. `param`
// shapes the measure (a window in days, a page threshold, a year, a rating).
struct ChallengeDefinition {
  QString key;
  ChallengeCategory category = ChallengeCategory::Milestones;
  ChallengeMetric metric = ChallengeMetric::BooksFinished;
  int param = 0;
  QList<int> tiers;
  QString icon;
  int basePoints = 0;
  bool secret = false;

  int pointsFor(int tierIndex) const { return basePoints * (tierIndex + 1); }
};

class ChallengeCatalog {
public:
  static constexpr int kCustomPoints = 25;
  static constexpr int kLevelStep = 50;

  struct Level {
    int level = 1;
    int floorXp = 0;
    int nextXp = kLevelStep;
  };

  static const QList<ChallengeDefinition> &builtIn();
  static const ChallengeDefinition *find(const QString &key);
  static Level levelOf(int xp);
};

} // namespace readary::services

#endif // READARY_SERVICES_CHALLENGECATALOG_HPP
