#ifndef READARY_SERVICES_CHALLENGETABLE_HPP
#define READARY_SERVICES_CHALLENGETABLE_HPP

#include "core/db/DatabaseManager.hpp"
#include "services/dto/ChallengeDTO.hpp"

#include <QHash>
#include <QList>
#include <QString>
#include <memory>

namespace readary::services {

class ChallengeTable {
public:
  explicit ChallengeTable(std::shared_ptr<core::DatabaseManager> db);

  QList<CustomChallengeDTO> getAllChallenges() const;
  qint64 addChallenge(const CustomChallengeDTO &challenge);
  bool deleteChallenge(qint64 challengeId);
  bool setProgress(qint64 challengeId, int progress);

  QHash<QString, ChallengeStateDTO> getStates() const;
  bool setPinned(const QString &key, bool pinned);
  bool setSeenTiers(const QString &key, int seenTiers);

private:
  bool ensureState(const QString &key);

  std::shared_ptr<core::DatabaseManager> _db;
};

} // namespace readary::services

#endif // READARY_SERVICES_CHALLENGETABLE_HPP
