#include "services/challenges/ChallengeEvaluator.hpp"

#include "services/challenges/ChallengeCatalog.hpp"
#include "services/dto/BookStatus.hpp"
#include "support/TempLibrary.hpp"

#include <QTest>

using Qt::StringLiterals::operator""_s;

using readary::services::BookDTO;
using readary::services::BookStatus;
using readary::services::ChallengeCatalog;
using readary::services::ChallengeCategory;
using readary::services::ChallengeDefinition;
using readary::services::ChallengeEvaluator;
using readary::services::ChallengeMetric;
using readary::services::ChallengeSection;
using readary::services::ChallengeStep;
using readary::services::ChallengeWindow;
using readary::services::CustomChallengeDTO;
using readary::services::ReadingHistory;
using readary::services::ReadingSessionDTO;
using readary::tests::makeBook;

namespace {

constexpr qint64 kIsbn = 9780201616224LL;

QDate today() { return QDate{2026, 4, 16}; }

qint64 isbnAt(int index) { return kIsbn + index; }

BookDTO finishedBook(int index, const QString &author = u"Author"_s, const QStringList &genres = {}) {
  BookDTO book = makeBook(isbnAt(index), u"Book %1"_s.arg(index), BookStatus::Finished);
  book.authorName = author;
  book.genres = genres;
  return book;
}

ReadingSessionDTO session(qint64 isbn, const QString &startedAt, int minutes, int pagesFrom, int pagesTo) {
  static qint64 nextId = 1;
  ReadingSessionDTO dto;
  dto.id = nextId++;
  dto.bookIsbn = isbn;
  dto.startedAt = QDateTime::fromString(startedAt, Qt::ISODate);
  dto.endedAt = dto.startedAt.addSecs(static_cast<qint64>(minutes) * 60);
  dto.pagesFrom = pagesFrom;
  dto.pagesTo = pagesTo;
  return dto;
}

// One short session on each of `days` consecutive days, starting at `first`.
QList<ReadingSessionDTO> dailySessions(qint64 isbn, QDate first, int days, const QString &time = u"12:00:00"_s) {
  QList<ReadingSessionDTO> sessions;
  for (int i = 0; i < days; ++i) {
    sessions.append(session(isbn, first.addDays(i).toString(Qt::ISODate) + u"T"_s + time, 10, i * 10, (i + 1) * 10));
  }
  return sessions;
}

ChallengeDefinition definitionOf(ChallengeMetric metric, QList<int> tiers, int param = 0) {
  return {.key = u"test"_s,
          .category = ChallengeCategory::Feats,
          .metric = metric,
          .param = param,
          .tiers = std::move(tiers),
          .icon = u"⭐"_s,
          .basePoints = 10};
}

int valueOf(ChallengeMetric metric, const ReadingHistory &history, int param = 0, const QString &filter = {},
            const ChallengeWindow &window = {}) {
  const QList<ChallengeStep> steps = ChallengeEvaluator::measure(metric, param, filter, history, window, today());
  return steps.isEmpty() ? 0 : steps.last().value;
}

CustomChallengeDTO customOf(ChallengeMetric metric, int target, QDate startsOn, QDate endsOn = {}) {
  CustomChallengeDTO challenge;
  challenge.id = 7;
  challenge.title = u"Mine"_s;
  challenge.metric = metric;
  challenge.target = target;
  challenge.startsOn = startsOn;
  challenge.endsOn = endsOn;
  return challenge;
}

} // namespace

