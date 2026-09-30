#include "services/storage/ChallengeTable.hpp"

#include "core/db/SqlQueryBuilder.hpp"

#include <QDateTime>
#include <QLoggingCategory>
#include <QMetaType>

#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {
Q_LOGGING_CATEGORY(lcChallengeTable, "readary.services.challenges")

constexpr QLatin1StringView g_tableName{"challenges"};
constexpr QLatin1StringView g_stateTableName{"challenge_state"};

QVariant textOrNull(const QString &text) {
  return text.isEmpty() ? QVariant{QMetaType::fromType<QString>()} : QVariant{text};
}

QVariant dateOrNull(QDate date) {
  return date.isValid() ? QVariant{date.toString(Qt::ISODate)} : QVariant{QMetaType::fromType<QString>()};
}
} // namespace

namespace readary::services {

ChallengeTable::ChallengeTable(std::shared_ptr<core::DatabaseManager> db) : _db{std::move(db)} {}

QList<CustomChallengeDTO> ChallengeTable::getAllChallenges() const {
  core::SqlQueryBuilder query;
  QString error;

  query
      .select({u"id"_s, u"title"_s, u"description"_s, u"icon"_s, u"metric"_s, u"target"_s, u"filter"_s, u"starts_on"_s,
               u"ends_on"_s, u"progress"_s, u"created_at"_s})
      .from(g_tableName)
      .orderBy(u"id"_s);

  const auto rows = _db->select(query, &error);
  if (!error.isEmpty()) {
    qCWarning(lcChallengeTable) << "Failed to load challenges:" << error;
  }

  QList<CustomChallengeDTO> challenges;
  challenges.reserve(rows.size());
  for (const auto &row : rows) {
    challenges.append(CustomChallengeDTO::fromMap(row));
  }
  return challenges;
}

qint64 ChallengeTable::addChallenge(const CustomChallengeDTO &challenge) {
  if (!challenge.isValid()) {
    qCWarning(lcChallengeTable) << "Refusing to store an invalid challenge — metric:"
                                << static_cast<int>(challenge.metric) << "target:" << challenge.target;
    return 0;
  }

  const QDateTime createdAt = challenge.createdAt.isValid() ? challenge.createdAt : QDateTime::currentDateTimeUtc();
  const QString filter = CustomChallengeDTO::needsFilter(challenge.metric) ? challenge.filter.trimmed() : QString{};

  core::SqlQueryBuilder query;
  QString error;
  query
      .insertInto(g_tableName, {u"title"_s, u"description"_s, u"icon"_s, u"metric"_s, u"target"_s, u"filter"_s,
                                u"starts_on"_s, u"ends_on"_s, u"progress"_s, u"created_at"_s})
      .values({challenge.title.trimmed(), textOrNull(challenge.description.trimmed()), textOrNull(challenge.icon),
               static_cast<int>(challenge.metric), challenge.target, textOrNull(filter), dateOrNull(challenge.startsOn),
               dateOrNull(challenge.endsOn), challenge.progress, createdAt.toString(Qt::ISODate)});

  const qint64 id = _db->insert(query, &error);
  if (id > 0) {
    qCInfo(lcChallengeTable) << "Inserted challenge id:" << id;
  } else {
    qCWarning(lcChallengeTable) << "addChallenge failed:" << error;
  }
  return id;
}

bool ChallengeTable::deleteChallenge(qint64 challengeId) {
  core::SqlQueryBuilder query;
  QString error;
  query.deleteFrom(g_tableName).where(u"id = ?"_s).values({challengeId});

  const int affected = _db->execute(query, &error);
  if (affected <= 0) {
    qCWarning(lcChallengeTable) << "deleteChallenge: nothing deleted for id:" << challengeId << error;
    return false;
  }

  core::SqlQueryBuilder state;
  state.deleteFrom(g_stateTableName).where(u"key = ?"_s).values({CustomChallengeDTO::keyOf(challengeId)});
  _db->execute(state, &error);

  qCInfo(lcChallengeTable) << "Deleted challenge id:" << challengeId;
  return true;
}

bool ChallengeTable::setProgress(qint64 challengeId, int progress) {
  if (progress < 0) {
    return false;
  }
  core::SqlQueryBuilder query;
  QString error;
  query.update(g_tableName).set({u"progress"_s}).where(u"id = ?"_s).values({progress, challengeId});

  const int affected = _db->execute(query, &error);
  if (affected <= 0) {
    qCWarning(lcChallengeTable) << "setProgress: nothing updated for id:" << challengeId << error;
    return false;
  }
  return true;
}

QHash<QString, ChallengeStateDTO> ChallengeTable::getStates() const {
  core::SqlQueryBuilder query;
  QString error;
  query.select({u"key"_s, u"pinned"_s, u"seen_tiers"_s}).from(g_stateTableName);

  const auto rows = _db->select(query, &error);
  if (!error.isEmpty()) {
    qCWarning(lcChallengeTable) << "Failed to load challenge state:" << error;
  }

  QHash<QString, ChallengeStateDTO> states;
  for (const auto &row : rows) {
    states.insert(row.value(u"key"_s).toString(),
                  {.pinned = row.value(u"pinned"_s).toBool(), .seenTiers = row.value(u"seen_tiers"_s).toInt()});
  }
  return states;
}

bool ChallengeTable::ensureState(const QString &key) {
  if (key.isEmpty()) {
    return false;
  }
  core::SqlQueryBuilder query;
  QString error;
  query.insertOrIgnoreInto(g_stateTableName, {u"key"_s}).values({key});
  if (_db->insert(query, &error) < 0) {
    qCWarning(lcChallengeTable) << "ensureState failed for" << key << error;
    return false;
  }
  return true;
}

bool ChallengeTable::setPinned(const QString &key, bool pinned) {
  if (!ensureState(key)) {
    return false;
  }
  core::SqlQueryBuilder query;
  QString error;
  query.update(g_stateTableName).set({u"pinned"_s}).where(u"key = ?"_s).values({pinned ? 1 : 0, key});
  return _db->execute(query, &error) > 0;
}

bool ChallengeTable::setSeenTiers(const QString &key, int seenTiers) {
  if (seenTiers < 0 || !ensureState(key)) {
    return false;
  }
  core::SqlQueryBuilder query;
  QString error;
  query.update(g_stateTableName).set({u"seen_tiers"_s}).where(u"key = ?"_s).values({seenTiers, key});
  return _db->execute(query, &error) > 0;
}

} // namespace readary::services
