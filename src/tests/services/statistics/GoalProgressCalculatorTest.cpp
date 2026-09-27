#include "services/statistics/GoalProgressCalculator.hpp"

#include "services/dto/BookStatus.hpp"
#include "support/TempLibrary.hpp"

#include <QTest>

using Qt::StringLiterals::operator""_s;

using readary::services::BookDTO;
using readary::services::BookStatus;
using readary::services::GoalMetric;
using readary::services::GoalPace;
using readary::services::GoalPeriod;
using readary::services::GoalProgressCalculator;
using readary::services::ReadingGoalDTO;
using readary::services::ReadingSessionDTO;
using readary::tests::makeBook;

namespace {

constexpr qint64 kIsbn = 9780201616224LL;
constexpr qint64 kOtherIsbn = 9781491903995LL;

QDate today() { return QDate{2026, 4, 16}; }

ReadingGoalDTO goalOf(GoalMetric metric, GoalPeriod period, int target) {
  ReadingGoalDTO goal;
  goal.id = 1;
  goal.metric = metric;
  goal.period = period;
  goal.target = target;
  goal.startsOn = QDate{2026, 1, 1};
  return goal;
}

ReadingSessionDTO session(qint64 isbn, const QString &startedAt, int minutes, int pagesFrom, int pagesTo) {
  ReadingSessionDTO dto;
  dto.bookIsbn = isbn;
  dto.startedAt = QDateTime::fromString(startedAt, Qt::ISODate);
  dto.endedAt = dto.startedAt.addSecs(static_cast<qint64>(minutes) * 60);
  dto.pagesFrom = pagesFrom;
  dto.pagesTo = pagesTo;
  return dto;
}

} // namespace

class GoalProgressCalculatorTest : public QObject {
  Q_OBJECT

private slots:
  void rangeOf_recurringPeriods_followToday();
  void rangeOf_customPeriod_isTheStoredSpan();
  void books_countTheFinishesInsideThePeriod();
  void pages_sumTheJournalInsideThePeriod();
  void minutes_sumTheTimedReading();
  void custom_readsTheHandCountedProgress();
  void pace_comparesAgainstTheDaysAlreadyGone();
  void pace_isDoneOnceTheTargetIsReached();
  void pace_ofACustomSpan_beforeAndAfterIt();
  void perDayNeeded_spreadsTheRemainderOverTheDaysLeft();
  void archived_onlyOnceACustomSpanHasPassed();
  void daily_coversJustToday();
  void everyTwoWeeks_countsFromTheWeekItStarted();
  void everyThreeMonths_runsInQuarters();
  void startingLater_isUpcomingUntilItsFirstOccurrence();
  void endsOn_clipsTheLastOccurrenceAndThenArchives();
  void occurrence_walksForwardFromTheFirst();
};

void GoalProgressCalculatorTest::rangeOf_recurringPeriods_followToday() {
  const auto week = GoalProgressCalculator::rangeOf(goalOf(GoalMetric::Books, GoalPeriod::Week, 1), today());
  QCOMPARE(week.from, QDate(2026, 4, 13));
  QCOMPARE(week.to, QDate(2026, 4, 19));

  const auto month = GoalProgressCalculator::rangeOf(goalOf(GoalMetric::Books, GoalPeriod::Month, 1), today());
  QCOMPARE(month.from, QDate(2026, 4, 1));
  QCOMPARE(month.to, QDate(2026, 4, 30));

  const auto year = GoalProgressCalculator::rangeOf(goalOf(GoalMetric::Books, GoalPeriod::Year, 1), today());
  QCOMPARE(year.from, QDate(2026, 1, 1));
  QCOMPARE(year.to, QDate(2026, 12, 31));
}

void GoalProgressCalculatorTest::rangeOf_customPeriod_isTheStoredSpan() {
  ReadingGoalDTO goal = goalOf(GoalMetric::Pages, GoalPeriod::Custom, 100);
  goal.startsOn = QDate{2026, 5, 1};
  goal.endsOn = QDate{2026, 5, 10};

  const auto range = GoalProgressCalculator::rangeOf(goal, today());
  QCOMPARE(range.from, goal.startsOn);
  QCOMPARE(range.to, goal.endsOn);
}

void GoalProgressCalculatorTest::books_countTheFinishesInsideThePeriod() {
  const QList<BookDTO> books{makeBook(kIsbn, u"Refactoring"_s, BookStatus::Finished),
                             makeBook(kOtherIsbn, u"Effective C++"_s, BookStatus::Finished)};
  const QList<ReadingSessionDTO> sessions{session(kIsbn, u"2026-04-03T10:00:00"_s, 30, 0, 300),
                                          session(kOtherIsbn, u"2026-03-28T10:00:00"_s, 30, 0, 300)};

  const auto progress =
      GoalProgressCalculator::compute(goalOf(GoalMetric::Books, GoalPeriod::Month, 5), books, sessions, today());
  QCOMPARE(progress.current, 1);
}

