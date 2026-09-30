#include "services/challenges/ChallengeCatalog.hpp"

#include "services/dto/ChallengeDTO.hpp"

#include <QSet>
#include <QTest>

using Qt::StringLiterals::operator""_s;

using readary::services::ChallengeCatalog;
using readary::services::ChallengeCategory;
using readary::services::ChallengeDefinition;
using readary::services::ChallengeMetric;
using readary::services::CustomChallengeDTO;

class ChallengeCatalogTest : public QObject {
  Q_OBJECT

private slots:
  void builtIn_keysAreUnique();
  void builtIn_everyDefinitionIsWellFormed();
  void builtIn_secretsLiveInTheSecretCategory();
  void builtIn_neverUsesAHandCountedMetric();
  void builtIn_coversEveryCategoryButCustom();
  void find_returnsTheDefinitionOrNull();
  void pointsFor_growWithTheTier();
  void levelOf_data();
  void levelOf();
  void levelOf_rangeAlwaysHoldsTheXp();
};

void ChallengeCatalogTest::builtIn_keysAreUnique() {
  QSet<QString> keys;
  for (const ChallengeDefinition &definition : ChallengeCatalog::builtIn()) {
    QVERIFY2(!keys.contains(definition.key), qPrintable(definition.key));
    keys.insert(definition.key);
  }
  QVERIFY(keys.size() >= 30);
}

void ChallengeCatalogTest::builtIn_everyDefinitionIsWellFormed() {
  for (const ChallengeDefinition &definition : ChallengeCatalog::builtIn()) {
    const QByteArray key = definition.key.toUtf8();
    QVERIFY2(!definition.key.isEmpty() && !definition.key.startsWith(u"custom:"_s), key.constData());
    QVERIFY2(!definition.icon.isEmpty(), key.constData());
    QVERIFY2(definition.basePoints > 0, key.constData());
    QVERIFY2(!definition.tiers.isEmpty(), key.constData());
    QVERIFY2(definition.tiers.first() > 0, key.constData());
    for (qsizetype i = 1; i < definition.tiers.size(); ++i) {
      QVERIFY2(definition.tiers.at(i) > definition.tiers.at(i - 1), key.constData());
    }
    QVERIFY2(definition.metric != ChallengeMetric::Count, key.constData());
    QVERIFY2(definition.category != ChallengeCategory::Custom, key.constData());
  }
}

void ChallengeCatalogTest::builtIn_secretsLiveInTheSecretCategory() {
  int secrets = 0;
  for (const ChallengeDefinition &definition : ChallengeCatalog::builtIn()) {
    QCOMPARE(definition.secret, definition.category == ChallengeCategory::Secret);
    secrets += definition.secret ? 1 : 0;
  }
  QVERIFY(secrets > 0);
}

void ChallengeCatalogTest::builtIn_neverUsesAHandCountedMetric() {
  for (const ChallengeDefinition &definition : ChallengeCatalog::builtIn()) {
    QVERIFY2(definition.metric != ChallengeMetric::Manual, qPrintable(definition.key));
    QVERIFY2(!CustomChallengeDTO::needsFilter(definition.metric), qPrintable(definition.key));
  }
}

void ChallengeCatalogTest::builtIn_coversEveryCategoryButCustom() {
  QSet<int> categories;
  for (const ChallengeDefinition &definition : ChallengeCatalog::builtIn()) {
    categories.insert(static_cast<int>(definition.category));
  }
  for (int category = 0; category < static_cast<int>(ChallengeCategory::Custom); ++category) {
    QVERIFY2(categories.contains(category), qPrintable(QString::number(category)));
  }
}

void ChallengeCatalogTest::find_returnsTheDefinitionOrNull() {
  const ChallengeDefinition *streak = ChallengeCatalog::find(u"streak"_s);
  QVERIFY(streak != nullptr);
  QCOMPARE(streak->metric, ChallengeMetric::ReadingStreak);
  QVERIFY(ChallengeCatalog::find(u"nope"_s) == nullptr);
  QVERIFY(ChallengeCatalog::find({}) == nullptr);
}

void ChallengeCatalogTest::pointsFor_growWithTheTier() {
  const ChallengeDefinition definition{.key = u"k"_s, .tiers = {1, 2, 3}, .basePoints = 15};
  QCOMPARE(definition.pointsFor(0), 15);
  QCOMPARE(definition.pointsFor(1), 30);
  QCOMPARE(definition.pointsFor(2), 45);
}

void ChallengeCatalogTest::levelOf_data() {
  QTest::addColumn<int>("xp");
  QTest::addColumn<int>("level");
  QTest::addColumn<int>("floorXp");
  QTest::addColumn<int>("nextXp");

  QTest::newRow("nothing yet") << 0 << 1 << 0 << 50;
  QTest::newRow("negative is nothing") << -20 << 1 << 0 << 50;
  QTest::newRow("just short of 2") << 49 << 1 << 0 << 50;
  QTest::newRow("exactly 2") << 50 << 2 << 50 << 150;
  QTest::newRow("inside 3") << 200 << 3 << 150 << 300;
  QTest::newRow("exactly 4") << 300 << 4 << 300 << 500;
  QTest::newRow("far along") << 2750 << 11 << 2750 << 3300;
}

void ChallengeCatalogTest::levelOf() {
  QFETCH(int, xp);
  QFETCH(int, level);
  QFETCH(int, floorXp);
  QFETCH(int, nextXp);

  const ChallengeCatalog::Level result = ChallengeCatalog::levelOf(xp);
  QCOMPARE(result.level, level);
  QCOMPARE(result.floorXp, floorXp);
  QCOMPARE(result.nextXp, nextXp);
}

void ChallengeCatalogTest::levelOf_rangeAlwaysHoldsTheXp() {
  int previous = 1;
  for (int xp = 0; xp <= 5000; xp += 7) {
    const ChallengeCatalog::Level level = ChallengeCatalog::levelOf(xp);
    QVERIFY(level.floorXp <= xp && xp < level.nextXp);
    QVERIFY(level.level >= previous);
    previous = level.level;
  }
}

QTEST_GUILESS_MAIN(ChallengeCatalogTest)
#include "ChallengeCatalogTest.moc"