class ChallengeEvaluatorTest : public QObject {
  Q_OBJECT

private slots:
  void history_datesAFinishedBookByItsLastSession();
  void history_sortsUndatedFinishesFirst();
  void currentStreak_countsBackFromTodayOrYesterday();
  void booksFinished_climbsTheTiersAndDatesEachOne();
  void booksFinished_withoutAnyJournal_countsButHasNoDate();
  void pagesAndMinutes_sumTheJournal();
  void distinctGenres_ignoreCaseAndRepeats();
  void distinctAuthors_andLanguages();
  void sameAuthor_takesTheBestAuthor();
  void booksInWindow_findsTheBusiestStretch();
  void booksInWindow_edgeOfTheWindow();
  void streak_takesTheLongestRun();
  void morningStreak_onlyCountsMorningDays();
  void nightSessions_wrapAroundMidnight();
  void weekendsWeekdaysAndMonths();
  void bookShape_longShortClassicNew();
  void newReleases_areJudgedByTheYearTheyWereFinished();
  void sessionRecords_pagesMinutesAndBestDay();
  void undatedCounts_ratingsLibraryAndWishlist();
  void comeback_needsALongEnoughBreak();
  void oneDayFinish_startedAndFinishedTheSameDay();
  void newYearAndMidnight();
  void evaluate_pointsGrowPerTier();
  void evaluate_secretStaysHiddenUntilItsFirstTier();
  void evaluate_withNothingRead_isAllZeros();
  void custom_onlyCountsInsideItsWindow();
  void custom_genreAndAuthorFilters();
  void custom_manualReadsTheStoredProgress();
  void custom_deadlineCountsDownAndExpires();
  void custom_completedBeforeTheDeadlineIsNotExpired();
};

void ChallengeEvaluatorTest::history_datesAFinishedBookByItsLastSession() {
  const ReadingHistory history{{finishedBook(1)},
                               {session(isbnAt(1), u"2026-03-01T10:00:00"_s, 30, 0, 100),
                                session(isbnAt(1), u"2026-03-09T10:00:00"_s, 30, 100, 300),
                                session(isbnAt(1), u"2026-03-05T10:00:00"_s, 30, 100, 200)}};
  QCOMPARE(history.finished().size(), 1);
  QCOMPARE(history.finished().first().startedOn, QDate(2026, 3, 1));
  QCOMPARE(history.finished().first().finishedOn, QDate(2026, 3, 9));
  QCOMPARE(history.readingDays(), (QList<QDate>{{2026, 3, 1}, {2026, 3, 5}, {2026, 3, 9}}));
}

void ChallengeEvaluatorTest::history_sortsUndatedFinishesFirst() {
  BookDTO unread = makeBook(isbnAt(9), u"Unread"_s, BookStatus::WantToRead);
  const ReadingHistory history{{finishedBook(1), finishedBook(2), unread},
                               {session(isbnAt(1), u"2026-03-01T10:00:00"_s, 30, 0, 100),
                                session(isbnAt(9), u"2026-03-02T10:00:00"_s, 30, 0, 100)}};
  QCOMPARE(history.finished().size(), 2);
  QCOMPARE(history.finished().at(0).book.isbn, isbnAt(2));
  QVERIFY(!history.finished().at(0).finishedOn.isValid());
  QCOMPARE(history.finished().at(1).book.isbn, isbnAt(1));
}

void ChallengeEvaluatorTest::currentStreak_countsBackFromTodayOrYesterday() {
  QCOMPARE(ReadingHistory({}, {}).currentStreak(today()), 0);

  const ReadingHistory endingToday{{}, dailySessions(kIsbn, today().addDays(-4), 5)};
  QCOMPARE(endingToday.currentStreak(today()), 5);

  // Not read yet today: yesterday's run still stands.
  const ReadingHistory endingYesterday{{}, dailySessions(kIsbn, today().addDays(-3), 3)};
  QCOMPARE(endingYesterday.currentStreak(today()), 3);

  const ReadingHistory broken{{}, dailySessions(kIsbn, today().addDays(-6), 3)};
  QCOMPARE(broken.currentStreak(today()), 0);

  QList<ReadingSessionDTO> gap = dailySessions(kIsbn, today().addDays(-10), 4);
  gap.append(dailySessions(kIsbn, today().addDays(-1), 2));
  QCOMPARE(ReadingHistory({}, gap).currentStreak(today()), 2);
}

