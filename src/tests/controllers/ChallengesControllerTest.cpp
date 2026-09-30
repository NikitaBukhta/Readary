#include "controllers/ChallengesController.hpp"

#include "core/db/SqlQueryBuilder.hpp"
#include "models/challenges/ChallengeListModel.hpp"
#include "services/challenges/ChallengeCatalog.hpp"
#include "services/dto/BookStatus.hpp"
#include "services/storage/ChallengeTable.hpp"
#include "support/TempLibrary.hpp"

#include <QSignalSpy>
#include <QTest>

#include <algorithm>
#include <memory>

using Qt::StringLiterals::operator""_s;

using readary::controllers::ChallengesController;
using readary::core::SqlQueryBuilder;
using readary::models::ChallengeListModel;
using readary::services::BookStatus;
using readary::services::ChallengeCatalog;
using readary::services::ChallengeTable;
using readary::tests::makeBook;
using readary::tests::TempLibrary;

namespace {

constexpr qint64 kIsbn = 9780201616224LL;

using Metric = ChallengesController::Metric;
using Source = ChallengesController::Source;
using Category = ChallengesController::Category;

QDate g_now{2026, 4, 16};

QDate today() { return g_now; }

int asInt(Metric metric) { return static_cast<int>(metric); }

} // namespace

class ChallengesControllerTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase();
  void init();
  void cleanup();

  void refresh_listsTheWholeCatalog();
  void refresh_emptyLibrary_isLevelOneWithNothingUnlocked();
  void reading_unlocksTiersAndEarnsXp();
  void currentStreak_followsTheJournal();
  void createChallenge_addsItUnderMine();
  void createChallenge_withADeadline_countsDown();
  void createChallenge_invalidInput_isRejected_data();
  void createChallenge_invalidInput_isRejected();
  void createChallenge_genre_countsOnlyThatGenre();
  void deleteChallenge_removesTheRow();
  void adjustProgress_countsAManualChallengeByHand();
  void adjustProgress_onAMeasuredChallenge_isRejected();
  void adjustProgress_afterTheDeadline_isRejected();
  void sourceMine_showsMyChallengesWhateverTheCategory();
  void challengeUnlocked_seesTheUpdatedModel();
  void setPinned_persistsAndSortsFirst();
  void setPinned_aLockedSecret_isRefused();
  void markSeen_clearsTheNewBadge();
  void markAllSeen_clearsEveryBadgeAndSurvivesARestart();
  void challengeUnlocked_firesOnlyForTiersReachedWhileRunning();
  void challengeUnlocked_carriesACustomTitle();
  void details_returnsTheFullRow();
  void sourceAndCategory_filterTheList();
  void suggestions_rankGenresAndAuthorsByUse();

private:
  void addBook(qint64 isbn, int status, const QString &author = u"Author"_s, const QStringList &genres = {});
  void addSession(qint64 isbn, const QString &startedAt, int pagesFrom, int pagesTo, int minutes = 30);
  QVariant roleOf(const QString &key, int role) const;
  qint64 lastCustomId() const;
  std::unique_ptr<ChallengesController> makeController() const;

  TempLibrary _library;
  std::shared_ptr<ChallengeTable> _table;
  std::unique_ptr<ChallengesController> _controller;
};

void ChallengesControllerTest::initTestCase() { Q_INIT_RESOURCE(db_scripts); }

void ChallengesControllerTest::init() {
  QVERIFY(_library.open());
  g_now = QDate{2026, 4, 16};
  _table = std::make_shared<ChallengeTable>(_library.db());
  _controller = makeController();
}

void ChallengesControllerTest::cleanup() {
  _controller.reset();
  _table.reset();
  _library.close();
}

std::unique_ptr<ChallengesController> ChallengesControllerTest::makeController() const {
  return std::make_unique<ChallengesController>(_table, _library.books(), &today, nullptr);
}

void ChallengesControllerTest::addBook(qint64 isbn, int status, const QString &author, const QStringList &genres) {
  auto book = makeBook(isbn, u"Book %1"_s.arg(isbn), status);
  book.authorName = author;
  QVERIFY(_library.books()->addBook(book) > 0);
  if (!genres.isEmpty()) {
    QVERIFY(_library.books()->setGenres(isbn, genres));
  }
}