void GoalProgressCalculatorTest::pages_sumTheJournalInsideThePeriod() {
  const QList<BookDTO> books{makeBook(kIsbn, u"Refactoring"_s, BookStatus::InProgress)};
  const QList<ReadingSessionDTO> sessions{session(kIsbn, u"2026-04-12T10:00:00"_s, 30, 0, 40),
                                          session(kIsbn, u"2026-04-13T10:00:00"_s, 30, 40, 100),
                                          session(kIsbn, u"2026-04-15T10:00:00"_s, 30, 100, 156)};

  const auto progress =
      GoalProgressCalculator::compute(goalOf(GoalMetric::Pages, GoalPeriod::Week, 200), books, sessions, today());
  QCOMPARE(progress.current, 116);
}

void GoalProgressCalculatorTest::minutes_sumTheTimedReading() {
  const QList<BookDTO> books{makeBook(kIsbn, u"Refactoring"_s, BookStatus::InProgress)};
  const QList<ReadingSessionDTO> sessions{session(kIsbn, u"2026-04-14T10:00:00"_s, 25, 0, 10),
                                          session(kIsbn, u"2026-04-15T10:00:00"_s, 35, 10, 20)};

  const auto progress =
      GoalProgressCalculator::compute(goalOf(GoalMetric::Minutes, GoalPeriod::Week, 120), books, sessions, today());
  QCOMPARE(progress.current, 60);
}

void GoalProgressCalculatorTest::custom_readsTheHandCountedProgress() {
  ReadingGoalDTO goal = goalOf(GoalMetric::Custom, GoalPeriod::Month, 10);
  goal.title = u"Poems"_s;
  goal.progress = 4;

  const auto progress = GoalProgressCalculator::compute(goal, {}, {}, today());
  QCOMPARE(progress.current, 4);
}

void GoalProgressCalculatorTest::pace_comparesAgainstTheDaysAlreadyGone() {
  // 15 of April's 30 days are behind on the 16th, so 5 books ⇒ 2 expected.
  ReadingGoalDTO goal = goalOf(GoalMetric::Custom, GoalPeriod::Month, 5);
  goal.title = u"Books"_s;

  goal.progress = 1;
  auto progress = GoalProgressCalculator::compute(goal, {}, {}, today());
  QCOMPARE(progress.expected, 2);
  QCOMPARE(progress.pace, GoalPace::Behind);

  goal.progress = 2;
  QCOMPARE(GoalProgressCalculator::compute(goal, {}, {}, today()).pace, GoalPace::OnTrack);

  goal.progress = 3;
  QCOMPARE(GoalProgressCalculator::compute(goal, {}, {}, today()).pace, GoalPace::Ahead);

  goal.progress = 0;
  QCOMPARE(GoalProgressCalculator::compute(goal, {}, {}, QDate{2026, 4, 1}).pace, GoalPace::OnTrack);
}

void GoalProgressCalculatorTest::pace_isDoneOnceTheTargetIsReached() {
  ReadingGoalDTO goal = goalOf(GoalMetric::Custom, GoalPeriod::Week, 3);
  goal.title = u"Essays"_s;
  goal.progress = 5;

  const auto progress = GoalProgressCalculator::compute(goal, {}, {}, today());
  QCOMPARE(progress.pace, GoalPace::Done);
  QCOMPARE(progress.perDayNeeded, 0);
}

void GoalProgressCalculatorTest::pace_ofACustomSpan_beforeAndAfterIt() {
  ReadingGoalDTO goal = goalOf(GoalMetric::Custom, GoalPeriod::Custom, 3);
  goal.title = u"Essays"_s;
  goal.startsOn = QDate{2026, 5, 1};
  goal.endsOn = QDate{2026, 5, 10};

  auto progress = GoalProgressCalculator::compute(goal, {}, {}, today());
  QCOMPARE(progress.pace, GoalPace::Upcoming);
  QCOMPARE(progress.daysLeft, 10);

  progress = GoalProgressCalculator::compute(goal, {}, {}, QDate{2026, 5, 11});
  QCOMPARE(progress.pace, GoalPace::Missed);
  QCOMPARE(progress.daysLeft, 0);
}

void GoalProgressCalculatorTest::perDayNeeded_spreadsTheRemainderOverTheDaysLeft() {
  // Thursday: Thu–Sun leaves 4 days for the remaining 84 pages.
  ReadingGoalDTO goal = goalOf(GoalMetric::Custom, GoalPeriod::Week, 200);
  goal.title = u"Pages"_s;
  goal.progress = 116;

  const auto progress = GoalProgressCalculator::compute(goal, {}, {}, today());
  QCOMPARE(progress.daysLeft, 4);
  QCOMPARE(progress.perDayNeeded, 21);
}

void GoalProgressCalculatorTest::archived_onlyOnceACustomSpanHasPassed() {
  ReadingGoalDTO goal = goalOf(GoalMetric::Custom, GoalPeriod::Custom, 3);
  goal.title = u"Essays"_s;
  goal.startsOn = QDate{2026, 4, 1};
  goal.endsOn = QDate{2026, 4, 10};
  goal.progress = 3;

  QVERIFY(GoalProgressCalculator::compute(goal, {}, {}, QDate{2026, 4, 10}).isArchived() == false);
  QVERIFY(GoalProgressCalculator::compute(goal, {}, {}, today()).isArchived());

  goal.period = GoalPeriod::Year;
  goal.endsOn = {};
  QVERIFY(!GoalProgressCalculator::compute(goal, {}, {}, today()).isArchived());
}

