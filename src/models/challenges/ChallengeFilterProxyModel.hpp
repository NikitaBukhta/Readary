#ifndef READARY_MODELS_CHALLENGES_CHALLENGEFILTERPROXYMODEL_HPP
#define READARY_MODELS_CHALLENGES_CHALLENGEFILTERPROXYMODEL_HPP

#include <QSortFilterProxyModel>
#include <QtQml/qqmlregistration.h>

#include <cstdint>

namespace readary::models {

// What the challenges page lists: one source tab (all / built-in / mine) and
// optionally one category, grouped in progress → completed → time is up, and
// inside a group ordered pinned → newly unlocked → closest to done, with locked
// secrets last. Completed rows go most recent first.
class ChallengeFilterProxyModel : public QSortFilterProxyModel {
  Q_OBJECT
  QML_ANONYMOUS

  Q_PROPERTY(int activeCount READ activeCount NOTIFY countsChanged FINAL)
  Q_PROPERTY(int completedCount READ completedCount NOTIFY countsChanged FINAL)
  Q_PROPERTY(int expiredCount READ expiredCount NOTIFY countsChanged FINAL)

public:
  enum class Source : std::uint8_t {
    All,
    BuiltIn,
    Mine,
  };

  static constexpr int kAnyCategory = -1;

  explicit ChallengeFilterProxyModel(QObject *parent = nullptr);

  Source source() const;
  void setSource(Source source);
  int category() const;
  void setCategory(int category);

  int activeCount() const;
  int completedCount() const;
  int expiredCount() const;

signals:
  void countsChanged();

protected:
  bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
  bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
  void beginFilterUpdate();
  void endFilterUpdate();
  void recount();

  Source _source = Source::All;
  int _category = kAnyCategory;
  int _activeCount = 0;
  int _completedCount = 0;
  int _expiredCount = 0;
};

} // namespace readary::models

#endif // READARY_MODELS_CHALLENGES_CHALLENGEFILTERPROXYMODEL_HPP
