#include "services/storage/ChallengeTable.hpp"

#include "core/db/SqlQueryBuilder.hpp"
#include "support/TempLibrary.hpp"

#include <QTest>
#include <QTimeZone>

#include <memory>

using Qt::StringLiterals::operator""_s;

using readary::core::SqlQueryBuilder;
using readary::services::ChallengeMetric;
using readary::services::ChallengeStateDTO;
using readary::services::ChallengeTable;
using readary::services::CustomChallengeDTO;
using readary::tests::TempLibrary;

namespace {

CustomChallengeDTO challengeOf(ChallengeMetric metric, int target) {
  CustomChallengeDTO challenge;
  challenge.title = u"Series"_s;
  challenge.metric = metric;
  challenge.target = target;
  challenge.startsOn = QDate{2026, 4, 1};
  return challenge;
}

} // namespace

class ChallengeTableTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase();
  void init();
  void cleanup();

  void dto_validation_data();
  void dto_validation();
  void dto_keyOf();
  void getAllChallenges_onAnEmptyLibrary_returnsNothing();
  void addChallenge_storesEveryField();
  void addChallenge_dropsAFilterTheMetricDoesNotUse();
  void addChallenge_invalid_isRejected();
  void schema_rejectsWhatTheDtoWould();
  void deleteChallenge_removesItAndItsState();
  void deleteChallenge_unknownId_returnsFalse();
  void setProgress_writesTheCount();
  void setProgress_negativeOrUnknown_isRejected();
  void states_startEmpty();
  void setPinned_createsAndUpdatesTheState();
  void setSeenTiers_keepsThePin();
  void state_emptyKeyOrNegativeTiers_isRejected();

private:
  TempLibrary _library;
  std::unique_ptr<ChallengeTable> _table;
};

void ChallengeTableTest::initTestCase() { Q_INIT_RESOURCE(db_scripts); }

void ChallengeTableTest::init() {
  QVERIFY(_library.open());
  _table = std::make_unique<ChallengeTable>(_library.db());
}

void ChallengeTableTest::cleanup() {
  _table.reset();
  _library.close();
}

void ChallengeTableTest::dto_validation_data() {
  QTest::addColumn<int>("metric");
  QTest::addColumn<int>("target");
  QTest::addColumn<QString>("title");
  QTest::addColumn<QString>("filter");
  QTest::addColumn<QDate>("endsOn");
  QTest::addColumn<bool>("valid");

  const int books = static_cast<int>(ChallengeMetric::BooksFinished);
  const int genre = static_cast<int>(ChallengeMetric::GenreBooks);
  const int author = static_cast<int>(ChallengeMetric::AuthorBooks);
  const QDate none;

  QTest::newRow("plain") << books << 3 << u"T"_s << QString{} << none << true;
  QTest::newRow("zero target") << books << 0 << u"T"_s << QString{} << none << false;
  QTest::newRow("negative target") << books << -1 << u"T"_s << QString{} << none << false;
  QTest::newRow("blank title") << books << 3 << u"   "_s << QString{} << none << false;
  QTest::newRow("genre without one") << genre << 3 << u"T"_s << u"  "_s << none << false;
  QTest::newRow("genre with one") << genre << 3 << u"T"_s << u"Fantasy"_s << none << true;
  QTest::newRow("author with one") << author << 3 << u"T"_s << u"Austen"_s << none << true;
  QTest::newRow("deadline before start") << books << 3 << u"T"_s << QString{} << QDate{2026, 3, 31} << false;
  QTest::newRow("deadline on the start") << books << 3 << u"T"_s << QString{} << QDate{2026, 4, 1} << true;
  QTest::newRow("built-in only metric") << static_cast<int>(ChallengeMetric::MorningStreak) << 3 << u"T"_s << QString{}
                                        << none << false;
  QTest::newRow("out of range metric") << static_cast<int>(ChallengeMetric::Count) << 3 << u"T"_s << QString{} << none
                                       << false;
}