void GoalProgressCalculatorTest::daily_coversJustToday() {
  const auto range = GoalProgressCalculator::rangeOf(goalOf(GoalMetric::Pages, GoalPeriod::Day, 30), today());
  QCOMPARE(range.from, today());
  QCOMPARE(range.to, today());

  const QList<BookDTO> books{makeBook(kIsbn, u"Refactoring"_s, BookStatus::InProgress)};
  const QList<ReadingSessionDTO> sessions{session(kIsbn, u"2026-04-15T10:00:00"_s, 30, 0, 40),
                                          session(kIsbn, u"2026-04-16T08:00:00"_s, 30, 40, 52)};
  const auto progress =
      GoalProgressCalculator::compute(goalOf(GoalMetric::Pages, GoalPeriod::Day, 30), books, sessions, today());
  QCOMPARE(progress.current, 12);
  QCOMPARE(progress.daysLeft, 1);
  QCOMPARE(progress.perDayNeeded, 18);
}

void GoalProgressCalculatorTest::everyTwoWeeks_countsFromTheWeekItStarted() {
  // Anchored on Wednesday 1 April: the fortnights run Mon 30 Mar – Sun 12 Apr,
  // then Mon 13 – Sun 26 Apr.
  ReadingGoalDTO goal = goalOf(GoalMetric::Books, GoalPeriod::Week, 2);
  goal.repeatEvery = 2;
  goal.startsOn = QDate{2026, 4, 1};

  const auto range = GoalProgressCalculator::rangeOf(goal, today());
  QCOMPARE(range.from, QDate(2026, 4, 13));
  QCOMPARE(range.to, QDate(2026, 4, 26));

  QCOMPARE(GoalProgressCalculator::rangeOf(goal, QDate{2026, 4, 12}).from, QDate(2026, 3, 30));
}

void GoalProgressCalculatorTest::everyThreeMonths_runsInQuarters() {
  ReadingGoalDTO goal = goalOf(GoalMetric::Books, GoalPeriod::Month, 6);
  goal.repeatEvery = 3;
  goal.startsOn = QDate{2026, 2, 20};

  const auto range = GoalProgressCalculator::rangeOf(goal, today());
  QCOMPARE(range.from, QDate(2026, 2, 1));
  QCOMPARE(range.to, QDate(2026, 4, 30));
  QCOMPARE(GoalProgressCalculator::rangeOf(goal, QDate{2026, 5, 1}).to, QDate(2026, 7, 31));
}

void GoalProgressCalculatorTest::startingLater_isUpcomingUntilItsFirstOccurrence() {
  ReadingGoalDTO goal = goalOf(GoalMetric::Pages, GoalPeriod::Day, 20);
  goal.startsOn = QDate{2026, 4, 20};

  const auto progress = GoalProgressCalculator::compute(goal, {}, {}, today());
  QCOMPARE(progress.from, QDate(2026, 4, 20));
  QCOMPARE(progress.pace, GoalPace::Upcoming);
}

void GoalProgressCalculatorTest::endsOn_clipsTheLastOccurrenceAndThenArchives() {
  ReadingGoalDTO goal = goalOf(GoalMetric::Custom, GoalPeriod::Month, 5);
  goal.title = u"Poems"_s;
  goal.endsOn = QDate{2026, 4, 20};

  const auto inside = GoalProgressCalculator::compute(goal, {}, {}, today());
  QCOMPARE(inside.from, QDate(2026, 4, 1));
  QCOMPARE(inside.to, QDate(2026, 4, 20));
  QVERIFY(!inside.isArchived());

  const auto after = GoalProgressCalculator::compute(goal, {}, {}, QDate{2026, 6, 1});
  QCOMPARE(after.from, QDate(2026, 4, 1));
  QCOMPARE(after.pace, GoalPace::Missed);
  QVERIFY(after.isArchived());
}

void GoalProgressCalculatorTest::occurrence_walksForwardFromTheFirst() {
  ReadingGoalDTO goal = goalOf(GoalMetric::Books, GoalPeriod::Year, 12);
  QCOMPARE(GoalProgressCalculator::occurrence(goal, 0).to, QDate(2026, 12, 31));
  QCOMPARE(GoalProgressCalculator::occurrence(goal, 2).from, QDate(2028, 1, 1));

  goal.period = GoalPeriod::Day;
  goal.repeatEvery = 3;
  QCOMPARE(GoalProgressCalculator::occurrence(goal, 1).from, QDate(2026, 1, 4));
  QCOMPARE(GoalProgressCalculator::occurrence(goal, 1).to, QDate(2026, 1, 6));
}

QTEST_GUILESS_MAIN(GoalProgressCalculatorTest)
#include "GoalProgressCalculatorTest.moc"