void ChallengesControllerTest::addSession(qint64 isbn, const QString &startedAt, int pagesFrom, int pagesTo,
                                          int minutes) {
  const QDateTime started = QDateTime::fromString(startedAt, Qt::ISODate);
  SqlQueryBuilder query;
  query
      .insertInto(u"reading_sessions"_s,
                  {u"book_isbn"_s, u"started_at"_s, u"ended_at"_s, u"pages_from"_s, u"pages_to"_s})
      .values({isbn, started.toString(Qt::ISODate),
               started.addSecs(static_cast<qint64>(minutes) * 60).toString(Qt::ISODate), pagesFrom, pagesTo});
  QString error;
  QVERIFY2(_library.db()->insert(query, &error) > 0, qPrintable(error));
}

QVariant ChallengesControllerTest::roleOf(const QString &key, int role) const {
  ChallengeListModel *model = _controller->allChallenges();
  for (int row = 0; row < model->rowCount(); ++row) {
    const QModelIndex index = model->index(row);
    if (index.data(ChallengeListModel::KeyRole).toString() == key) {
      return index.data(role);
    }
  }
  return {};
}

qint64 ChallengesControllerTest::lastCustomId() const {
  qint64 id = 0;
  for (const auto &row : _controller->allChallenges()->challenges()) {
    id = std::max(id, row.customId);
  }
  return id;
}

void ChallengesControllerTest::refresh_listsTheWholeCatalog() {
  _controller->refresh();
  const auto catalogSize = ChallengeCatalog::builtIn().size();
  QCOMPARE(_controller->allChallenges()->rowCount(), catalogSize);
  QCOMPARE(_controller->challenges()->rowCount(), catalogSize);
  QCOMPARE(_controller->totalCount(), catalogSize);

  int tiers = 0;
  for (const auto &definition : ChallengeCatalog::builtIn()) {
    tiers += static_cast<int>(definition.tiers.size());
  }
  QCOMPARE(_controller->totalTiers(), tiers);
}

void ChallengesControllerTest::refresh_emptyLibrary_isLevelOneWithNothingUnlocked() {
  _controller->refresh();
  QCOMPARE(_controller->xp(), 0);
  QCOMPARE(_controller->level(), 1);
  QCOMPARE(_controller->levelFloorXp(), 0);
  QCOMPARE(_controller->nextLevelXp(), ChallengeCatalog::kLevelStep);
  QCOMPARE(_controller->unlockedTiers(), 0);
  QCOMPARE(_controller->completedCount(), 0);
  QCOMPARE(_controller->newCount(), 0);
  QCOMPARE(_controller->currentStreak(), 0);
  QCOMPARE(_controller->customCount(), 0);
  QCOMPARE(roleOf(u"midnight"_s, ChallengeListModel::HiddenRole).toBool(), true);
}

void ChallengesControllerTest::reading_unlocksTiersAndEarnsXp() {
  _controller->refresh();
  const int xpBefore = _controller->xp();
  QSignalSpy summary{_controller.get(), &ChallengesController::summaryChanged};

  for (int i = 0; i < 5; ++i) {
    addBook(kIsbn + i, BookStatus::Finished, u"Pratchett"_s);
    addSession(kIsbn + i, QDate{2026, 4, 1}.addDays(i).toString(Qt::ISODate) + u"T12:00:00"_s, 0, 300);
  }
  _controller->refresh();

  QCOMPARE(roleOf(u"bookworm"_s, ChallengeListModel::TiersAchievedRole).toInt(), 2);
  QCOMPARE(roleOf(u"bookworm"_s, ChallengeListModel::CurrentRole).toInt(), 5);
  QCOMPARE(roleOf(u"bookworm"_s, ChallengeListModel::TargetRole).toInt(), 10);
  QCOMPARE(roleOf(u"bookworm"_s, ChallengeListModel::AchievedOnRole).toString(), u"2026-04-05"_s);
  QCOMPARE(roleOf(u"fan"_s, ChallengeListModel::TiersAchievedRole).toInt(), 2);
  QCOMPARE(roleOf(u"streak"_s, ChallengeListModel::CurrentRole).toInt(), 5);
  QCOMPARE(roleOf(u"sprint"_s, ChallengeListModel::TiersAchievedRole).toInt(), 3);
  QCOMPARE(roleOf(u"bookworm"_s, ChallengeListModel::NewRole).toBool(), true);

  QVERIFY(_controller->xp() > xpBefore);
  QVERIFY(_controller->unlockedTiers() >= 7);
  QVERIFY(_controller->newCount() > 0);
  QCOMPARE(_controller->level(), ChallengeCatalog::levelOf(_controller->xp()).level);
  QVERIFY(summary.count() >= 1);
}

