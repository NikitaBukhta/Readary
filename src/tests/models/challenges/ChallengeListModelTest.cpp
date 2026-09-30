#include "models/challenges/ChallengeListModel.hpp"
#include "models/challenges/ChallengeFilterProxyModel.hpp"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

using Qt::StringLiterals::operator""_s;

using readary::models::ChallengeFilterProxyModel;
using readary::models::ChallengeListModel;
using readary::services::ChallengeCategory;
using readary::services::ChallengeProgressDTO;
using readary::services::ChallengeSection;

namespace {

using Source = ChallengeFilterProxyModel::Source;

ChallengeProgressDTO rowOf(const QString &key, int current, QList<int> tiers = {10},
                           ChallengeCategory category = ChallengeCategory::Milestones) {
  ChallengeProgressDTO row;
  row.key = key;
  row.category = category;
  row.tiers = std::move(tiers);
  row.current = current;
  for (const int tier : row.tiers) {
    if (current >= tier) {
      ++row.tiersAchieved;
      row.tierDates.append(QDate{2026, 4, 1});
    }
  }
  return row;
}

ChallengeProgressDTO customOf(qint64 id, int current, int target) {
  ChallengeProgressDTO row = rowOf(u"custom:%1"_s.arg(id), current, {target}, ChallengeCategory::Custom);
  row.customId = id;
  row.title = u"Mine %1"_s.arg(id);
  return row;
}

void watchWithTester(QAbstractItemModel &model) {
  new QAbstractItemModelTester{&model, QAbstractItemModelTester::FailureReportingMode::QtTest, &model};
}

QStringList keysOf(const QAbstractItemModel &model) {
  QStringList keys;
  for (int row = 0; row < model.rowCount(); ++row) {
    keys.append(model.data(model.index(row, 0), ChallengeListModel::KeyRole).toString());
  }
  return keys;
}

} // namespace

class ChallengeListModelTest : public QObject {
  Q_OBJECT

private slots:
  void data_exposesEveryRole();
  void data_outOfRange_isEmpty();
  void setChallenges_sameRows_emitsNothing();
  void setChallenges_changedRow_emitsOneDataChanged();
  void setChallenges_insertsRemovesAndMovesWithoutAReset();
  void find_looksUpByKey();

  void proxy_source_splitsBuiltInFromMine();
  void proxy_category_narrowsTheList();
  void proxy_mine_ignoresACategoryPickedElsewhere();
  void proxy_sort_pinnedThenNewThenClosest();
  void proxy_sort_lockedSecretsGoLast();
  void proxy_sort_completedMostRecentFirst();
  void proxy_counts_followTheFilterAndTheData();
};

void ChallengeListModelTest::data_exposesEveryRole() {
  ChallengeListModel model;
  ChallengeProgressDTO row = rowOf(u"bookworm"_s, 6, {1, 5, 10});
  row.metric = readary::services::ChallengeMetric::BooksFinished;
  row.icon = u"📚"_s;
  row.points = 30;
  row.nextPoints = 30;
  row.pinned = true;
  row.seenTiers = 1;
  row.tierDates = {QDate{2026, 1, 1}, QDate{2026, 3, 2}};
  model.setChallenges({row, customOf(4, 1, 3)});

  const QModelIndex first = model.index(0);
  QCOMPARE(first.data(ChallengeListModel::KeyRole).toString(), u"bookworm"_s);
  QCOMPARE(first.data(ChallengeListModel::IconRole).toString(), u"📚"_s);
  QCOMPARE(first.data(ChallengeListModel::TiersRole).toList(), (QVariantList{1, 5, 10}));
  QCOMPARE(first.data(ChallengeListModel::TierCountRole).toInt(), 3);
  QCOMPARE(first.data(ChallengeListModel::TiersAchievedRole).toInt(), 2);
  QCOMPARE(first.data(ChallengeListModel::CurrentRole).toInt(), 6);
  QCOMPARE(first.data(ChallengeListModel::TargetRole).toInt(), 10);
  QCOMPARE(first.data(ChallengeListModel::RatioRole).toDouble(), 0.6);
  QCOMPARE(first.data(ChallengeListModel::PointsRole).toInt(), 30);
  QCOMPARE(first.data(ChallengeListModel::AchievedOnRole).toString(), u"2026-03-02"_s);
  QCOMPARE(first.data(ChallengeListModel::EndsOnRole).toString(), QString{});
  QCOMPARE(first.data(ChallengeListModel::SectionRole).toInt(), static_cast<int>(ChallengeSection::Active));
  QCOMPARE(first.data(ChallengeListModel::PinnedRole).toBool(), true);
  QCOMPARE(first.data(ChallengeListModel::NewRole).toBool(), true);
  QCOMPARE(first.data(ChallengeListModel::CustomRole).toBool(), false);
  QCOMPARE(first.data(ChallengeListModel::HiddenRole).toBool(), false);

  const QModelIndex second = model.index(1);
  QCOMPARE(second.data(ChallengeListModel::CustomIdRole).toLongLong(), 4);
  QCOMPARE(second.data(ChallengeListModel::CustomRole).toBool(), true);
  QCOMPARE(second.data(ChallengeListModel::TitleRole).toString(), u"Mine 4"_s);
  QCOMPARE(second.data(ChallengeListModel::CategoryRole).toInt(), static_cast<int>(ChallengeCategory::Custom));

  const auto roles = model.roleNames();
  QCOMPARE(roles.value(ChallengeListModel::NewRole), QByteArray{"isNew"});
  QCOMPARE(roles.size(), ChallengeListModel::CustomRole - ChallengeListModel::KeyRole + 1);
}

