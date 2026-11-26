#include "controllers/SettingsController.hpp"
#include "models/settings/FontModel.hpp"
#include "models/settings/LanguageModel.hpp"

#include <QMetaProperty>
#include <QSet>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

using readary::controllers::SettingsController;

class SettingsControllerTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase();
  void init();

  void controller_ownsBothSettingsModels();
  void models_areParentedToTheController();
  void models_areStableAcrossReads();
  void languageModel_startsOnTheStoredLanguage();
  void fontModel_startsOnTheStoredFont();

  void themes_listFiveLightThenFiveDarkIds();
  void theme_defaultsToTheFirstListedTheme();
  void theme_persistsAcrossInstances();
  void theme_notifiesOnlyOnChange();
  void theme_rejectsAnUnknownId();
  void theme_fallsBackOnAnUnknownStoredId();
  void readingBackground_defaultsToCoverBlur();
  void readingBackground_persistsAcrossInstances();
  void readingBackground_notifiesOnlyOnChange();
  void readingBackground_rejectsAnOutOfRangeValue();
  void readingBackground_fallsBackOnAnUnknownStoredValue_data();
  void readingBackground_fallsBackOnAnUnknownStoredValue();
  void autoOpenBook_defaultsToOff();
  void autoOpenBook_persistsAcrossInstances();
  void autoOpenBook_notifiesOnlyOnChange();
};

void SettingsControllerTest::initTestCase() {
  QStandardPaths::setTestModeEnabled(true);
  QCoreApplication::setOrganizationName("DarieszzBooksTests");
  QCoreApplication::setOrganizationDomain("tests.darieszzbooks.local");
  QCoreApplication::setApplicationName("SettingsControllerTest");
}

void SettingsControllerTest::init() {
  QSettings settings;
  settings.clear();
  settings.sync();
}

void SettingsControllerTest::controller_ownsBothSettingsModels() {
  SettingsController controller;

  QVERIFY(controller.languageModel() != nullptr);
  QVERIFY(controller.fontModel() != nullptr);
}

void SettingsControllerTest::models_areParentedToTheController() {
  // QML only ever sees them through the controller, so their lifetime is its own.
  SettingsController controller;

  QCOMPARE(controller.languageModel()->parent(), &controller);
  QCOMPARE(controller.fontModel()->parent(), &controller);
}

void SettingsControllerTest::models_areStableAcrossReads() {
  // Both properties are CONSTANT, so QML binds them once and never re-reads.
  // Go through the metaobject, which is the path QML actually takes — a getter
  // comparison would pass even if the Q_PROPERTY named the wrong function.
  SettingsController controller;

  const QMetaObject &meta = SettingsController::staticMetaObject;
  const QMetaProperty language = meta.property(meta.indexOfProperty("languageModel"));
  const QMetaProperty font = meta.property(meta.indexOfProperty("fontModel"));
  QVERIFY(language.isValid());
  QVERIFY(font.isValid());
  QVERIFY(language.isConstant());
  QVERIFY(font.isConstant());

  QCOMPARE(language.read(&controller).value<readary::models::LanguageModel *>(), controller.languageModel());
  QCOMPARE(font.read(&controller).value<readary::models::FontModel *>(), controller.fontModel());
}

void SettingsControllerTest::languageModel_startsOnTheStoredLanguage() {
  {
    QSettings settings;
    settings.setValue("ui/language", static_cast<int>(readary::models::LanguageModel::Code::Ukrainian));
    settings.sync();
  }

  SettingsController controller;

  QCOMPARE(controller.languageModel()->current(), readary::models::LanguageModel::Code::Ukrainian);
}

void SettingsControllerTest::fontModel_startsOnTheStoredFont() {
  {
    QSettings settings;
    settings.setValue("ui/font", static_cast<int>(readary::models::FontModel::Code::NotoColorEmoji));
    settings.sync();
  }

  SettingsController controller;

  QCOMPARE(controller.fontModel()->current(), readary::models::FontModel::Code::NotoColorEmoji);
}

void SettingsControllerTest::themes_listFiveLightThenFiveDarkIds() {
  const QStringList themes = SettingsController::themes();

  QCOMPARE(themes.size(), 10);
  QCOMPARE(themes.first(), SettingsController::defaultTheme());
  QCOMPARE(QSet<QString>(themes.cbegin(), themes.cend()).size(), themes.size());
}