void ChallengeTableTest::dto_validation() {
  QFETCH(int, metric);
  QFETCH(int, target);
  QFETCH(QString, title);
  QFETCH(QString, filter);
  QFETCH(QDate, endsOn);
  QFETCH(bool, valid);

  CustomChallengeDTO challenge = challengeOf(static_cast<ChallengeMetric>(metric), target);
  challenge.title = title;
  challenge.filter = filter;
  challenge.endsOn = endsOn;
  QCOMPARE(challenge.isValid(), valid);
}

void ChallengeTableTest::dto_keyOf() {
  QCOMPARE(CustomChallengeDTO::keyOf(12), u"custom:12"_s);
  CustomChallengeDTO challenge;
  challenge.id = 3;
  QCOMPARE(challenge.key(), u"custom:3"_s);
}

void ChallengeTableTest::getAllChallenges_onAnEmptyLibrary_returnsNothing() {
  QVERIFY(_table->getAllChallenges().isEmpty());
}

void ChallengeTableTest::addChallenge_storesEveryField() {
  CustomChallengeDTO challenge = challengeOf(ChallengeMetric::GenreBooks, 5);
  challenge.title = u"  Fantasy spring  "_s;
  challenge.description = u" Five fantasy books "_s;
  challenge.icon = u"🐉"_s;
  challenge.filter = u" Fantasy "_s;
  challenge.endsOn = QDate{2026, 5, 31};
  challenge.progress = 1;
  challenge.createdAt = QDateTime{QDate{2026, 4, 1}, QTime{9, 30}, QTimeZone::UTC};

  const qint64 id = _table->addChallenge(challenge);
  QVERIFY(id > 0);

  const auto stored = _table->getAllChallenges();
  QCOMPARE(stored.size(), 1);
  const CustomChallengeDTO &row = stored.constFirst();
  QCOMPARE(row.id, id);
  QCOMPARE(row.title, u"Fantasy spring"_s);
  QCOMPARE(row.description, u"Five fantasy books"_s);
  QCOMPARE(row.icon, u"🐉"_s);
  QCOMPARE(row.metric, ChallengeMetric::GenreBooks);
  QCOMPARE(row.target, 5);
  QCOMPARE(row.filter, u"Fantasy"_s);
  QCOMPARE(row.startsOn, QDate(2026, 4, 1));
  QCOMPARE(row.endsOn, QDate(2026, 5, 31));
  QCOMPARE(row.progress, 1);
  QCOMPARE(row.createdAt, challenge.createdAt);
  QVERIFY(row.isValid());
}

void ChallengeTableTest::addChallenge_dropsAFilterTheMetricDoesNotUse() {
  CustomChallengeDTO challenge = challengeOf(ChallengeMetric::PagesRead, 500);
  challenge.filter = u"Fantasy"_s;
  QVERIFY(_table->addChallenge(challenge) > 0);

  const auto stored = _table->getAllChallenges();
  QCOMPARE(stored.size(), 1);
  QVERIFY(stored.constFirst().filter.isEmpty());
  QVERIFY(!stored.constFirst().endsOn.isValid());
  QVERIFY(stored.constFirst().description.isEmpty());
  QVERIFY(stored.constFirst().createdAt.isValid());
}

void ChallengeTableTest::addChallenge_invalid_isRejected() {
  QCOMPARE(_table->addChallenge(challengeOf(ChallengeMetric::BooksFinished, 0)), 0);
  QCOMPARE(_table->addChallenge(challengeOf(ChallengeMetric::AuthorBooks, 2)), 0);
  QCOMPARE(_table->addChallenge(challengeOf(ChallengeMetric::Comeback, 1)), 0);
  QVERIFY(_table->getAllChallenges().isEmpty());
}

void ChallengeTableTest::schema_rejectsWhatTheDtoWould() {
  // The CHECK constraints hold even for a row written past the DTO.
  const auto insert = [this](int metric, const QVariant &filter, const QString &title) {
    SqlQueryBuilder query;
    query
        .insertInto(u"challenges"_s,
                    {u"title"_s, u"metric"_s, u"target"_s, u"filter"_s, u"starts_on"_s, u"created_at"_s})
        .values({title, metric, 3, filter, u"2026-04-01"_s, u"2026-04-01T00:00:00Z"_s});
    QString error;
    return _library.db()->insert(query, &error);
  };
  QVERIFY(insert(9, QVariant{}, u"T"_s) < 0);
  QVERIFY(insert(static_cast<int>(ChallengeMetric::GenreBooks), QVariant{QMetaType::fromType<QString>()}, u"T"_s) < 0);
  QVERIFY(insert(0, QVariant{QMetaType::fromType<QString>()}, u"  "_s) < 0);
  QVERIFY(insert(0, QVariant{QMetaType::fromType<QString>()}, u"T"_s) > 0);
}