void ChallengeEvaluatorTest::booksFinished_climbsTheTiersAndDatesEachOne() {
  QList<BookDTO> books;
  QList<ReadingSessionDTO> sessions;
  for (int i = 0; i < 6; ++i) {
    books.append(finishedBook(i));
    sessions.append(session(
        isbnAt(i), QDate{2026, 1, 1}.addDays(static_cast<qint64>(i) * 10).toString(Qt::ISODate) + u"T10:00:00"_s, 30, 0,
        300));
  }
  const ReadingHistory history{books, sessions};

  const auto progress =
      ChallengeEvaluator::evaluate(definitionOf(ChallengeMetric::BooksFinished, {1, 5, 10}), history, today());
  QCOMPARE(progress.current, 6);
  QCOMPARE(progress.tiersAchieved, 2);
  QCOMPARE(progress.target(), 10);
  QCOMPARE(progress.tierDates, (QList<QDate>{{2026, 1, 1}, {2026, 2, 10}}));
  QCOMPARE(progress.achievedOn(), QDate(2026, 2, 10));
  QCOMPARE(progress.ratio(), 0.6);
  QVERIFY(!progress.isCompleted());
  QCOMPARE(progress.section(), ChallengeSection::Active);
}

void ChallengeEvaluatorTest::booksFinished_withoutAnyJournal_countsButHasNoDate() {
  const ReadingHistory history{{finishedBook(1)}, {}};
  const auto progress =
      ChallengeEvaluator::evaluate(definitionOf(ChallengeMetric::BooksFinished, {1}), history, today());
  QVERIFY(progress.isCompleted());
  QCOMPARE(progress.section(), ChallengeSection::Completed);
  QVERIFY(!progress.achievedOn().isValid());
}

void ChallengeEvaluatorTest::pagesAndMinutes_sumTheJournal() {
  const ReadingHistory history{{},
                               {session(kIsbn, u"2026-04-01T10:00:00"_s, 25, 0, 40),
                                session(kIsbn, u"2026-04-02T10:00:00"_s, 50, 40, 100),
                                session(kIsbn, u"2026-04-03T10:00:00"_s, 0, 100, 100)}};
  QCOMPARE(valueOf(ChallengeMetric::PagesRead, history), 100);
  QCOMPARE(valueOf(ChallengeMetric::MinutesRead, history), 75);

  const auto steps = ChallengeEvaluator::measure(ChallengeMetric::PagesRead, 0, {}, history, {}, today());
  QCOMPARE(steps.size(), 2);
  QCOMPARE(steps.last().on, QDate(2026, 4, 2));
}

void ChallengeEvaluatorTest::distinctGenres_ignoreCaseAndRepeats() {
  const ReadingHistory history{{finishedBook(1, u"A"_s, {u"Fantasy"_s, u"Drama"_s}),
                                finishedBook(2, u"A"_s, {u"fantasy "_s}), finishedBook(3, u"A"_s, {u"Poetry"_s})},
                               {}};
  QCOMPARE(valueOf(ChallengeMetric::DistinctGenres, history), 3);
}

void ChallengeEvaluatorTest::distinctAuthors_andLanguages() {
  BookDTO first = finishedBook(1, u"Tolkien"_s);
  BookDTO second = finishedBook(2, u"tolkien"_s);
  BookDTO third = finishedBook(3, u"Pratchett"_s);
  second.language = u"ru"_s;
  third.language = u"uk"_s;
  const ReadingHistory history{{first, second, third}, {}};
  QCOMPARE(valueOf(ChallengeMetric::DistinctAuthors, history), 2);
  QCOMPARE(valueOf(ChallengeMetric::Languages, history), 3);
}

void ChallengeEvaluatorTest::sameAuthor_takesTheBestAuthor() {
  const ReadingHistory history{{finishedBook(1, u"Tolkien"_s), finishedBook(2, u"Pratchett"_s),
                                finishedBook(3, u"Pratchett"_s), finishedBook(4, u" PRATCHETT"_s),
                                finishedBook(5, u"Tolkien"_s)},
                               {}};
  QCOMPARE(valueOf(ChallengeMetric::SameAuthorBooks, history), 3);
}