void ChallengeListModelTest::data_outOfRange_isEmpty() {
  ChallengeListModel model;
  model.setChallenges({rowOf(u"a"_s, 0)});
  QVERIFY(!model.data(model.index(5), ChallengeListModel::KeyRole).isValid());
  QVERIFY(!model.data(model.index(0), Qt::DisplayRole).isValid());
  QCOMPARE(model.rowCount(model.index(0)), 0);
}

void ChallengeListModelTest::setChallenges_sameRows_emitsNothing() {
  ChallengeListModel model;
  model.setChallenges({rowOf(u"a"_s, 1), rowOf(u"b"_s, 2)});
  QSignalSpy changed{&model, &QAbstractItemModel::dataChanged};
  QSignalSpy inserted{&model, &QAbstractItemModel::rowsInserted};
  model.setChallenges({rowOf(u"a"_s, 1), rowOf(u"b"_s, 2)});
  QCOMPARE(changed.count(), 0);
  QCOMPARE(inserted.count(), 0);
}

void ChallengeListModelTest::setChallenges_changedRow_emitsOneDataChanged() {
  ChallengeListModel model;
  watchWithTester(model);
  model.setChallenges({rowOf(u"a"_s, 1), rowOf(u"b"_s, 2)});
  QSignalSpy changed{&model, &QAbstractItemModel::dataChanged};
  QSignalSpy reset{&model, &QAbstractItemModel::modelReset};

  model.setChallenges({rowOf(u"a"_s, 1), rowOf(u"b"_s, 3)});
  QCOMPARE(changed.count(), 1);
  QCOMPARE(changed.first().first().toModelIndex().row(), 1);
  QCOMPARE(reset.count(), 0);
}

void ChallengeListModelTest::setChallenges_insertsRemovesAndMovesWithoutAReset() {
  ChallengeListModel model;
  watchWithTester(model);
  model.setChallenges({rowOf(u"a"_s, 0), rowOf(u"b"_s, 0), rowOf(u"c"_s, 0)});
  QSignalSpy reset{&model, &QAbstractItemModel::modelReset};

  model.setChallenges({rowOf(u"c"_s, 0), rowOf(u"d"_s, 0), rowOf(u"a"_s, 0)});
  QCOMPARE(keysOf(model), (QStringList{u"c"_s, u"d"_s, u"a"_s}));
  model.setChallenges({});
  QCOMPARE(model.rowCount(), 0);
  QCOMPARE(reset.count(), 0);
}

void ChallengeListModelTest::find_looksUpByKey() {
  ChallengeListModel model;
  model.setChallenges({rowOf(u"a"_s, 0), rowOf(u"b"_s, 4)});
  QVERIFY(model.find(u"b"_s) != nullptr);
  QCOMPARE(model.find(u"b"_s)->current, 4);
  QVERIFY(model.find(u"zzz"_s) == nullptr);
}

void ChallengeListModelTest::proxy_source_splitsBuiltInFromMine() {
  ChallengeListModel model;
  ChallengeFilterProxyModel proxy;
  watchWithTester(proxy);
  proxy.setSourceModel(&model);
  model.setChallenges({rowOf(u"a"_s, 0), customOf(1, 0, 3), rowOf(u"b"_s, 0)});

  QCOMPARE(proxy.rowCount(), 3);
  proxy.setSource(Source::BuiltIn);
  QCOMPARE(keysOf(proxy), (QStringList{u"a"_s, u"b"_s}));
  proxy.setSource(Source::Mine);
  QCOMPARE(keysOf(proxy), (QStringList{u"custom:1"_s}));
  QCOMPARE(proxy.activeCount(), 1);
  proxy.setSource(Source::All);
  QCOMPARE(proxy.rowCount(), 3);
}

void ChallengeListModelTest::proxy_category_narrowsTheList() {
  ChallengeListModel model;
  ChallengeFilterProxyModel proxy;
  proxy.setSourceModel(&model);
  model.setChallenges({rowOf(u"a"_s, 0, {1}, ChallengeCategory::Habits), rowOf(u"b"_s, 0),
                       rowOf(u"c"_s, 0, {1}, ChallengeCategory::Habits)});

  proxy.setCategory(static_cast<int>(ChallengeCategory::Habits));
  QCOMPARE(keysOf(proxy), (QStringList{u"a"_s, u"c"_s}));
  proxy.setCategory(static_cast<int>(ChallengeCategory::Feats));
  QCOMPARE(proxy.rowCount(), 0);
  proxy.setCategory(ChallengeFilterProxyModel::kAnyCategory);
  QCOMPARE(proxy.rowCount(), 3);
}

