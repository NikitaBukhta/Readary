#ifndef READARY_SERVICES_GOALTABLE_HPP
#define READARY_SERVICES_GOALTABLE_HPP

#include "core/db/DatabaseManager.hpp"
#include "services/dto/ReadingGoalDTO.hpp"

#include <QList>
#include <memory>

namespace readary::services {

class GoalTable {
public:
  explicit GoalTable(std::shared_ptr<core::DatabaseManager> db);

  QList<ReadingGoalDTO> getAllGoals() const;
  qint64 addGoal(const ReadingGoalDTO &goal);
  bool deleteGoal(qint64 goalId);
  bool setProgress(qint64 goalId, int progress);

private:
  std::shared_ptr<core::DatabaseManager> _db;
};

} // namespace readary::services

#endif // READARY_SERVICES_GOALTABLE_HPP