void ChallengeTableTest::deleteChallenge_removesItAndItsState() {
  const qint64 kept = _table->addChallenge(challengeOf(ChallengeMetric::BooksFinished, 3));
  const qint64 gone = _table->addChallenge(challengeOf(ChallengeMetric::PagesRead, 300));
  QVERIFY(_table->setPinned(CustomChallengeDTO::keyOf(gone), true));
  QVERIFY(_table->setPinned(CustomChallengeDTO::keyOf(kept), true));

  QVERIFY(_table->deleteChallenge(gone));

  const auto stored = _table->getAllChallenges();
  QCOMPARE(stored.size(), 1);
  QCOMPARE(stored.constFirst().id, kept);
  const auto states = _table->getStates();
  QVERIFY(!states.contains(CustomChallengeDTO::keyOf(gone)));
  QVERIFY(states.contains(CustomChallengeDTO::keyOf(kept)));
}

void ChallengeTableTest::deleteChallenge_unknownId_returnsFalse() { QVERIFY(!_table->deleteChallenge(42)); }

void ChallengeTableTest::setProgress_writesTheCount() {
  const qint64 id = _table->addChallenge(challengeOf(ChallengeMetric::Manual, 3));
  QVERIFY(_table->setProgress(id, 2));
  QCOMPARE(_table->getAllChallenges().constFirst().progress, 2);
  QVERIFY(_table->setProgress(id, 0));
  QCOMPARE(_table->getAllChallenges().constFirst().progress, 0);
}

void ChallengeTableTest::setProgress_negativeOrUnknown_isRejected() {
  const qint64 id = _table->addChallenge(challengeOf(ChallengeMetric::Manual, 3));
  QVERIFY(!_table->setProgress(id, -1));
  QVERIFY(!_table->setProgress(id + 100, 1));
  QCOMPARE(_table->getAllChallenges().constFirst().progress, 0);
}

void ChallengeTableTest::states_startEmpty() { QVERIFY(_table->getStates().isEmpty()); }

void ChallengeTableTest::setPinned_createsAndUpdatesTheState() {
  QVERIFY(_table->setPinned(u"streak"_s, true));
  QCOMPARE(_table->getStates().value(u"streak"_s), (ChallengeStateDTO{.pinned = true, .seenTiers = 0}));

  QVERIFY(_table->setPinned(u"streak"_s, false));
  QCOMPARE(_table->getStates().value(u"streak"_s), (ChallengeStateDTO{.pinned = false, .seenTiers = 0}));
  QCOMPARE(_table->getStates().size(), 1);
}

void ChallengeTableTest::setSeenTiers_keepsThePin() {
  QVERIFY(_table->setPinned(u"bookworm"_s, true));
  QVERIFY(_table->setSeenTiers(u"bookworm"_s, 3));
  QVERIFY(_table->setSeenTiers(u"pages"_s, 1));

  const auto states = _table->getStates();
  QCOMPARE(states.value(u"bookworm"_s), (ChallengeStateDTO{.pinned = true, .seenTiers = 3}));
  QCOMPARE(states.value(u"pages"_s), (ChallengeStateDTO{.pinned = false, .seenTiers = 1}));
}

void ChallengeTableTest::state_emptyKeyOrNegativeTiers_isRejected() {
  QVERIFY(!_table->setPinned({}, true));
  QVERIFY(!_table->setSeenTiers(u"streak"_s, -1));
  QVERIFY(_table->getStates().isEmpty());
}

QTEST_GUILESS_MAIN(ChallengeTableTest)
#include "ChallengeTableTest.moc"