void ChallengeEvaluatorTest::booksInWindow_findsTheBusiestStretch() {
  QList<BookDTO> books;
  QList<ReadingSessionDTO> sessions;
  const QList<QDate> finishes{{2026, 1, 1}, {2026, 2, 1}, {2026, 2, 3}, {2026, 2, 5}, {2026, 2, 6}, {2026, 3, 30}};
  for (int i = 0; i < finishes.size(); ++i) {
    books.append(finishedBook(i));
    sessions.append(session(isbnAt(i), finishes.at(i).toString(Qt::ISODate) + u"T10:00:00"_s, 30, 0, 300));
  }
  const ReadingHistory history{books, sessions};
  QCOMPARE(valueOf(ChallengeMetric::BooksInWindow, history, 7), 4);
  QCOMPARE(valueOf(ChallengeMetric::BooksInWindow, history, 90), 6);
  QCOMPARE(valueOf(ChallengeMetric::BooksInWindow, history, 1), 1);

  const auto steps = ChallengeEvaluator::measure(ChallengeMetric::BooksInWindow, 7, {}, history, {}, today());
  QCOMPARE(steps.last().on, QDate(2026, 2, 6));
}

void ChallengeEvaluatorTest::booksInWindow_edgeOfTheWindow() {
  // A week is seven calendar days: the 1st and the 7th share one, the 8th does not.
  const ReadingHistory inside{{finishedBook(1), finishedBook(2)},
                              {session(isbnAt(1), u"2026-02-01T10:00:00"_s, 30, 0, 300),
                               session(isbnAt(2), u"2026-02-07T10:00:00"_s, 30, 0, 300)}};
  QCOMPARE(valueOf(ChallengeMetric::BooksInWindow, inside, 7), 2);

  const ReadingHistory outside{{finishedBook(1), finishedBook(2)},
                               {session(isbnAt(1), u"2026-02-01T10:00:00"_s, 30, 0, 300),
                                session(isbnAt(2), u"2026-02-08T10:00:00"_s, 30, 0, 300)}};
  QCOMPARE(valueOf(ChallengeMetric::BooksInWindow, outside, 7), 1);

  // A finish with no journal entry has no date to place in any window.
  const ReadingHistory undated{{finishedBook(1), finishedBook(2)}, {}};
  QCOMPARE(valueOf(ChallengeMetric::BooksInWindow, undated, 7), 0);
}

void ChallengeEvaluatorTest::streak_takesTheLongestRun() {
  QList<ReadingSessionDTO> sessions = dailySessions(kIsbn, QDate{2026, 1, 1}, 5);
  sessions.append(dailySessions(kIsbn, QDate{2026, 2, 1}, 3));
  // Two sessions on one day are still one day.
  sessions.append(session(kIsbn, u"2026-02-02T20:00:00"_s, 10, 0, 5));
  const ReadingHistory history{{}, sessions};
  QCOMPARE(valueOf(ChallengeMetric::ReadingStreak, history), 5);

  const auto progress =
      ChallengeEvaluator::evaluate(definitionOf(ChallengeMetric::ReadingStreak, {3, 7}), history, today());
  QCOMPARE(progress.tiersAchieved, 1);
  QCOMPARE(progress.tierDates.first(), QDate(2026, 1, 3));
}

void ChallengeEvaluatorTest::morningStreak_onlyCountsMorningDays() {
  QList<ReadingSessionDTO> sessions = dailySessions(kIsbn, QDate{2026, 1, 1}, 4, u"07:30:00"_s);
  // Day five is read at noon, which breaks the morning run.
  sessions.append(session(kIsbn, u"2026-01-05T12:00:00"_s, 10, 0, 5));
  sessions.append(dailySessions(kIsbn, QDate{2026, 1, 6}, 2, u"05:00:00"_s));
  // 10:00 is no longer morning; 04:59 is not morning yet.
  sessions.append(session(kIsbn, u"2026-01-08T10:00:00"_s, 10, 0, 5));
  sessions.append(session(kIsbn, u"2026-01-09T04:59:00"_s, 10, 0, 5));
  const ReadingHistory history{{}, sessions};
  QCOMPARE(valueOf(ChallengeMetric::MorningStreak, history), 4);
}

void ChallengeEvaluatorTest::nightSessions_wrapAroundMidnight() {
  const ReadingHistory history{
      {},
      {session(kIsbn, u"2026-01-01T22:00:00"_s, 10, 0, 5), session(kIsbn, u"2026-01-02T03:59:00"_s, 10, 0, 5),
       session(kIsbn, u"2026-01-02T04:00:00"_s, 10, 0, 5), session(kIsbn, u"2026-01-02T21:59:00"_s, 10, 0, 5),
       session(kIsbn, u"2026-01-03T23:30:00"_s, 10, 0, 5)}};
  QCOMPARE(valueOf(ChallengeMetric::NightSessions, history), 3);
}