void ChallengesControllerTest::currentStreak_followsTheJournal() {
  addBook(kIsbn, BookStatus::InProgress);
  addSession(kIsbn, u"2026-04-13T12:00:00"_s, 0, 10);
  addSession(kIsbn, u"2026-04-14T12:00:00"_s, 10, 20);
  addSession(kIsbn, u"2026-04-15T12:00:00"_s, 20, 30);
  _controller->refresh();
  QCOMPARE(_controller->currentStreak(), 3);

  addSession(kIsbn, u"2026-04-16T08:00:00"_s, 30, 40);
  _controller->refresh();
  QCOMPARE(_controller->currentStreak(), 4);
}

void ChallengesControllerTest::createChallenge_addsItUnderMine() {
  _controller->refresh();
  QVERIFY(_controller->createChallenge(u"  Finish the trilogy  "_s, u"All three"_s, u"⭐"_s, asInt(Metric::Manual), 3,
                                       u"ignored"_s, {}));

  const QString key = u"custom:%1"_s.arg(lastCustomId());
  QCOMPARE(roleOf(key, ChallengeListModel::TitleRole).toString(), u"Finish the trilogy"_s);
  QCOMPARE(roleOf(key, ChallengeListModel::DescriptionRole).toString(), u"All three"_s);
  QCOMPARE(roleOf(key, ChallengeListModel::IconRole).toString(), u"⭐"_s);
  QCOMPARE(roleOf(key, ChallengeListModel::TargetRole).toInt(), 3);
  QCOMPARE(roleOf(key, ChallengeListModel::FilterRole).toString(), QString{});
  QCOMPARE(roleOf(key, ChallengeListModel::DaysLeftRole).toInt(), -1);
  QCOMPARE(roleOf(key, ChallengeListModel::CustomRole).toBool(), true);
  QCOMPARE(_controller->customCount(), 1);

  _controller->setSource(static_cast<int>(Source::Mine));
  QCOMPARE(_controller->challenges()->rowCount(), 1);

  const auto stored = _table->getAllChallenges();
  QCOMPARE(stored.size(), 1);
  QCOMPARE(stored.constFirst().startsOn, today());
}

void ChallengesControllerTest::createChallenge_withADeadline_countsDown() {
  addBook(kIsbn, BookStatus::InProgress);
  addSession(kIsbn, u"2026-04-10T12:00:00"_s, 0, 90);
  addSession(kIsbn, u"2026-04-16T12:00:00"_s, 90, 130);
  QVERIFY(_controller->createChallenge(u"Sprint"_s, {}, {}, asInt(Metric::PagesRead), 100, {}, u"2026-04-25"_s));

  const QString key = u"custom:%1"_s.arg(lastCustomId());
  // Counts from the day it was made: the 10th's pages are not part of it.
  QCOMPARE(roleOf(key, ChallengeListModel::CurrentRole).toInt(), 40);
  QCOMPARE(roleOf(key, ChallengeListModel::DaysLeftRole).toInt(), 10);
  QCOMPARE(roleOf(key, ChallengeListModel::EndsOnRole).toString(), u"2026-04-25"_s);
}

