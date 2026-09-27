#include "services/storage/GoalTable.hpp"

#include "core/db/SqlQueryBuilder.hpp"

#include <QDateTime>
#include <QLoggingCategory>
#include <QMetaType>

#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {
Q_LOGGING_CATEGORY(lcGoalTable, "readary.services.goals")

constexpr QLatin1StringView g_tableName{"goals"};

QVariant textOrNull(const QString &text) {
  return text.isEmpty() ? QVariant{QMetaType::fromType<QString>()} : QVariant{text};
}

QVariant dateOrNull(QDate date) {
  return date.isValid() ? QVariant{date.toString(Qt::ISODate)} : QVariant{QMetaType::fromType<QString>()};
}
} // namespace

namespace readary::services {

GoalTable::GoalTable(std::shared_ptr<core::DatabaseManager> db) : _db{std::move(db)} {}

QList<ReadingGoalDTO> GoalTable::getAllGoals() const {
  core::SqlQueryBuilder query;
  QString error;

  query
      .select({u"id"_s, u"metric"_s, u"period"_s, u"repeat_every"_s, u"target"_s, u"title"_s, u"starts_on"_s,
               u"ends_on"_s, u"progress"_s, u"created_at"_s})
      .from(g_tableName)
      .orderBy(u"id"_s);

  const auto rows = _db->select(query, &error);
  if (!error.isEmpty()) {
    qCWarning(lcGoalTable) << "Failed to load reading goals:" << error;
  }

  QList<ReadingGoalDTO> goals;
  goals.reserve(rows.size());
  for (const auto &row : rows) {
    goals.append(ReadingGoalDTO::fromMap(row));
  }
  return goals;
}

qint64 GoalTable::addGoal(const ReadingGoalDTO &goal) {
  if (!goal.isValid()) {
    qCWarning(lcGoalTable) << "Refusing to store an invalid goal — metric:" << static_cast<int>(goal.metric)
                           << "period:" << static_cast<int>(goal.period) << "target:" << goal.target;
    return 0;
  }

  const QDateTime createdAt = goal.createdAt.isValid() ? goal.createdAt : QDateTime::currentDateTimeUtc();

  core::SqlQueryBuilder query;
  QString error;
  query
      .insertInto(g_tableName, {u"metric"_s, u"period"_s, u"repeat_every"_s, u"target"_s, u"title"_s, u"starts_on"_s,
                                u"ends_on"_s, u"progress"_s, u"created_at"_s})
      .values({static_cast<int>(goal.metric), static_cast<int>(goal.period), goal.repeatEvery, goal.target,
               textOrNull(goal.title.trimmed()), dateOrNull(goal.startsOn), dateOrNull(goal.endsOn), goal.progress,
               createdAt.toString(Qt::ISODate)});

  const qint64 id = _db->insert(query, &error);
  if (id > 0) {
    qCInfo(lcGoalTable) << "Inserted goal id:" << id;
  } else {
    qCWarning(lcGoalTable) << "addGoal failed:" << error;
  }
  return id;
}

bool GoalTable::deleteGoal(qint64 goalId) {
  core::SqlQueryBuilder query;
  QString error;
  query.deleteFrom(g_tableName).where(u"id = ?"_s).values({goalId});

  const int affected = _db->execute(query, &error);
  if (affected <= 0) {
    qCWarning(lcGoalTable) << "deleteGoal: nothing deleted for id:" << goalId << error;
    return false;
  }
  qCInfo(lcGoalTable) << "Deleted goal id:" << goalId;
  return true;
}

bool GoalTable::setProgress(qint64 goalId, int progress) {
  if (progress < 0) {
    return false;
  }
  core::SqlQueryBuilder query;
  QString error;
  query.update(g_tableName).set({u"progress"_s}).where(u"id = ?"_s).values({progress, goalId});

  const int affected = _db->execute(query, &error);
  if (affected <= 0) {
    qCWarning(lcGoalTable) << "setProgress: nothing updated for id:" << goalId << error;
    return false;
  }
  return true;
}

} // namespace readary::services