void SettingsControllerTest::theme_defaultsToTheFirstListedTheme() {
  const SettingsController controller;

  QCOMPARE(controller.theme(), QStringLiteral("pink"));
}

void SettingsControllerTest::theme_persistsAcrossInstances() {
  {
    SettingsController controller;
    controller.setTheme(QStringLiteral("navy"));
  }

  const SettingsController reopened;

  QCOMPARE(reopened.theme(), QStringLiteral("navy"));
}

void SettingsControllerTest::theme_notifiesOnlyOnChange() {
  SettingsController controller;
  const QSignalSpy spy(&controller, &SettingsController::themeChanged);

  controller.setTheme(QStringLiteral("forest"));
  controller.setTheme(QStringLiteral("forest"));

  QCOMPARE(spy.count(), 1);
}

void SettingsControllerTest::theme_rejectsAnUnknownId() {
  SettingsController controller;
  controller.setTheme(QStringLiteral("plum"));
  const QSignalSpy spy(&controller, &SettingsController::themeChanged);

  controller.setTheme(QStringLiteral("mint"));
  controller.setTheme({});

  QCOMPARE(controller.theme(), QStringLiteral("plum"));
  QCOMPARE(spy.count(), 0);
}

void SettingsControllerTest::theme_fallsBackOnAnUnknownStoredId() {
  {
    QSettings settings;
    settings.setValue("ui/theme", "mint");
    settings.sync();
  }

  const SettingsController controller;

  QCOMPARE(controller.theme(), SettingsController::defaultTheme());
}

void SettingsControllerTest::readingBackground_defaultsToCoverBlur() {
  const SettingsController controller;

  QCOMPARE(controller.readingBackground(), SettingsController::ReadingBackground::CoverBlur);
}

void SettingsControllerTest::readingBackground_persistsAcrossInstances() {
  {
    SettingsController controller;
    controller.setReadingBackground(SettingsController::ReadingBackground::Genre);
  }

  const SettingsController reopened;

  QCOMPARE(reopened.readingBackground(), SettingsController::ReadingBackground::Genre);
}

void SettingsControllerTest::readingBackground_notifiesOnlyOnChange() {
  SettingsController controller;
  const QSignalSpy spy(&controller, &SettingsController::readingBackgroundChanged);

  controller.setReadingBackground(SettingsController::ReadingBackground::Plain);
  controller.setReadingBackground(SettingsController::ReadingBackground::Plain);

  QCOMPARE(spy.count(), 1);
}

void SettingsControllerTest::readingBackground_rejectsAnOutOfRangeValue() {
  SettingsController controller;
  const QSignalSpy spy(&controller, &SettingsController::readingBackgroundChanged);

  controller.setProperty("readingBackground", 3);
  controller.setProperty("readingBackground", 200);

  QCOMPARE(controller.readingBackground(), SettingsController::ReadingBackground::CoverBlur);
  QCOMPARE(spy.count(), 0);
}

void SettingsControllerTest::readingBackground_fallsBackOnAnUnknownStoredValue_data() {
  QTest::addColumn<QVariant>("stored");

  QTest::newRow("too large") << QVariant{42};
  QTest::newRow("negative") << QVariant{-1};
  QTest::newRow("not a number") << QVariant{QStringLiteral("blur")};
}

void SettingsControllerTest::readingBackground_fallsBackOnAnUnknownStoredValue() {
  QFETCH(QVariant, stored);
  {
    QSettings settings;
    settings.setValue("reading/background", stored);
    settings.sync();
  }

  const SettingsController controller;

  QCOMPARE(controller.readingBackground(), SettingsController::ReadingBackground::CoverBlur);
}

void SettingsControllerTest::autoOpenBook_defaultsToOff() {
  const SettingsController controller;

  QVERIFY(!controller.autoOpenBook());
}

void SettingsControllerTest::autoOpenBook_persistsAcrossInstances() {
  {
    SettingsController controller;
    controller.setAutoOpenBook(true);
  }

  const SettingsController reopened;

  QVERIFY(reopened.autoOpenBook());
}

void SettingsControllerTest::autoOpenBook_notifiesOnlyOnChange() {
  SettingsController controller;
  const QSignalSpy spy(&controller, &SettingsController::autoOpenBookChanged);

  controller.setAutoOpenBook(true);
  controller.setAutoOpenBook(true);

  QCOMPARE(spy.count(), 1);
}

QTEST_GUILESS_MAIN(SettingsControllerTest)
#include "SettingsControllerTest.moc"