void ChallengeEvaluatorTest::weekendsWeekdaysAndMonths() {
  // 2026-01-03 is a Saturday.
  const ReadingHistory week{{}, dailySessions(kIsbn, QDate{2026, 1, 3}, 9)};
  QCOMPARE(valueOf(ChallengeMetric::WeekendDays, week), 4);
  QCOMPARE(valueOf(ChallengeMetric::Weekdays, week), 7);
  QCOMPARE(valueOf(ChallengeMetric::CalendarMonths, week), 1);

  QList<ReadingSessionDTO> yearly;
  for (int month = 1; month <= 12; ++month) {
    yearly.append(session(kIsbn, QDate{2025, month, 15}.toString(Qt::ISODate) + u"T10:00:00"_s, 10, 0, 5));
  }
  yearly.append(session(kIsbn, u"2026-03-15T10:00:00"_s, 10, 0, 5));
  const ReadingHistory history{{}, yearly};
  QCOMPARE(valueOf(ChallengeMetric::CalendarMonths, history), 12);
  const auto steps = ChallengeEvaluator::measure(ChallengeMetric::CalendarMonths, 0, {}, history, {}, today());
  QCOMPARE(steps.last().on, QDate(2025, 12, 15));
}

void ChallengeEvaluatorTest::bookShape_longShortClassicNew() {
  BookDTO tome = finishedBook(1);
  tome.totalPages = 500;
  BookDTO almost = finishedBook(2);
  almost.totalPages = 499;
  BookDTO novella = finishedBook(3);
  novella.totalPages = 120;
  BookDTO unknownLength = finishedBook(4);
  unknownLength.totalPages = 0;
  BookDTO classic = finishedBook(5);
  classic.year = 1869;
  BookDTO undatedYear = finishedBook(6);
  undatedYear.year = 0;
  BookDTO fresh = finishedBook(7);
  fresh.year = 2025;
  BookDTO current = finishedBook(8);
  current.year = 2026;
  const ReadingHistory history{{tome, almost, novella, unknownLength, classic, undatedYear, fresh, current}, {}};

  QCOMPARE(valueOf(ChallengeMetric::LongBooks, history, 500), 1);
  QCOMPARE(valueOf(ChallengeMetric::ShortBooks, history, 150), 1);
  QCOMPARE(valueOf(ChallengeMetric::ClassicBooks, history, 1900), 1);
  QCOMPARE(valueOf(ChallengeMetric::NewReleases, history), 2);
}

void ChallengeEvaluatorTest::newReleases_areJudgedByTheYearTheyWereFinished() {
  BookDTO book = finishedBook(1);
  book.year = 2025;
  const ReadingHistory history{{book}, {session(isbnAt(1), u"2026-03-01T10:00:00"_s, 30, 0, 300)}};
  // Still a new release years later: the tier must not fall away with the calendar.
  const QList<ChallengeStep> later =
      ChallengeEvaluator::measure(ChallengeMetric::NewReleases, 0, {}, history, {}, QDate{2029, 6, 1});
  QCOMPARE(later.size(), 1);

  BookDTO old = finishedBook(2);
  old.year = 2020;
  const ReadingHistory oldHistory{{old}, {session(isbnAt(2), u"2026-03-01T10:00:00"_s, 30, 0, 300)}};
  QVERIFY(ChallengeEvaluator::measure(ChallengeMetric::NewReleases, 0, {}, oldHistory, {}, today()).isEmpty());
}

void ChallengeEvaluatorTest::sessionRecords_pagesMinutesAndBestDay() {
  const ReadingHistory history{{},
                               {session(kIsbn, u"2026-01-01T08:00:00"_s, 90, 0, 60),
                                session(kIsbn, u"2026-01-01T20:00:00"_s, 30, 60, 130),
                                session(kIsbn, u"2026-01-02T10:00:00"_s, 150, 130, 230)}};
  QCOMPARE(valueOf(ChallengeMetric::PagesInSession, history), 100);
  QCOMPARE(valueOf(ChallengeMetric::MinutesInSession, history), 150);
  QCOMPARE(valueOf(ChallengeMetric::PagesInDay, history), 130);
}

