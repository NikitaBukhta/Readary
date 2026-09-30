#include "models/challenges/ChallengeListModel.hpp"

#include <QVariantList>

#include <algorithm>

namespace readary::models {

namespace {

using services::ChallengeProgressDTO;

QVariant isoOrEmpty(QDate date) { return date.isValid() ? date.toString(Qt::ISODate) : QString{}; }

QVariantList tiersOf(const ChallengeProgressDTO &row) {
  QVariantList tiers;
  tiers.reserve(row.tiers.size());
  for (const int tier : row.tiers) {
    tiers.append(tier);
  }
  return tiers;
}

qsizetype findKey(const QList<ChallengeProgressDTO> &list, const QString &key, qsizetype from) {
  for (qsizetype row = from; row < list.size(); ++row) {
    if (list.at(row).key == key) {
      return row;
    }
  }
  return -1;
}

} // namespace

ChallengeListModel::ChallengeListModel(QObject *parent) : QAbstractListModel{parent} {}

int ChallengeListModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : static_cast<int>(_challenges.size());
}

QVariant ChallengeListModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() < 0 || index.row() >= _challenges.size()) {
    return {};
  }
  const ChallengeProgressDTO &row = _challenges.at(index.row());
  switch (role) {
  case KeyRole:
    return row.key;
  case CustomIdRole:
    return row.customId;
  case CategoryRole:
    return static_cast<int>(row.category);
  case MetricRole:
    return static_cast<int>(row.metric);
  case ParamRole:
    return row.param;
  case FilterRole:
    return row.filter;
  case TitleRole:
    return row.title;
  case DescriptionRole:
    return row.description;
  case IconRole:
    return row.icon;
  case SecretRole:
    return row.secret;
  case HiddenRole:
    return row.isHidden();
  case TiersRole:
    return tiersOf(row);
  case TierCountRole:
    return static_cast<int>(row.tiers.size());
  case TiersAchievedRole:
    return row.tiersAchieved;
  case CurrentRole:
    return row.current;
  case TargetRole:
    return row.target();
  case RatioRole:
    return row.ratio();
  case PointsRole:
    return row.points;
  case NextPointsRole:
    return row.nextPoints;
  case AchievedOnRole:
    return isoOrEmpty(row.achievedOn());
  case EndsOnRole:
    return isoOrEmpty(row.endsOn);
  case DaysLeftRole:
    return row.daysLeft;
  case SectionRole:
    return static_cast<int>(row.section());
  case PinnedRole:
    return row.pinned;
  case NewRole:
    return row.isNew();
  case CustomRole:
    return row.isCustom();
  default:
    return {};
  }
}

QHash<int, QByteArray> ChallengeListModel::roleNames() const {
  return {
      {KeyRole, "key"},
      {CustomIdRole, "customId"},
      {CategoryRole, "category"},
      {MetricRole, "metric"},
      {ParamRole, "param"},
      {FilterRole, "filter"},
      {TitleRole, "title"},
      {DescriptionRole, "description"},
      {IconRole, "icon"},
      {SecretRole, "secret"},
      {HiddenRole, "hidden"},
      {TiersRole, "tiers"},
      {TierCountRole, "tierCount"},
      {TiersAchievedRole, "tiersAchieved"},
      {CurrentRole, "current"},
      {TargetRole, "target"},
      {RatioRole, "ratio"},
      {PointsRole, "points"},
      {NextPointsRole, "nextPoints"},
      {AchievedOnRole, "achievedOn"},
      {EndsOnRole, "endsOn"},
      {DaysLeftRole, "daysLeft"},
      {SectionRole, "section"},
      {PinnedRole, "pinned"},
      {NewRole, "isNew"},
      {CustomRole, "custom"},
  };
}

const QList<ChallengeProgressDTO> &ChallengeListModel::challenges() const { return _challenges; }

const ChallengeProgressDTO *ChallengeListModel::find(const QString &key) const {
  const qsizetype row = findKey(_challenges, key, 0);
  return row < 0 ? nullptr : &_challenges.at(row);
}

void ChallengeListModel::setChallenges(const QList<ChallengeProgressDTO> &challenges) {
  for (qsizetype row = _challenges.size() - 1; row >= 0; --row) {
    if (findKey(challenges, _challenges.at(row).key, 0) < 0) {
      beginRemoveRows({}, static_cast<int>(row), static_cast<int>(row));
      _challenges.removeAt(row);
      endRemoveRows();
    }
  }

  for (qsizetype row = 0; row < challenges.size(); ++row) {
    const ChallengeProgressDTO &wanted = challenges.at(row);
    if (row < _challenges.size() && _challenges.at(row).key == wanted.key) {
      updateRow(row, wanted);
      continue;
    }
    const qsizetype from = findKey(_challenges, wanted.key, row + 1);
    if (from < 0) {
      beginInsertRows({}, static_cast<int>(row), static_cast<int>(row));
      _challenges.insert(row, wanted);
      endInsertRows();
      continue;
    }
    beginMoveRows({}, static_cast<int>(from), static_cast<int>(from), {}, static_cast<int>(row));
    _challenges.move(from, row);
    endMoveRows();
    updateRow(row, wanted);
  }
}

void ChallengeListModel::updateRow(qsizetype row, const ChallengeProgressDTO &challenge) {
  if (_challenges.at(row) == challenge) {
    return;
  }
  _challenges.replace(row, challenge);
  const QModelIndex changed = index(static_cast<int>(row));
  emit dataChanged(changed, changed);
}

} // namespace readary::models
