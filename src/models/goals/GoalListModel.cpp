#include "models/goals/GoalListModel.hpp"

#include <algorithm>

namespace readary::models {

GoalListModel::GoalListModel(QObject *parent) : QAbstractListModel{parent} {}

int GoalListModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : static_cast<int>(_goals.size());
}

QVariant GoalListModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() < 0 || index.row() >= _goals.size()) {
    return {};
  }
  const services::GoalProgressDTO &row = _goals.at(index.row());
  switch (role) {
  case GoalIdRole:
    return row.goal.id;
  case MetricRole:
    return static_cast<int>(row.goal.metric);
  case PeriodRole:
    return static_cast<int>(row.goal.period);
  case RepeatEveryRole:
    return row.goal.repeatEvery;
  case TitleRole:
    return row.goal.title;
  case TargetRole:
    return row.goal.target;
  case CurrentRole:
    return row.current;
  case ExpectedRole:
    return row.expected;
  case RatioRole:
    return row.goal.target > 0 ? std::min(1.0, static_cast<double>(row.current) / row.goal.target) : 0.0;
  case PaceRole:
    return static_cast<int>(row.pace);
  case DaysLeftRole:
    return row.daysLeft;
  case PerDayNeededRole:
    return row.perDayNeeded;
  case PeriodStartRole:
    return row.from.toString(Qt::ISODate);
  case PeriodEndRole:
    return row.to.toString(Qt::ISODate);
  case ArchivedRole:
    return row.isArchived();
  case ManualRole:
    return row.goal.metric == services::GoalMetric::Custom;
  default:
    return {};
  }
}

QHash<int, QByteArray> GoalListModel::roleNames() const {
  return {
      {GoalIdRole, "goalId"},
      {MetricRole, "metric"},
      {PeriodRole, "period"},
      {RepeatEveryRole, "repeatEvery"},
      {TitleRole, "title"},
      {TargetRole, "target"},
      {CurrentRole, "current"},
      {ExpectedRole, "expected"},
      {RatioRole, "ratio"},
      {PaceRole, "pace"},
      {DaysLeftRole, "daysLeft"},
      {PerDayNeededRole, "perDayNeeded"},
      {PeriodStartRole, "periodStart"},
      {PeriodEndRole, "periodEnd"},
      {ArchivedRole, "archived"},
      {ManualRole, "manual"},
  };
}

int GoalListModel::activeCount() const { return _activeCount; }

int GoalListModel::archivedCount() const { return static_cast<int>(_goals.size()) - _activeCount; }

const QList<services::GoalProgressDTO> &GoalListModel::goals() const { return _goals; }

void GoalListModel::setGoals(QList<services::GoalProgressDTO> goals) {
  std::ranges::stable_sort(goals, [](const services::GoalProgressDTO &lhs, const services::GoalProgressDTO &rhs) {
    if (lhs.isArchived() != rhs.isArchived()) {
      return !lhs.isArchived();
    }
    if (lhs.isArchived()) {
      return lhs.to > rhs.to;
    }
    return lhs.to < rhs.to;
  });

  const auto idAt = [](const QList<services::GoalProgressDTO> &list, qsizetype row) { return list.at(row).goal.id; };
  const auto findId = [](const QList<services::GoalProgressDTO> &list, qint64 id, qsizetype from) -> qsizetype {
    for (qsizetype row = from; row < list.size(); ++row) {
      if (list.at(row).goal.id == id) {
        return row;
      }
    }
    return -1;
  };

  for (qsizetype row = _goals.size() - 1; row >= 0; --row) {
    if (findId(goals, idAt(_goals, row), 0) < 0) {
      beginRemoveRows({}, static_cast<int>(row), static_cast<int>(row));
      _goals.removeAt(row);
      endRemoveRows();
    }
  }

  for (qsizetype row = 0; row < goals.size(); ++row) {
    const services::GoalProgressDTO &wanted = goals.at(row);
    if (row < _goals.size() && idAt(_goals, row) == wanted.goal.id) {
      updateRow(row, wanted);
      continue;
    }
    const qsizetype from = findId(_goals, wanted.goal.id, row + 1);
    if (from < 0) {
      beginInsertRows({}, static_cast<int>(row), static_cast<int>(row));
      _goals.insert(row, wanted);
      endInsertRows();
      continue;
    }
    beginMoveRows({}, static_cast<int>(from), static_cast<int>(from), {}, static_cast<int>(row));
    _goals.move(from, row);
    endMoveRows();
    updateRow(row, wanted);
  }

  const int oldActive = _activeCount;
  const int oldArchived = archivedCount();
  _activeCount = static_cast<int>(
      std::ranges::count_if(_goals, [](const services::GoalProgressDTO &goal) { return !goal.isArchived(); }));
  if (oldActive != _activeCount || oldArchived != archivedCount()) {
    emit countsChanged();
  }
}

void GoalListModel::updateRow(qsizetype row, const services::GoalProgressDTO &goal) {
  if (_goals.at(row) == goal) {
    return;
  }
  _goals.replace(row, goal);
  const QModelIndex changed = index(static_cast<int>(row));
  emit dataChanged(changed, changed);
}

} // namespace readary::models