void ChallengesControllerTest::createChallenge_invalidInput_isRejected_data() {
  QTest::addColumn<QString>("title");
  QTest::addColumn<int>("metric");
  QTest::addColumn<int>("target");
  QTest::addColumn<QString>("filter");
  QTest::addColumn<QString>("endIso");

  QTest::newRow("blank title") << u"  "_s << asInt(Metric::BooksFinished) << 3 << QString{} << QString{};
  QTest::newRow("zero target") << u"T"_s << asInt(Metric::BooksFinished) << 0 << QString{} << QString{};
  QTest::newRow("built-in metric") << u"T"_s << asInt(Metric::MorningStreak) << 3 << QString{} << QString{};
  QTest::newRow("negative metric") << u"T"_s << -1 << 3 << QString{} << QString{};
  QTest::newRow("metric past the end") << u"T"_s << 200 << 3 << QString{} << QString{};
  QTest::newRow("genre without a genre") << u"T"_s << asInt(Metric::GenreBooks) << 3 << u" "_s << QString{};
  QTest::newRow("unreadable deadline") << u"T"_s << asInt(Metric::PagesRead) << 3 << QString{} << u"soon"_s;
  QTest::newRow("deadline in the past") << u"T"_s << asInt(Metric::PagesRead) << 3 << QString{} << u"2026-04-01"_s;
}

void ChallengesControllerTest::createChallenge_invalidInput_isRejected() {
  QFETCH(QString, title);
  QFETCH(int, metric);
  QFETCH(int, target);
  QFETCH(QString, filter);
  QFETCH(QString, endIso);

  _controller->refresh();
  QVERIFY(!_controller->createChallenge(title, {}, {}, metric, target, filter, endIso));
  QVERIFY(_table->getAllChallenges().isEmpty());
  QCOMPARE(_controller->customCount(), 0);
}

void ChallengesControllerTest::createChallenge_genre_countsOnlyThatGenre() {
  QVERIFY(
      _controller->createChallenge(u"Fantasy month"_s, {}, u"🐉"_s, asInt(Metric::GenreBooks), 2, u"fantasy"_s, {}));
  addBook(kIsbn, BookStatus::Finished, u"A"_s, {u"Fantasy"_s});
  addBook(kIsbn + 1, BookStatus::Finished, u"B"_s, {u"Romance"_s});
  addSession(kIsbn, u"2026-04-16T09:00:00"_s, 0, 300);
  addSession(kIsbn + 1, u"2026-04-16T10:00:00"_s, 0, 300);
  _controller->refresh();

  const QString key = u"custom:%1"_s.arg(lastCustomId());
  QCOMPARE(roleOf(key, ChallengeListModel::CurrentRole).toInt(), 1);
  QCOMPARE(roleOf(key, ChallengeListModel::FilterRole).toString(), u"fantasy"_s);
}

void ChallengesControllerTest::deleteChallenge_removesTheRow() {
  QVERIFY(_controller->createChallenge(u"T"_s, {}, {}, asInt(Metric::BooksFinished), 3, {}, {}));
  const qint64 id = lastCustomId();
  QVERIFY(_controller->setPinned(u"custom:%1"_s.arg(id), true));

  QVERIFY(_controller->deleteChallenge(id));
  QCOMPARE(_controller->customCount(), 0);
  QVERIFY(!roleOf(u"custom:%1"_s.arg(id), ChallengeListModel::KeyRole).isValid());
  QVERIFY(_table->getStates().isEmpty());
  QVERIFY(!_controller->deleteChallenge(id));
}

void ChallengesControllerTest::adjustProgress_countsAManualChallengeByHand() {
  QVERIFY(_controller->createChallenge(u"Series"_s, {}, {}, asInt(Metric::Manual), 2, {}, {}));
  const qint64 id = lastCustomId();
  const QString key = u"custom:%1"_s.arg(id);

  QVERIFY(!_controller->adjustProgress(id, -1));
  QVERIFY(_controller->adjustProgress(id, 1));
  QCOMPARE(roleOf(key, ChallengeListModel::CurrentRole).toInt(), 1);
  QVERIFY(_controller->adjustProgress(id, 1));
  QCOMPARE(roleOf(key, ChallengeListModel::SectionRole).toInt(),
           static_cast<int>(ChallengesController::Section::Completed));
  QVERIFY(_controller->adjustProgress(id, -5));
  QCOMPARE(roleOf(key, ChallengeListModel::CurrentRole).toInt(), 0);
  QCOMPARE(_table->getAllChallenges().constFirst().progress, 0);
}