void ChallengeEvaluatorTest::undatedCounts_ratingsLibraryAndWishlist() {
  BookDTO rated = makeBook(isbnAt(1), u"A"_s);
  rated.userRating = 7;
  BookDTO perfect = makeBook(isbnAt(2), u"B"_s);
  perfect.userRating = 10;
  BookDTO wished = makeBook(isbnAt(3), u"C"_s);
  wished.inWishList = true;
  const ReadingHistory history{{rated, perfect, wished}, {}};

  QCOMPARE(valueOf(ChallengeMetric::RatedBooks, history, 1), 2);
  QCOMPARE(valueOf(ChallengeMetric::RatedBooks, history, 10), 1);
  QCOMPARE(valueOf(ChallengeMetric::LibrarySize, history), 3);
  QCOMPARE(valueOf(ChallengeMetric::WishlistSize, history), 1);

  const auto progress =
      ChallengeEvaluator::evaluate(definitionOf(ChallengeMetric::LibrarySize, {2, 3}), history, today());
  QVERIFY(progress.isCompleted());
  QCOMPARE(progress.tierDates, (QList<QDate>{QDate{}, QDate{}}));
}

void ChallengeEvaluatorTest::comeback_needsALongEnoughBreak() {
  const ReadingHistory tooShort{
      {}, {session(kIsbn, u"2026-01-01T10:00:00"_s, 10, 0, 5), session(kIsbn, u"2026-01-30T10:00:00"_s, 10, 5, 10)}};
  QCOMPARE(valueOf(ChallengeMetric::Comeback, tooShort, 30), 0);

  const ReadingHistory longEnough{
      {}, {session(kIsbn, u"2026-01-01T10:00:00"_s, 10, 0, 5), session(kIsbn, u"2026-02-01T10:00:00"_s, 10, 5, 10)}};
  QCOMPARE(valueOf(ChallengeMetric::Comeback, longEnough, 30), 1);
  const auto steps = ChallengeEvaluator::measure(ChallengeMetric::Comeback, 30, {}, longEnough, {}, today());
  QCOMPARE(steps.first().on, QDate(2026, 2, 1));
}

void ChallengeEvaluatorTest::oneDayFinish_startedAndFinishedTheSameDay() {
  const ReadingHistory history{{finishedBook(1), finishedBook(2), finishedBook(3)},
                               {session(isbnAt(1), u"2026-01-01T09:00:00"_s, 60, 0, 150),
                                session(isbnAt(1), u"2026-01-01T19:00:00"_s, 60, 150, 300),
                                session(isbnAt(2), u"2026-01-01T09:00:00"_s, 60, 0, 150),
                                session(isbnAt(2), u"2026-01-02T09:00:00"_s, 60, 150, 300)}};
  QCOMPARE(valueOf(ChallengeMetric::OneDayFinish, history), 1);
}

void ChallengeEvaluatorTest::newYearAndMidnight() {
  const ReadingHistory history{
      {},
      {session(kIsbn, u"2025-01-01T10:00:00"_s, 10, 0, 5), session(kIsbn, u"2026-01-01T11:00:00"_s, 10, 5, 10),
       session(kIsbn, u"2026-01-02T23:40:00"_s, 40, 10, 20), session(kIsbn, u"2026-01-05T23:00:00"_s, 30, 20, 30)}};
  QCOMPARE(valueOf(ChallengeMetric::NewYearReading, history), 2);
  QCOMPARE(valueOf(ChallengeMetric::MidnightSession, history), 1);
  const auto steps = ChallengeEvaluator::measure(ChallengeMetric::MidnightSession, 0, {}, history, {}, today());
  QCOMPARE(steps.first().on, QDate(2026, 1, 3));
}