void ChallengeListModelTest::proxy_mine_ignoresACategoryPickedElsewhere() {
  ChallengeListModel model;
  ChallengeFilterProxyModel proxy;
  proxy.setSourceModel(&model);
  model.setChallenges({rowOf(u"a"_s, 0, {1}, ChallengeCategory::Habits), customOf(1, 0, 3)});

  proxy.setCategory(static_cast<int>(ChallengeCategory::Habits));
  proxy.setSource(Source::Mine);
  QCOMPARE(keysOf(proxy), (QStringList{u"custom:1"_s}));
  QCOMPARE(proxy.activeCount(), 1);

  proxy.setSource(Source::BuiltIn);
  QCOMPARE(keysOf(proxy), (QStringList{u"a"_s}));
}

void ChallengeListModelTest::proxy_sort_pinnedThenNewThenClosest() {
  ChallengeListModel model;
  ChallengeFilterProxyModel proxy;
  proxy.setSourceModel(&model);

  ChallengeProgressDTO far = rowOf(u"far"_s, 1);
  ChallengeProgressDTO close = rowOf(u"close"_s, 9);
  ChallengeProgressDTO pinned = rowOf(u"pinned"_s, 0);
  pinned.pinned = true;
  ChallengeProgressDTO fresh = rowOf(u"fresh"_s, 3, {2, 10});
  ChallengeProgressDTO tie = rowOf(u"tie"_s, 1);
  model.setChallenges({far, close, pinned, fresh, tie});

  QCOMPARE(keysOf(proxy), (QStringList{u"pinned"_s, u"fresh"_s, u"close"_s, u"far"_s, u"tie"_s}));

  close.current = 0;
  model.setChallenges({far, close, pinned, fresh, tie});
  QCOMPARE(keysOf(proxy), (QStringList{u"pinned"_s, u"fresh"_s, u"far"_s, u"tie"_s, u"close"_s}));
}

void ChallengeListModelTest::proxy_sort_lockedSecretsGoLast() {
  ChallengeListModel model;
  ChallengeFilterProxyModel proxy;
  proxy.setSourceModel(&model);
  ChallengeProgressDTO secret = rowOf(u"secret"_s, 0, {1}, ChallengeCategory::Secret);
  secret.secret = true;
  model.setChallenges({secret, rowOf(u"plain"_s, 0)});
  QCOMPARE(keysOf(proxy), (QStringList{u"plain"_s, u"secret"_s}));
}

void ChallengeListModelTest::proxy_sort_completedMostRecentFirst() {
  ChallengeListModel model;
  ChallengeFilterProxyModel proxy;
  proxy.setSourceModel(&model);
  ChallengeProgressDTO older = rowOf(u"older"_s, 10);
  older.seenTiers = 1;
  older.tierDates = {QDate{2026, 1, 1}};
  ChallengeProgressDTO newer = rowOf(u"newer"_s, 10);
  newer.seenTiers = 1;
  newer.tierDates = {QDate{2026, 3, 1}};
  model.setChallenges({older, newer});
  QCOMPARE(keysOf(proxy), (QStringList{u"newer"_s, u"older"_s}));
}

void ChallengeListModelTest::proxy_counts_followTheFilterAndTheData() {
  ChallengeListModel model;
  ChallengeFilterProxyModel proxy;
  proxy.setSourceModel(&model);
  QSignalSpy counts{&proxy, &ChallengeFilterProxyModel::countsChanged};

  ChallengeProgressDTO expired = customOf(2, 0, 5);
  expired.expired = true;
  model.setChallenges({rowOf(u"a"_s, 10), rowOf(u"b"_s, 0), customOf(1, 3, 3), expired});
  QCOMPARE(proxy.activeCount(), 1);
  QCOMPARE(proxy.completedCount(), 2);
  QCOMPARE(proxy.expiredCount(), 1);
  QVERIFY(counts.count() > 0);

  proxy.setSource(Source::BuiltIn);
  QCOMPARE(proxy.activeCount(), 1);
  QCOMPARE(proxy.completedCount(), 1);
  QCOMPARE(proxy.expiredCount(), 0);

  model.setChallenges({rowOf(u"a"_s, 10), rowOf(u"b"_s, 10), customOf(1, 3, 3), expired});
  QCOMPARE(proxy.activeCount(), 0);
  QCOMPARE(proxy.completedCount(), 2);
}

QTEST_GUILESS_MAIN(ChallengeListModelTest)
#include "ChallengeListModelTest.moc"