void ChallengesControllerTest::adjustProgress_onAMeasuredChallenge_isRejected() {
  QVERIFY(_controller->createChallenge(u"Pages"_s, {}, {}, asInt(Metric::PagesRead), 100, {}, {}));
  QVERIFY(!_controller->adjustProgress(lastCustomId(), 1));
  QVERIFY(!_controller->adjustProgress(9999, 1));
}

void ChallengesControllerTest::adjustProgress_afterTheDeadline_isRejected() {
  QVERIFY(_controller->createChallenge(u"Series"_s, {}, {}, asInt(Metric::Manual), 2, {}, u"2026-04-20"_s));
  const qint64 id = lastCustomId();
  QVERIFY(_controller->adjustProgress(id, 2));

  g_now = QDate{2026, 4, 25};
  _controller->refresh();
  const QString key = u"custom:%1"_s.arg(id);
  const int completed = static_cast<int>(ChallengesController::Section::Completed);
  QCOMPARE(roleOf(key, ChallengeListModel::SectionRole).toInt(), completed);
  // One stray tap after the deadline must not turn a finished challenge into an expired one.
  QVERIFY(!_controller->adjustProgress(id, -1));
  QCOMPARE(roleOf(key, ChallengeListModel::CurrentRole).toInt(), 2);
  QCOMPARE(roleOf(key, ChallengeListModel::SectionRole).toInt(), completed);
}

void ChallengesControllerTest::sourceMine_showsMyChallengesWhateverTheCategory() {
  _controller->refresh();
  _controller->setCategory(static_cast<int>(Category::Habits));
  QVERIFY(_controller->createChallenge(u"Mine"_s, {}, {}, asInt(Metric::BooksFinished), 3, {}, {}));
  _controller->setSource(static_cast<int>(Source::Mine));
  QCOMPARE(_controller->challenges()->rowCount(), 1);
}

void ChallengesControllerTest::challengeUnlocked_seesTheUpdatedModel() {
  _controller->refresh();
  bool detailsValid = false;
  int xpAtSignal = -1;
  connect(_controller.get(), &ChallengesController::challengeUnlocked, this, [&](const QString &key) {
    detailsValid = _controller->details(key).isValid();
    xpAtSignal = _controller->xp();
  });
  // Met the moment it is made, by the reading already logged today.
  addBook(kIsbn, BookStatus::InProgress);
  addSession(kIsbn, u"2026-04-16T10:00:00"_s, 0, 50);
  QVERIFY(_controller->createChallenge(u"Warm-up"_s, {}, {}, asInt(Metric::PagesRead), 10, {}, {}));
  QVERIFY(detailsValid);
  QCOMPARE(xpAtSignal, _controller->xp());
}

void ChallengesControllerTest::setPinned_persistsAndSortsFirst() {
  _controller->refresh();
  QVERIFY(_controller->setPinned(u"polyglot"_s, true));
  QCOMPARE(_controller->challenges()->index(0, 0).data(ChallengeListModel::KeyRole).toString(), u"polyglot"_s);
  QVERIFY(_controller->setPinned(u"polyglot"_s, true));

  const auto restarted = makeController();
  restarted->refresh();
  QCOMPARE(restarted->challenges()->index(0, 0).data(ChallengeListModel::PinnedRole).toBool(), true);

  QVERIFY(_controller->setPinned(u"polyglot"_s, false));
  QCOMPARE(roleOf(u"polyglot"_s, ChallengeListModel::PinnedRole).toBool(), false);
  QVERIFY(!_controller->setPinned(u"no-such"_s, true));
}

