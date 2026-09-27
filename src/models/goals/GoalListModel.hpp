#ifndef READARY_MODELS_GOALS_GOALLISTMODEL_HPP
#define READARY_MODELS_GOALS_GOALLISTMODEL_HPP

#include "services/dto/GoalProgressDTO.hpp"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace readary::models {

// Active goals first — the nearest deadline on top — then the archived ones.
// setGoals() syncs row by row (move / insert / remove / dataChanged, matched on
// the goal id) rather than resetting: a reset rebuilds every delegate, which
// is what made one +1 on a card redraw the whole page.
class GoalListModel : public QAbstractListModel {
  Q_OBJECT
  QML_ANONYMOUS

  Q_PROPERTY(int activeCount READ activeCount NOTIFY countsChanged FINAL)
  Q_PROPERTY(int archivedCount READ archivedCount NOTIFY countsChanged FINAL)

public:
  enum Roles {
    GoalIdRole = Qt::UserRole + 1,
    MetricRole,
    PeriodRole,
    RepeatEveryRole,
    TitleRole,
    TargetRole,
    CurrentRole,
    ExpectedRole,
    RatioRole,
    PaceRole,
    DaysLeftRole,
    PerDayNeededRole,
    PeriodStartRole,
    PeriodEndRole,
    ArchivedRole,
    ManualRole,
  };
  Q_ENUM(Roles)

  explicit GoalListModel(QObject *parent = nullptr);

  int rowCount(const QModelIndex &parent = QModelIndex()) const override;
  QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
  QHash<int, QByteArray> roleNames() const override;

  int activeCount() const;
  int archivedCount() const;

  const QList<services::GoalProgressDTO> &goals() const;
  void setGoals(QList<services::GoalProgressDTO> goals);

signals:
  void countsChanged();

private:
  void updateRow(qsizetype row, const services::GoalProgressDTO &goal);

  QList<services::GoalProgressDTO> _goals;
  int _activeCount = 0;
};

} // namespace readary::models

#endif // READARY_MODELS_GOALS_GOALLISTMODEL_HPP
