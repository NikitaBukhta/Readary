#ifndef READARY_MODELS_CHALLENGES_CHALLENGELISTMODEL_HPP
#define READARY_MODELS_CHALLENGES_CHALLENGELISTMODEL_HPP

#include "services/dto/ChallengeProgressDTO.hpp"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace readary::models {

// Catalog order, then the reader's own challenges by id. setChallenges() syncs
// row by row on the challenge key, like GoalListModel, so a +1 on one card does
// not rebuild every delegate.
class ChallengeListModel : public QAbstractListModel {
  Q_OBJECT
  QML_ANONYMOUS

public:
  enum Roles {
    KeyRole = Qt::UserRole + 1,
    CustomIdRole,
    CategoryRole,
    MetricRole,
    ParamRole,
    FilterRole,
    TitleRole,
    DescriptionRole,
    IconRole,
    SecretRole,
    HiddenRole,
    TiersRole,
    TierCountRole,
    TiersAchievedRole,
    CurrentRole,
    TargetRole,
    RatioRole,
    PointsRole,
    NextPointsRole,
    AchievedOnRole,
    EndsOnRole,
    DaysLeftRole,
    SectionRole,
    PinnedRole,
    NewRole,
    CustomRole,
  };
  Q_ENUM(Roles)

  explicit ChallengeListModel(QObject *parent = nullptr);

  int rowCount(const QModelIndex &parent = QModelIndex()) const override;
  QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
  QHash<int, QByteArray> roleNames() const override;

  const QList<services::ChallengeProgressDTO> &challenges() const;
  const services::ChallengeProgressDTO *find(const QString &key) const;
  void setChallenges(const QList<services::ChallengeProgressDTO> &challenges);

private:
  void updateRow(qsizetype row, const services::ChallengeProgressDTO &challenge);

  QList<services::ChallengeProgressDTO> _challenges;
};

} // namespace readary::models

#endif // READARY_MODELS_CHALLENGES_CHALLENGELISTMODEL_HPP
