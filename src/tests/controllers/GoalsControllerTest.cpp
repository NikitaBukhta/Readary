#include "controllers/GoalsController.hpp"

#include "core/db/SqlQueryBuilder.hpp"
#include "models/goals/GoalListModel.hpp"
#include "services/dto/BookStatus.hpp"
#include "services/storage/GoalTable.hpp"
#include "support/TempLibrary.hpp"

#include <QSignalSpy>
#include <QTest>

#include <algorithm>
#include <memory>

using Qt::StringLiterals::operator""_s;

using readary::controllers::GoalsController;
using readary::core::SqlQueryBuilder;
using readary::models::GoalListModel;
using readary::services::BookStatus;
using readary::services::GoalTable;
using readary::tests::makeBook;
using readary::tests::TempLibrary;

namespace {

constexpr qint64 kIsbn = 9780201616224LL;

using Metric = GoalsController::Metric;
using Period = GoalsController::Period;
using Pace = GoalsController::Pace;

QDate today() { return QDate{2026, 4, 16}; }

int asInt(Metric metric) { return static_cast<int>(metric); }
int asInt(Period period) { return static_cast<int>(period); }

} // namespace

class GoalsControllerTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase();
  void init();
  void cleanup();

  void newController_hasNoGoals();
  void createGoal_addsARowWithItsProgress();
  void createGoal_invalidInput_isRejected();
  void createGoal_customRange_isOrderedAndStored();
  void deleteGoal_removesTheRow();
  void adjustProgress_countsACustomGoalByHand();
  void adjustProgress_onAMeasuredGoal_isRejected();
  void refresh_picksUpNewReading();
  void goals_areOrderedByTheNearestDeadline();
  void archivedGoals_sinkBelowTheActiveOnes();
  void featuredGoal_isPickedAmongTheRunningOnes();
  void featuredGoal_skipsAReachedGoal();
  void featuredGoal_staysPutAcrossRefreshes();
  void featuredGoal_dropsOutOnceReached();
  void shuffleFeaturedGoal_drawsAgain();
  void createGoal_daily_everyThreeDays();
  void createGoal_afterOccurrences_setsTheEnd();
  void createGoal_recurringWithoutAStart_startsToday();
  void adjustProgress_updatesOneRowInPlace();

private:
  void addSession(const QString &startedAt, int pagesFrom, int pagesTo);
  QVariant roleOf(int row, int role) const;

  qint64 lastGoalId() const;

  TempLibrary _library;
  std::unique_ptr<GoalsController> _controller;
  qsizetype _pickIndex = 0;
};

void GoalsControllerTest::initTestCase() { Q_INIT_RESOURCE(db_scripts); }

void GoalsControllerTest::init() {
  QVERIFY(_library.open());
  _pickIndex = 0;
  _controller = std::make_unique<GoalsController>(
      std::make_shared<GoalTable>(_library.db()), _library.books(), &today,
      [this](qsizetype count) { return std::min(_pickIndex, count - 1); }, nullptr);
}

void GoalsControllerTest::cleanup() {
  _controller.reset();
  _library.close();
}

void GoalsControllerTest::addSession(const QString &startedAt, int pagesFrom, int pagesTo) {
  const QDateTime started = QDateTime::fromString(startedAt, Qt::ISODate);
  SqlQueryBuilder query;
  query
      .insertInto(u"reading_sessions"_s,
                  {u"book_isbn"_s, u"started_at"_s, u"ended_at"_s, u"pages_from"_s, u"pages_to"_s})
      .values({kIsbn, started.toString(Qt::ISODate), started.addSecs(1800).toString(Qt::ISODate), pagesFrom, pagesTo});
  QString error;
  QVERIFY2(_library.db()->insert(query, &error) > 0, qPrintable(error));
}

qint64 GoalsControllerTest::lastGoalId() const {
  qint64 id = 0;
  for (int row = 0; row < _controller->goals()->rowCount(); ++row) {
    id = std::max(id, roleOf(row, GoalListModel::GoalIdRole).toLongLong());
  }
  return id;
}

QVariant GoalsControllerTest::roleOf(int row, int role) const {
  GoalListModel *model = _controller->goals();
  return model->data(model->index(row, 0), role);
}

void GoalsControllerTest::newController_hasNoGoals() {
  _controller->refresh();
  QCOMPARE(_controller->goals()->rowCount(), 0);
  QVERIFY(!_controller->hasFeaturedGoal());
}

