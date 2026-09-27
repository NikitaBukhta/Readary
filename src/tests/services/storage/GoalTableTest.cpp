#include "services/storage/GoalTable.hpp"

#include "support/TempLibrary.hpp"

#include <QTest>

#include <memory>

using Qt::StringLiterals::operator""_s;

using readary::services::GoalMetric;
using readary::services::GoalPeriod;
using readary::services::GoalTable;
using readary::services::ReadingGoalDTO;
using readary::tests::TempLibrary;

namespace {

ReadingGoalDTO goalOf(GoalMetric metric, GoalPeriod period, int target) {
  ReadingGoalDTO goal;
  goal.metric = metric;
  goal.period = period;
  goal.target = target;
  goal.startsOn = QDate{2026, 4, 1};
  return goal;
}

} // namespace

class GoalTableTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase();
  void init();
  void cleanup();

  void getAllGoals_onAnEmptyLibrary_returnsNothing();
  void addGoal_storesEveryField();
  void addGoal_recurring_keepsItsRepeatAndDates();
  void addGoal_invalid_isRejected();
  void deleteGoal_removesIt();
  void deleteGoal_unknownId_returnsFalse();
  void setProgress_writesTheCount();
  void setProgress_negative_isRejected();
  void initScript_movesTheFirstGoalsTableOver();

private:
  TempLibrary _library;
  std::unique_ptr<GoalTable> _goals;
};

void GoalTableTest::initTestCase() { Q_INIT_RESOURCE(db_scripts); }

void GoalTableTest::init() {
  QVERIFY(_library.open());
  _goals = std::make_unique<GoalTable>(_library.db());
}

void GoalTableTest::cleanup() {
  _goals.reset();
  _library.close();
}

void GoalTableTest::getAllGoals_onAnEmptyLibrary_returnsNothing() { QVERIFY(_goals->getAllGoals().isEmpty()); }

void GoalTableTest::addGoal_storesEveryField() {
  ReadingGoalDTO goal = goalOf(GoalMetric::Custom, GoalPeriod::Custom, 12);
  goal.title = u"  Short stories  "_s;
  goal.startsOn = QDate{2026, 5, 1};
  goal.endsOn = QDate{2026, 5, 31};
  goal.progress = 2;

  const qint64 id = _goals->addGoal(goal);
  QVERIFY(id > 0);

  const auto stored = _goals->getAllGoals();
  QCOMPARE(stored.size(), 1);
  QCOMPARE(stored.constFirst().id, id);
  QCOMPARE(stored.constFirst().metric, GoalMetric::Custom);
  QCOMPARE(stored.constFirst().period, GoalPeriod::Custom);
  QCOMPARE(stored.constFirst().target, 12);
  QCOMPARE(stored.constFirst().title, u"Short stories"_s);
  QCOMPARE(stored.constFirst().startsOn, QDate(2026, 5, 1));
  QCOMPARE(stored.constFirst().endsOn, QDate(2026, 5, 31));
  QCOMPARE(stored.constFirst().progress, 2);
  QVERIFY(stored.constFirst().createdAt.isValid());
}

void GoalTableTest::addGoal_recurring_keepsItsRepeatAndDates() {
  ReadingGoalDTO goal = goalOf(GoalMetric::Pages, GoalPeriod::Day, 30);
  goal.repeatEvery = 3;
  goal.endsOn = QDate{2026, 5, 31};

  QVERIFY(_goals->addGoal(goal) > 0);
  const auto stored = _goals->getAllGoals().constFirst();
  QCOMPARE(stored.period, GoalPeriod::Day);
  QCOMPARE(stored.repeatEvery, 3);
  QCOMPARE(stored.startsOn, QDate(2026, 4, 1));
  QCOMPARE(stored.endsOn, QDate(2026, 5, 31));

  ReadingGoalDTO open = goalOf(GoalMetric::Books, GoalPeriod::Month, 4);
  QVERIFY(_goals->addGoal(open) > 0);
  QVERIFY(!_goals->getAllGoals().constLast().endsOn.isValid());
}