void ChallengesControllerTest::setPinned_aLockedSecret_isRefused() {
  _controller->refresh();
  QVERIFY(!_controller->setPinned(u"midnight"_s, true));
  // Even a pin written behind its back does not surface a locked secret.
  QVERIFY(_table->setPinned(u"midnight"_s, true));
  _controller->refresh();
  QCOMPARE(roleOf(u"midnight"_s, ChallengeListModel::PinnedRole).toBool(), false);
}

void ChallengesControllerTest::markSeen_clearsTheNewBadge() {
  addBook(kIsbn, BookStatus::Finished);
  addSession(kIsbn, u"2026-04-10T12:00:00"_s, 0, 300);
  _controller->refresh();
  QCOMPARE(roleOf(u"bookworm"_s, ChallengeListModel::NewRole).toBool(), true);
  const int before = _controller->newCount();

  _controller->markSeen(u"bookworm"_s);
  QCOMPARE(roleOf(u"bookworm"_s, ChallengeListModel::NewRole).toBool(), false);
  QCOMPARE(_controller->newCount(), before - 1);
  QCOMPARE(_table->getStates().value(u"bookworm"_s).seenTiers, 1);

  // A later tier is new again.
  for (int i = 1; i < 5; ++i) {
    addBook(kIsbn + i, BookStatus::Finished);
    addSession(kIsbn + i, u"2026-04-11T12:00:00"_s, 0, 300);
  }
  _controller->refresh();
  QCOMPARE(roleOf(u"bookworm"_s, ChallengeListModel::NewRole).toBool(), true);
}

void ChallengesControllerTest::markAllSeen_clearsEveryBadgeAndSurvivesARestart() {
  addBook(kIsbn, BookStatus::Finished);
  addSession(kIsbn, u"2026-04-10T23:50:00"_s, 0, 300, 20);
  _controller->refresh();
  QVERIFY(_controller->newCount() > 1);

  _controller->markAllSeen();
  QCOMPARE(_controller->newCount(), 0);

  const auto restarted = makeController();
  restarted->refresh();
  QCOMPARE(restarted->newCount(), 0);
  QCOMPARE(restarted->unlockedTiers(), _controller->unlockedTiers());
}

void ChallengesControllerTest::challengeUnlocked_firesOnlyForTiersReachedWhileRunning() {
  addBook(kIsbn, BookStatus::Finished);
  addSession(kIsbn, u"2026-04-10T12:00:00"_s, 0, 300);
  QSignalSpy unlocked{_controller.get(), &ChallengesController::challengeUnlocked};

  _controller->refresh();
  QCOMPARE(unlocked.count(), 0);
  _controller->refresh();
  QCOMPARE(unlocked.count(), 0);

  for (int i = 1; i < 5; ++i) {
    addBook(kIsbn + i, BookStatus::Finished);
    addSession(kIsbn + i, u"2026-04-12T12:00:00"_s, 0, 300);
  }
  _controller->refresh();

  QStringList keys;
  for (const auto &call : unlocked) {
    keys.append(call.at(0).toString());
  }
  QVERIFY2(keys.contains(u"bookworm"_s), qPrintable(keys.join(u", "_s)));
  const auto bookworm = std::ranges::find_if(
      unlocked, [](const QList<QVariant> &call) { return call.at(0).toString() == u"bookworm"_s; });
  QCOMPARE(bookworm->at(1).toInt(), 2);
  QVERIFY(bookworm->at(2).toString().isEmpty());
}

void ChallengesControllerTest::challengeUnlocked_carriesACustomTitle() {
  _controller->refresh();
  QVERIFY(_controller->createChallenge(u"Trilogy"_s, {}, u"🐉"_s, asInt(Metric::Manual), 1, {}, {}));
  QSignalSpy unlocked{_controller.get(), &ChallengesController::challengeUnlocked};

  QVERIFY(_controller->adjustProgress(lastCustomId(), 1));
  QCOMPARE(unlocked.count(), 1);
  QCOMPARE(unlocked.first().at(0).toString(), u"custom:%1"_s.arg(lastCustomId()));
  QCOMPARE(unlocked.first().at(1).toInt(), 1);
  QCOMPARE(unlocked.first().at(2).toString(), u"Trilogy"_s);
  QCOMPARE(unlocked.first().at(3).toString(), u"🐉"_s);

  // Dropping back and reaching it again is not a second unlock.
  QVERIFY(_controller->adjustProgress(lastCustomId(), -1));
  QVERIFY(_controller->adjustProgress(lastCustomId(), 1));
  QCOMPARE(unlocked.count(), 1);
}