void GoalsControllerTest::createGoal_addsARowWithItsProgress() {
  QCOMPARE(_library.books()->addBook(makeBook(kIsbn, u"Refactoring"_s, BookStatus::InProgress)), kIsbn);
  addSession(u"2026-04-14T10:00:00"_s, 0, 156);

  QSignalSpy countsSpy{_controller->goals(), &GoalListModel::countsChanged};
  QVERIFY(_controller->createGoal(asInt(Metric::Pages), asInt(Period::Week), 1, 200, {}, {}, {}, 0));

  QCOMPARE(countsSpy.count(), 1);
  QCOMPARE(_controller->goals()->rowCount(), 1);
  QCOMPARE(roleOf(0, GoalListModel::CurrentRole).toInt(), 156);
  QCOMPARE(roleOf(0, GoalListModel::TargetRole).toInt(), 200);
  QCOMPARE(roleOf(0, GoalListModel::PeriodStartRole).toString(), u"2026-04-13"_s);
  QCOMPARE(roleOf(0, GoalListModel::PeriodEndRole).toString(), u"2026-04-19"_s);
  QCOMPARE(roleOf(0, GoalListModel::RatioRole).toDouble(), 0.78);
}

void GoalsControllerTest::createGoal_invalidInput_isRejected() {
  QVERIFY(!_controller->createGoal(asInt(Metric::Books), asInt(Period::Month), 1, 0, {}, {}, {}, 0));
  QVERIFY(!_controller->createGoal(asInt(Metric::Custom), asInt(Period::Month), 1, 5, u"   "_s, {}, {}, 0));
  QVERIFY(!_controller->createGoal(asInt(Metric::Books), asInt(Period::Custom), 1, 5, {}, u"nope"_s, {}, 0));
  QVERIFY(!_controller->createGoal(42, asInt(Period::Month), 1, 5, {}, {}, {}, 0));
  QVERIFY(!_controller->createGoal(asInt(Metric::Books), -1, 1, 5, {}, {}, {}, 0));
  QCOMPARE(_controller->goals()->rowCount(), 0);
}

void GoalsControllerTest::createGoal_customRange_isOrderedAndStored() {
  QVERIFY(_controller->createGoal(asInt(Metric::Books), asInt(Period::Custom), 1, 3, {}, u"2026-05-10"_s,
                                  u"2026-05-01"_s, 0));
  QCOMPARE(roleOf(0, GoalListModel::PeriodStartRole).toString(), u"2026-05-01"_s);
  QCOMPARE(roleOf(0, GoalListModel::PeriodEndRole).toString(), u"2026-05-10"_s);
  QCOMPARE(roleOf(0, GoalListModel::PaceRole).toInt(), static_cast<int>(Pace::Upcoming));
}

void GoalsControllerTest::deleteGoal_removesTheRow() {
  QVERIFY(_controller->createGoal(asInt(Metric::Books), asInt(Period::Year), 1, 52, {}, {}, {}, 0));
  const qint64 id = roleOf(0, GoalListModel::GoalIdRole).toLongLong();

  QVERIFY(_controller->deleteGoal(id));
  QCOMPARE(_controller->goals()->rowCount(), 0);
  QVERIFY(!_controller->hasFeaturedGoal());
}

void GoalsControllerTest::adjustProgress_countsACustomGoalByHand() {
  QVERIFY(_controller->createGoal(asInt(Metric::Custom), asInt(Period::Month), 1, 3, u"Poems"_s, {}, {}, 0));
  const qint64 id = roleOf(0, GoalListModel::GoalIdRole).toLongLong();

  QVERIFY(_controller->adjustProgress(id, 1));
  QVERIFY(_controller->adjustProgress(id, 1));
  QCOMPARE(roleOf(0, GoalListModel::CurrentRole).toInt(), 2);

  QVERIFY(_controller->adjustProgress(id, -5));
  QCOMPARE(roleOf(0, GoalListModel::CurrentRole).toInt(), 0);
  QVERIFY(!_controller->adjustProgress(id, -1));
}

void GoalsControllerTest::adjustProgress_onAMeasuredGoal_isRejected() {
  QVERIFY(_controller->createGoal(asInt(Metric::Books), asInt(Period::Month), 1, 3, {}, {}, {}, 0));
  const qint64 id = roleOf(0, GoalListModel::GoalIdRole).toLongLong();

  QVERIFY(!_controller->adjustProgress(id, 1));
  QCOMPARE(roleOf(0, GoalListModel::CurrentRole).toInt(), 0);
}