void ChallengeEvaluatorTest::evaluate_pointsGrowPerTier() {
  const ReadingHistory history{{finishedBook(1), finishedBook(2), finishedBook(3)}, {}};
  const auto progress =
      ChallengeEvaluator::evaluate(definitionOf(ChallengeMetric::BooksFinished, {1, 2, 5}), history, today());
  QCOMPARE(progress.tiersAchieved, 2);
  QCOMPARE(progress.points, 10 + 20);
  QCOMPARE(progress.nextPoints, 30);

  const auto done =
      ChallengeEvaluator::evaluate(definitionOf(ChallengeMetric::BooksFinished, {1, 3}), history, today());
  QVERIFY(done.isCompleted());
  QCOMPARE(done.points, 30);
  QCOMPARE(done.nextPoints, 0);
  QCOMPARE(done.target(), 3);
  QCOMPARE(done.ratio(), 1.0);
}

void ChallengeEvaluatorTest::evaluate_secretStaysHiddenUntilItsFirstTier() {
  const ChallengeDefinition *midnight = ChallengeCatalog::find(u"midnight"_s);
  QVERIFY(midnight != nullptr);

  const auto locked = ChallengeEvaluator::evaluate(*midnight, ReadingHistory{{}, {}}, today());
  QVERIFY(locked.secret);
  QVERIFY(locked.isHidden());

  const ReadingHistory history{{}, {session(kIsbn, u"2026-01-02T23:40:00"_s, 40, 0, 20)}};
  const auto unlocked = ChallengeEvaluator::evaluate(*midnight, history, today());
  QVERIFY(!unlocked.isHidden());
  QVERIFY(unlocked.isCompleted());
}

void ChallengeEvaluatorTest::evaluate_withNothingRead_isAllZeros() {
  const ReadingHistory history{{}, {}};
  for (const ChallengeDefinition &definition : ChallengeCatalog::builtIn()) {
    const auto progress = ChallengeEvaluator::evaluate(definition, history, today());
    QVERIFY2(progress.current == 0, qPrintable(definition.key));
    QCOMPARE(progress.tiersAchieved, 0);
    QCOMPARE(progress.points, 0);
    QCOMPARE(progress.nextPoints, definition.pointsFor(0));
    QCOMPARE(progress.key, definition.key);
  }
}

void ChallengeEvaluatorTest::custom_onlyCountsInsideItsWindow() {
  const ReadingHistory history{{finishedBook(1), finishedBook(2), finishedBook(3)},
                               {session(isbnAt(1), u"2026-03-31T10:00:00"_s, 30, 0, 100),
                                session(isbnAt(2), u"2026-04-01T10:00:00"_s, 30, 0, 100),
                                session(isbnAt(3), u"2026-04-10T10:00:00"_s, 30, 0, 100)}};

  const auto books = ChallengeEvaluator::evaluate(
      customOf(ChallengeMetric::BooksFinished, 3, QDate{2026, 4, 1}, QDate{2026, 4, 30}), history, today());
  QCOMPARE(books.current, 2);
  QVERIFY(books.isCustom());
  QCOMPARE(books.category, ChallengeCategory::Custom);
  QCOMPARE(books.key, u"custom:7"_s);

  const auto pages =
      ChallengeEvaluator::evaluate(customOf(ChallengeMetric::PagesRead, 1000, QDate{2026, 4, 2}), history, today());
  QCOMPARE(pages.current, 100);

  // Undated finishes never land inside a window.
  const ReadingHistory undated{{finishedBook(1)}, {}};
  QCOMPARE(
      ChallengeEvaluator::evaluate(customOf(ChallengeMetric::BooksFinished, 1, QDate{2026, 4, 1}), undated, today())
          .current,
      0);
}