void ChallengesControllerTest::details_returnsTheFullRow() {
  addBook(kIsbn, BookStatus::Finished);
  addSession(kIsbn, u"2026-04-10T12:00:00"_s, 0, 300);
  _controller->refresh();

  const auto details = _controller->details(u"bookworm"_s);
  QVERIFY(details.isValid());
  QCOMPARE(details.key, u"bookworm"_s);
  QCOMPARE(details.tiers, ChallengeCatalog::find(u"bookworm"_s)->tiers);
  QCOMPARE(details.tierDatesIso(), QStringList{u"2026-04-10"_s});
  QCOMPARE(details.tiersAchieved, 1);
  QCOMPARE(details.categoryValue(), static_cast<int>(Category::Milestones));
  QVERIFY(details.isNew());

  QVERIFY(!_controller->details(u"nope"_s).isValid());
}

void ChallengesControllerTest::sourceAndCategory_filterTheList() {
  _controller->refresh();
  QVERIFY(_controller->createChallenge(u"Mine"_s, {}, {}, asInt(Metric::BooksFinished), 3, {}, {}));
  QSignalSpy source{_controller.get(), &ChallengesController::sourceChanged};
  QSignalSpy category{_controller.get(), &ChallengesController::categoryChanged};

  _controller->setSource(static_cast<int>(Source::BuiltIn));
  QCOMPARE(_controller->challenges()->rowCount(), ChallengeCatalog::builtIn().size());
  _controller->setSource(static_cast<int>(Source::BuiltIn));
  _controller->setSource(7);
  QCOMPARE(source.count(), 1);
  QCOMPARE(_controller->source(), static_cast<int>(Source::BuiltIn));

  _controller->setCategory(static_cast<int>(Category::Secret));
  for (int row = 0; row < _controller->challenges()->rowCount(); ++row) {
    QCOMPARE(_controller->challenges()->index(row, 0).data(ChallengeListModel::CategoryRole).toInt(),
             static_cast<int>(Category::Secret));
  }
  QVERIFY(_controller->challenges()->rowCount() > 0);
  _controller->setCategory(42);
  _controller->setCategory(-5);
  QCOMPARE(category.count(), 1);

  _controller->setCategory(static_cast<int>(Category::AnyCategory));
  _controller->setSource(static_cast<int>(Source::All));
  QCOMPARE(_controller->challenges()->rowCount(), ChallengeCatalog::builtIn().size() + 1);
}

void ChallengesControllerTest::suggestions_rankGenresAndAuthorsByUse() {
  QSignalSpy suggestions{_controller.get(), &ChallengesController::suggestionsChanged};
  addBook(kIsbn, BookStatus::None, u"Tolkien"_s, {u"Fantasy"_s});
  addBook(kIsbn + 1, BookStatus::None, u"Pratchett"_s, {u"Fantasy"_s, u"Humor"_s});
  addBook(kIsbn + 2, BookStatus::None, u"Pratchett"_s, {u"Humor"_s, u"Fantasy"_s});
  addBook(kIsbn + 3, BookStatus::None, u"Austen"_s, {u"Romance"_s});
  _controller->refresh();

  QCOMPARE(_controller->genreSuggestions(), (QStringList{u"Fantasy"_s, u"Humor"_s, u"Romance"_s}));
  QCOMPARE(_controller->authorSuggestions(), (QStringList{u"Pratchett"_s, u"Austen"_s, u"Tolkien"_s}));
  QCOMPARE(suggestions.count(), 1);
  _controller->refresh();
  QCOMPARE(suggestions.count(), 1);
}

QTEST_GUILESS_MAIN(ChallengesControllerTest)
#include "ChallengesControllerTest.moc"