void GoalsControllerTest::refresh_picksUpNewReading() {
  QCOMPARE(_library.books()->addBook(makeBook(kIsbn, u"Refactoring"_s, BookStatus::InProgress)), kIsbn);
  QVERIFY(_controller->createGoal(asInt(Metric::Pages), asInt(Period::Month), 1, 500, {}, {}, {}, 0));
  QCOMPARE(roleOf(0, GoalListModel::CurrentRole).toInt(), 0);

  addSession(u"2026-04-15T10:00:00"_s, 0, 80);
  QSignalSpy featuredSpy{_controller.get(), &GoalsController::featuredGoalChanged};
  _controller->refresh();

  QCOMPARE(roleOf(0, GoalListModel::CurrentRole).toInt(), 80);
  QCOMPARE(featuredSpy.count(), 1);
  QCOMPARE(_controller->featuredGoal().current, 80);

  _controller->refresh();
  QCOMPARE(featuredSpy.count(), 1);
}

void GoalsControllerTest::goals_areOrderedByTheNearestDeadline() {
  QVERIFY(_controller->createGoal(asInt(Metric::Books), asInt(Period::Year), 1, 52, {}, {}, {}, 0));
  QVERIFY(_controller->createGoal(asInt(Metric::Pages), asInt(Period::Week), 1, 200, {}, {}, {}, 0));
  QVERIFY(_controller->createGoal(asInt(Metric::Books), asInt(Period::Month), 1, 5, {}, {}, {}, 0));

  QCOMPARE(roleOf(0, GoalListModel::PeriodRole).toInt(), asInt(Period::Week));
  QCOMPARE(roleOf(1, GoalListModel::PeriodRole).toInt(), asInt(Period::Month));
  QCOMPARE(roleOf(2, GoalListModel::PeriodRole).toInt(), asInt(Period::Year));
}

void GoalsControllerTest::archivedGoals_sinkBelowTheActiveOnes() {
  QVERIFY(_controller->createGoal(asInt(Metric::Books), asInt(Period::Custom), 1, 3, {}, u"2026-03-01"_s,
                                  u"2026-03-31"_s, 0));
  QVERIFY(_controller->createGoal(asInt(Metric::Books), asInt(Period::Year), 1, 12, {}, {}, {}, 0));

  QCOMPARE(_controller->goals()->activeCount(), 1);
  QCOMPARE(_controller->goals()->archivedCount(), 1);
  QCOMPARE(roleOf(0, GoalListModel::ArchivedRole).toBool(), false);
  QCOMPARE(roleOf(1, GoalListModel::ArchivedRole).toBool(), true);
  QCOMPARE(roleOf(1, GoalListModel::PaceRole).toInt(), static_cast<int>(Pace::Missed));
  QCOMPARE(_controller->featuredGoal().period(), asInt(Period::Year));
}

void GoalsControllerTest::featuredGoal_isPickedAmongTheRunningOnes() {
  _pickIndex = 1;
  QVERIFY(_controller->createGoal(asInt(Metric::Books), asInt(Period::Year), 1, 52, {}, {}, {}, 0));
  QVERIFY(_controller->createGoal(asInt(Metric::Pages), asInt(Period::Week), 1, 200, {}, {}, {}, 0));

  QVERIFY(_controller->hasFeaturedGoal());
  QCOMPARE(_controller->featuredGoal().period(), asInt(Period::Year));
}

void GoalsControllerTest::featuredGoal_skipsAReachedGoal() {
  QVERIFY(_controller->createGoal(asInt(Metric::Custom), asInt(Period::Week), 1, 1, u"Poems"_s, {}, {}, 0));
  QVERIFY(_controller->adjustProgress(lastGoalId(), 1));
  QVERIFY(!_controller->hasFeaturedGoal());

  QVERIFY(_controller->createGoal(asInt(Metric::Books), asInt(Period::Year), 1, 52, {}, {}, {}, 0));
  _controller->shuffleFeaturedGoal();
  QVERIFY(_controller->hasFeaturedGoal());
  QCOMPARE(_controller->featuredGoal().period(), asInt(Period::Year));
}

void GoalsControllerTest::featuredGoal_staysPutAcrossRefreshes() {
  QVERIFY(_controller->createGoal(asInt(Metric::Books), asInt(Period::Year), 1, 52, {}, {}, {}, 0));
  QVERIFY(_controller->createGoal(asInt(Metric::Pages), asInt(Period::Week), 1, 200, {}, {}, {}, 0));
  const qint64 featured = _controller->featuredGoal().goalId();

  _pickIndex = 1;
  _controller->refresh();
  QCOMPARE(_controller->featuredGoal().goalId(), featured);
}

