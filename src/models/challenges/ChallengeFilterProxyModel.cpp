#include "models/challenges/ChallengeFilterProxyModel.hpp"

#include "models/challenges/ChallengeListModel.hpp"
#include "services/dto/ChallengeProgressDTO.hpp"

#include <utility>

namespace readary::models {

namespace {

using Roles = ChallengeListModel::Roles;
using services::ChallengeSection;

int sectionOf(const QModelIndex &index) { return index.data(Roles::SectionRole).toInt(); }

} // namespace

ChallengeFilterProxyModel::ChallengeFilterProxyModel(QObject *parent) : QSortFilterProxyModel{parent} {
  setDynamicSortFilter(true);
  sort(0);

  connect(this, &QAbstractItemModel::rowsInserted, this, &ChallengeFilterProxyModel::recount);
  connect(this, &QAbstractItemModel::rowsRemoved, this, &ChallengeFilterProxyModel::recount);
  connect(this, &QAbstractItemModel::modelReset, this, &ChallengeFilterProxyModel::recount);
  connect(this, &QAbstractItemModel::layoutChanged, this, &ChallengeFilterProxyModel::recount);
  connect(this, &QAbstractItemModel::dataChanged, this, &ChallengeFilterProxyModel::recount);
}

ChallengeFilterProxyModel::Source ChallengeFilterProxyModel::source() const { return _source; }

void ChallengeFilterProxyModel::setSource(Source source) {
  if (_source == source) {
    return;
  }
  beginFilterUpdate();
  _source = source;
  endFilterUpdate();
  recount();
}

int ChallengeFilterProxyModel::category() const { return _category; }

void ChallengeFilterProxyModel::setCategory(int category) {
  if (_category == category) {
    return;
  }
  beginFilterUpdate();
  _category = category;
  endFilterUpdate();
  recount();
}

void ChallengeFilterProxyModel::beginFilterUpdate() {
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
  beginFilterChange();
#endif
}

void ChallengeFilterProxyModel::endFilterUpdate() {
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
  endFilterChange();
#else
  invalidateFilter();
#endif
}

int ChallengeFilterProxyModel::activeCount() const { return _activeCount; }

int ChallengeFilterProxyModel::completedCount() const { return _completedCount; }

int ChallengeFilterProxyModel::expiredCount() const { return _expiredCount; }

bool ChallengeFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const {
  const QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
  const bool custom = index.data(Roles::CustomRole).toBool();
  if ((_source == Source::BuiltIn && custom) || (_source == Source::Mine && !custom)) {
    return false;
  }
  // The category chips are built-in categories; the Mine tab hides them, so a
  // category picked on another tab must not empty it.
  return _source == Source::Mine || _category == kAnyCategory || index.data(Roles::CategoryRole).toInt() == _category;
}

bool ChallengeFilterProxyModel::lessThan(const QModelIndex &left, const QModelIndex &right) const {
  // Section first: the page puts a ListView section header over each group,
  // which only works when a section's rows are contiguous.
  if (sectionOf(left) != sectionOf(right)) {
    return sectionOf(left) < sectionOf(right);
  }
  const auto flag = [&left, &right](int role) {
    return std::pair{left.data(role).toBool(), right.data(role).toBool()};
  };

  if (const auto [l, r] = flag(Roles::PinnedRole); l != r) {
    return l;
  }
  if (const auto [l, r] = flag(Roles::NewRole); l != r) {
    return l;
  }
  if (const auto [l, r] = flag(Roles::HiddenRole); l != r) {
    return r;
  }
  if (sectionOf(left) == static_cast<int>(ChallengeSection::Completed) &&
      sectionOf(right) == static_cast<int>(ChallengeSection::Completed)) {
    const QString leftOn = left.data(Roles::AchievedOnRole).toString();
    const QString rightOn = right.data(Roles::AchievedOnRole).toString();
    if (leftOn != rightOn) {
      return leftOn > rightOn;
    }
  } else {
    const double leftRatio = left.data(Roles::RatioRole).toDouble();
    const double rightRatio = right.data(Roles::RatioRole).toDouble();
    if (leftRatio != rightRatio) {
      return leftRatio > rightRatio;
    }
  }
  return left.row() < right.row();
}

void ChallengeFilterProxyModel::recount() {
  int active = 0;
  int completed = 0;
  int expired = 0;
  for (int row = 0; row < rowCount(); ++row) {
    switch (static_cast<ChallengeSection>(sectionOf(index(row, 0)))) {
    case ChallengeSection::Completed:
      ++completed;
      break;
    case ChallengeSection::Expired:
      ++expired;
      break;
    case ChallengeSection::Active:
      ++active;
      break;
    }
  }
  if (active == _activeCount && completed == _completedCount && expired == _expiredCount) {
    return;
  }
  _activeCount = active;
  _completedCount = completed;
  _expiredCount = expired;
  emit countsChanged();
}

} // namespace readary::models