void GoalTableTest::addGoal_invalid_isRejected() {
  QCOMPARE(_goals->addGoal(goalOf(GoalMetric::Books, GoalPeriod::Month, 0)), 0);
  QCOMPARE(_goals->addGoal(goalOf(GoalMetric::Custom, GoalPeriod::Month, 3)), 0);
  QCOMPARE(_goals->addGoal(goalOf(GoalMetric::Books, GoalPeriod::Custom, 3)), 0);
  ReadingGoalDTO noRepeat = goalOf(GoalMetric::Books, GoalPeriod::Week, 3);
  noRepeat.repeatEvery = 0;
  QCOMPARE(_goals->addGoal(noRepeat), 0);
  ReadingGoalDTO endsFirst = goalOf(GoalMetric::Books, GoalPeriod::Week, 3);
  endsFirst.endsOn = QDate{2026, 3, 1};
  QCOMPARE(_goals->addGoal(endsFirst), 0);
  QVERIFY(_goals->getAllGoals().isEmpty());
}

void GoalTableTest::deleteGoal_removesIt() {
  const qint64 id = _goals->addGoal(goalOf(GoalMetric::Books, GoalPeriod::Year, 52));
  QVERIFY(_goals->deleteGoal(id));
  QVERIFY(_goals->getAllGoals().isEmpty());
}

void GoalTableTest::deleteGoal_unknownId_returnsFalse() { QVERIFY(!_goals->deleteGoal(42)); }

void GoalTableTest::setProgress_writesTheCount() {
  ReadingGoalDTO goal = goalOf(GoalMetric::Custom, GoalPeriod::Month, 5);
  goal.title = u"Poems"_s;
  const qint64 id = _goals->addGoal(goal);

  QVERIFY(_goals->setProgress(id, 3));
  QCOMPARE(_goals->getAllGoals().constFirst().progress, 3);
}

void GoalTableTest::setProgress_negative_isRejected() {
  ReadingGoalDTO goal = goalOf(GoalMetric::Custom, GoalPeriod::Month, 5);
  goal.title = u"Poems"_s;
  const qint64 id = _goals->addGoal(goal);

  QVERIFY(!_goals->setProgress(id, -1));
  QCOMPARE(_goals->getAllGoals().constFirst().progress, 0);
}

void GoalTableTest::initScript_movesTheFirstGoalsTableOver() {
  const auto &db = _library.db();
  QString error;
  QVERIFY2(
      db->exec(u"CREATE TABLE reading_goals (id INTEGER PRIMARY KEY AUTOINCREMENT, metric INTEGER, period INTEGER, "
               u"target INTEGER, title TEXT, starts_on TEXT, ends_on TEXT, progress INTEGER, created_at TEXT)"_s,
               &error),
      qPrintable(error));
  QVERIFY2(db->exec(u"INSERT INTO reading_goals VALUES (7, 1, 0, 200, NULL, NULL, NULL, 0, '2026-04-14T09:30:00Z'), "
                    u"(8, 3, 3, 4, 'Poems', '2026-05-01', '2026-05-10', 2, '2026-04-14T09:31:00Z')"_s,
                    &error),
           qPrintable(error));

  QVERIFY(db->runScript(u":/db/init.sql"_s));

  const auto goals = _goals->getAllGoals();
  QCOMPARE(goals.size(), 2);
  QCOMPARE(goals.at(0).id, 7);
  QCOMPARE(goals.at(0).period, GoalPeriod::Week);
  QCOMPARE(goals.at(0).repeatEvery, 1);
  QCOMPARE(goals.at(0).startsOn, QDate(2026, 4, 14));
  QVERIFY(goals.at(0).isValid());
  QCOMPARE(goals.at(1).title, u"Poems"_s);
  QCOMPARE(goals.at(1).endsOn, QDate(2026, 5, 10));
  QCOMPARE(goals.at(1).progress, 2);

  QVERIFY(db->runScript(u":/db/init.sql"_s));
  QCOMPARE(_goals->getAllGoals().size(), 2);
}

QTEST_GUILESS_MAIN(GoalTableTest)
#include "GoalTableTest.moc"