void GoalsControllerTest::featuredGoal_dropsOutOnceReached() {
  QVERIFY(_controller->createGoal(asInt(Metric::Custom), asInt(Period::Month), 1, 2, u"Poems"_s, {}, {}, 0));
  const qint64 id = lastGoalId();
  QVERIFY(_controller->hasFeaturedGoal());

  QSignalSpy featuredSpy{_controller.get(), &GoalsController::featuredGoalChanged};
  QVERIFY(_controller->adjustProgress(id, 2));
  QVERIFY(!_controller->hasFeaturedGoal());
  QCOMPARE(featuredSpy.count(), 1);
}

void GoalsControllerTest::shuffleFeaturedGoal_drawsAgain() {
  QVERIFY(_controller->createGoal(asInt(Metric::Books), asInt(Period::Year), 1, 52, {}, {}, {}, 0));
  QVERIFY(_controller->createGoal(asInt(Metric::Pages), asInt(Period::Week), 1, 200, {}, {}, {}, 0));
  _controller->shuffleFeaturedGoal();
  QCOMPARE(_controller->featuredGoal().period(), asInt(Period::Week));

  _pickIndex = 1;
  _controller->shuffleFeaturedGoal();
  QCOMPARE(_controller->featuredGoal().period(), asInt(Period::Year));
}

void GoalsControllerTest::createGoal_daily_everyThreeDays() {
  QVERIFY(_controller->createGoal(asInt(Metric::Pages), asInt(Period::Day), 3, 60, {}, u"2026-04-15"_s, {}, 0));

  QCOMPARE(roleOf(0, GoalListModel::RepeatEveryRole).toInt(), 3);
  QCOMPARE(roleOf(0, GoalListModel::PeriodStartRole).toString(), u"2026-04-15"_s);
  QCOMPARE(roleOf(0, GoalListModel::PeriodEndRole).toString(), u"2026-04-17"_s);
}

void GoalsControllerTest::createGoal_afterOccurrences_setsTheEnd() {
  // Three months from April: the goal runs April to June, then archives.
  QVERIFY(_controller->createGoal(asInt(Metric::Books), asInt(Period::Month), 1, 2, {}, u"2026-04-10"_s, {}, 3));
  QVERIFY(!roleOf(0, GoalListModel::ArchivedRole).toBool());

  GoalsController later{std::make_shared<GoalTable>(_library.db()), _library.books(), [] { return QDate{2026, 7, 1}; },
                        [](qsizetype) { return qsizetype{0}; }, nullptr};
  later.refresh();
  GoalListModel *model = later.goals();
  QCOMPARE(model->data(model->index(0, 0), GoalListModel::PeriodStartRole).toString(), u"2026-06-01"_s);
  QVERIFY(model->data(model->index(0, 0), GoalListModel::ArchivedRole).toBool());
}

void GoalsControllerTest::createGoal_recurringWithoutAStart_startsToday() {
  QVERIFY(_controller->createGoal(asInt(Metric::Pages), asInt(Period::Day), 1, 20, {}, {}, {}, 0));
  QCOMPARE(roleOf(0, GoalListModel::PeriodStartRole).toString(), u"2026-04-16"_s);
  QCOMPARE(roleOf(0, GoalListModel::PeriodEndRole).toString(), u"2026-04-16"_s);
}

void GoalsControllerTest::adjustProgress_updatesOneRowInPlace() {
  QVERIFY(_controller->createGoal(asInt(Metric::Books), asInt(Period::Year), 1, 52, {}, {}, {}, 0));
  QVERIFY(_controller->createGoal(asInt(Metric::Custom), asInt(Period::Month), 1, 5, u"Poems"_s, {}, {}, 0));
  const qint64 id = lastGoalId();

  GoalListModel *model = _controller->goals();
  QSignalSpy resetSpy{model, &QAbstractItemModel::modelReset};
  QSignalSpy insertSpy{model, &QAbstractItemModel::rowsInserted};
  QSignalSpy removeSpy{model, &QAbstractItemModel::rowsRemoved};
  QSignalSpy changedSpy{model, &QAbstractItemModel::dataChanged};

  QVERIFY(_controller->adjustProgress(id, 1));

  QCOMPARE(resetSpy.count(), 0);
  QCOMPARE(insertSpy.count(), 0);
  QCOMPARE(removeSpy.count(), 0);
  QCOMPARE(changedSpy.count(), 1);
  QCOMPARE(changedSpy.constFirst().at(0).value<QModelIndex>().row(), 0);
  QCOMPARE(roleOf(0, GoalListModel::CurrentRole).toInt(), 1);
}

QTEST_GUILESS_MAIN(GoalsControllerTest)
#include "GoalsControllerTest.moc"