void ChallengeEvaluatorTest::custom_genreAndAuthorFilters() {
  const ReadingHistory history{{finishedBook(1, u"Tolkien"_s, {u"Fantasy"_s}),
                                finishedBook(2, u"Pratchett"_s, {u"fantasy"_s, u"Humor"_s}),
                                finishedBook(3, u"Austen"_s, {u"Romance"_s})},
                               {session(isbnAt(1), u"2026-04-01T10:00:00"_s, 30, 0, 100),
                                session(isbnAt(2), u"2026-04-02T10:00:00"_s, 30, 0, 100),
                                session(isbnAt(3), u"2026-04-03T10:00:00"_s, 30, 0, 100)}};

  CustomChallengeDTO genre = customOf(ChallengeMetric::GenreBooks, 3, QDate{2026, 4, 1});
  genre.filter = u" FANTASY "_s;
  QCOMPARE(ChallengeEvaluator::evaluate(genre, history, today()).current, 2);

  CustomChallengeDTO author = customOf(ChallengeMetric::AuthorBooks, 1, QDate{2026, 4, 1});
  author.filter = u"austen"_s;
  const auto byAuthor = ChallengeEvaluator::evaluate(author, history, today());
  QVERIFY(byAuthor.isCompleted());
  QCOMPARE(byAuthor.achievedOn(), QDate(2026, 4, 3));
  QCOMPARE(byAuthor.points, ChallengeCatalog::kCustomPoints);
}

void ChallengeEvaluatorTest::custom_manualReadsTheStoredProgress() {
  CustomChallengeDTO manual = customOf(ChallengeMetric::Manual, 3, QDate{2026, 4, 1});
  QCOMPARE(ChallengeEvaluator::evaluate(manual, ReadingHistory{{}, {}}, today()).current, 0);

  manual.progress = 2;
  const auto partway = ChallengeEvaluator::evaluate(manual, ReadingHistory{{}, {}}, today());
  QCOMPARE(partway.current, 2);
  QCOMPARE(partway.nextPoints, ChallengeCatalog::kCustomPoints);

  manual.progress = 5;
  const auto over = ChallengeEvaluator::evaluate(manual, ReadingHistory{{}, {}}, today());
  QVERIFY(over.isCompleted());
  QCOMPARE(over.ratio(), 1.0);
}

void ChallengeEvaluatorTest::custom_deadlineCountsDownAndExpires() {
  const ReadingHistory history{{}, {}};
  const auto open =
      ChallengeEvaluator::evaluate(customOf(ChallengeMetric::PagesRead, 10, QDate{2026, 4, 1}), history, today());
  QCOMPARE(open.daysLeft, -1);
  QVERIFY(!open.expired);

  const auto lastDay = ChallengeEvaluator::evaluate(
      customOf(ChallengeMetric::PagesRead, 10, QDate{2026, 4, 1}, today()), history, today());
  QCOMPARE(lastDay.daysLeft, 1);
  QVERIFY(!lastDay.expired);

  const auto running = ChallengeEvaluator::evaluate(
      customOf(ChallengeMetric::PagesRead, 10, QDate{2026, 4, 1}, QDate{2026, 4, 25}), history, today());
  QCOMPARE(running.daysLeft, 10);

  const auto missed = ChallengeEvaluator::evaluate(
      customOf(ChallengeMetric::PagesRead, 10, QDate{2026, 4, 1}, QDate{2026, 4, 15}), history, today());
  QCOMPARE(missed.daysLeft, 0);
  QVERIFY(missed.expired);
  QCOMPARE(missed.section(), ChallengeSection::Expired);
}

void ChallengeEvaluatorTest::custom_completedBeforeTheDeadlineIsNotExpired() {
  const ReadingHistory history{{}, {session(kIsbn, u"2026-04-05T10:00:00"_s, 30, 0, 50)}};
  const auto done = ChallengeEvaluator::evaluate(
      customOf(ChallengeMetric::PagesRead, 50, QDate{2026, 4, 1}, QDate{2026, 4, 10}), history, today());
  QVERIFY(done.isCompleted());
  QVERIFY(!done.expired);
  QCOMPARE(done.section(), ChallengeSection::Completed);

  // Reading after the deadline does not count towards it.
  const ReadingHistory late{{}, {session(kIsbn, u"2026-04-12T10:00:00"_s, 30, 0, 50)}};
  const auto missed = ChallengeEvaluator::evaluate(
      customOf(ChallengeMetric::PagesRead, 50, QDate{2026, 4, 1}, QDate{2026, 4, 10}), late, today());
  QCOMPARE(missed.current, 0);
  QVERIFY(missed.expired);
}

QTEST_GUILESS_MAIN(ChallengeEvaluatorTest)
#include "ChallengeEvaluatorTest.moc"
