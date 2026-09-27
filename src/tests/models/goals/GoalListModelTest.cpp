#include "models/goals/GoalListModel.hpp"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

using readary::models::GoalListModel;
using readary::services::GoalPace;
using readary::services::GoalProgressDTO;

namespace {

GoalProgressDTO rowOf(qint64 id, int dayOfMonth, int current = 0) {
  GoalProgressDTO row;
  row.goal.id = id;
  row.goal.target = 10;
  row.from = QDate{2026, 4, 1};
  row.to = QDate{2026, 4, dayOfMonth};
  row.current = current;
  row.daysLeft = 1;
  return row;
}

// Parented to the model, so it lives exactly as long and checks every change.
void watchWithTester(GoalListModel &model) {
  new QAbstractItemModelTester{&model, QAbstractItemModelTester::FailureReportingMode::QtTest, &model};
}

QList<qint64> idsOf(const GoalListModel &model) {
  QList<qint64> ids;
  for (int row = 0; row < model.rowCount(); ++row) {
    ids.append(model.data(model.index(row, 0), GoalListModel::GoalIdRole).toLongLong());
  }
  return ids;
}

} // namespace

class GoalListModelTest : public QObject {
  Q_OBJECT

private slots:
  void setGoals_ordersByTheNearestEnd();
  void setGoals_sameRows_emitsNothing();
  void setGoals_changedRow_emitsOneDataChanged();
  void setGoals_insertsRemovesAndMovesWithoutAReset();
  void setGoals_archivedRows_sinkAndAreCounted();
};

void GoalListModelTest::setGoals_ordersByTheNearestEnd() {
  GoalListModel model;
  watchWithTester(model);

  model.setGoals({rowOf(1, 30), rowOf(2, 10), rowOf(3, 20)});
  QCOMPARE(idsOf(model), (QList<qint64>{2, 3, 1}));
}

void GoalListModelTest::setGoals_sameRows_emitsNothing() {
  GoalListModel model;
  model.setGoals({rowOf(1, 30), rowOf(2, 10)});

  QSignalSpy changedSpy{&model, &QAbstractItemModel::dataChanged};
  QSignalSpy countsSpy{&model, &GoalListModel::countsChanged};
  model.setGoals({rowOf(2, 10), rowOf(1, 30)});

  QCOMPARE(changedSpy.count(), 0);
  QCOMPARE(countsSpy.count(), 0);
}

void GoalListModelTest::setGoals_changedRow_emitsOneDataChanged() {
  GoalListModel model;
  watchWithTester(model);
  model.setGoals({rowOf(1, 10), rowOf(2, 20)});

  QSignalSpy resetSpy{&model, &QAbstractItemModel::modelReset};
  QSignalSpy changedSpy{&model, &QAbstractItemModel::dataChanged};
  model.setGoals({rowOf(1, 10), rowOf(2, 20, 4)});

  QCOMPARE(resetSpy.count(), 0);
  QCOMPARE(changedSpy.count(), 1);
  QCOMPARE(changedSpy.constFirst().at(0).value<QModelIndex>().row(), 1);
  QCOMPARE(model.data(model.index(1, 0), GoalListModel::CurrentRole).toInt(), 4);
}

void GoalListModelTest::setGoals_insertsRemovesAndMovesWithoutAReset() {
  GoalListModel model;
  watchWithTester(model);
  model.setGoals({rowOf(1, 10), rowOf(2, 20), rowOf(3, 25), rowOf(4, 30)});

  QSignalSpy resetSpy{&model, &QAbstractItemModel::modelReset};
  QSignalSpy movedSpy{&model, &QAbstractItemModel::rowsMoved};

  // 2 goes, 5 arrives in the middle, 4 overtakes 3.
  model.setGoals({rowOf(1, 10), rowOf(3, 28), rowOf(4, 26), rowOf(5, 15)});

  QCOMPARE(resetSpy.count(), 0);
  QCOMPARE(movedSpy.count(), 1);
  QCOMPARE(idsOf(model), (QList<qint64>{1, 5, 4, 3}));
  QCOMPARE(model.data(model.index(3, 0), GoalListModel::PeriodEndRole).toString(), QStringLiteral("2026-04-28"));

  model.setGoals({});
  QCOMPARE(model.rowCount(), 0);
  QCOMPARE(resetSpy.count(), 0);
}

void GoalListModelTest::setGoals_archivedRows_sinkAndAreCounted() {
  GoalListModel model;
  watchWithTester(model);

  GoalProgressDTO missed = rowOf(1, 5);
  missed.pace = GoalPace::Missed;
  QSignalSpy countsSpy{&model, &GoalListModel::countsChanged};
  model.setGoals({missed, rowOf(2, 30)});

  QCOMPARE(idsOf(model), (QList<qint64>{2, 1}));
  QCOMPARE(model.activeCount(), 1);
  QCOMPARE(model.archivedCount(), 1);
  QCOMPARE(countsSpy.count(), 1);
}

QTEST_GUILESS_MAIN(GoalListModelTest)
#include "GoalListModelTest.moc"
