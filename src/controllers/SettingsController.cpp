#include "controllers/SettingsController.hpp"

#include <QCoreApplication>
#include <QLoggingCategory>
#include <QSettings>

using Qt::StringLiterals::operator""_L1;
using Qt::StringLiterals::operator""_s;

namespace {
Q_LOGGING_CATEGORY(lcSettings, "readary.controllers.settings")

using ReadingBackground = readary::controllers::SettingsController::ReadingBackground;

constexpr auto g_themeKey = "ui/theme"_L1;
constexpr auto g_readingBackgroundKey = "reading/background"_L1;
constexpr auto g_autoOpenBookKey = "reading/autoOpenBook"_L1;

constexpr ReadingBackground g_defaultReadingBackground = ReadingBackground::CoverBlur;
constexpr bool g_defaultAutoOpenBook = false;

bool isReadingBackground(int raw) {
  return raw >= static_cast<int>(ReadingBackground::Genre) && raw <= static_cast<int>(ReadingBackground::Plain);
}

QString storedTheme() {
  const QString stored = QSettings{}.value(g_themeKey).toString();
  return readary::controllers::SettingsController::themes().contains(stored)
             ? stored
             : readary::controllers::SettingsController::defaultTheme();
}

ReadingBackground storedReadingBackground() {
  bool ok = false;
  const int raw = QSettings{}.value(g_readingBackgroundKey).toInt(&ok);
  return ok && isReadingBackground(raw) ? static_cast<ReadingBackground>(raw) : g_defaultReadingBackground;
}

bool storedAutoOpenBook() { return QSettings{}.value(g_autoOpenBookKey, g_defaultAutoOpenBook).toBool(); }

} // namespace

namespace readary::controllers {

SettingsController *SettingsController::s_instance = nullptr;

SettingsController::SettingsController(QObject *parent)
    : QObject{parent}, _languageModel{new models::LanguageModel{this}}, _fontModel{new models::FontModel{this}},
      _theme{storedTheme()}, _readingBackground{storedReadingBackground()}, _autoOpenBook{storedAutoOpenBook()} {
  qCInfo(lcSettings) << "SettingsController initialized, theme:" << _theme;
}

SettingsController::~SettingsController() = default;

models::LanguageModel *SettingsController::languageModel() const { return _languageModel; }

models::FontModel *SettingsController::fontModel() const { return _fontModel; }

QStringList SettingsController::themes() {
  return {u"pink"_s,  u"yellow"_s, u"green"_s,  u"blue"_s,   u"purple"_s,
          u"black"_s, u"navy"_s,   u"velvet"_s, u"forest"_s, u"plum"_s};
}

QString SettingsController::defaultTheme() { return u"pink"_s; }

QString SettingsController::theme() const { return _theme; }

void SettingsController::setTheme(const QString &theme) {
  if (_theme == theme) {
    return;
  }
  if (!themes().contains(theme)) {
    qCWarning(lcSettings) << "Rejected unknown theme:" << theme;
    return;
  }
  _theme = theme;
  QSettings settings;
  settings.setValue(g_themeKey, _theme);
  qCInfo(lcSettings) << "Theme changed to" << _theme;
  emit themeChanged();
}

SettingsController::ReadingBackground SettingsController::readingBackground() const { return _readingBackground; }

void SettingsController::setReadingBackground(ReadingBackground background) {
  if (!isReadingBackground(static_cast<int>(background)) || _readingBackground == background) {
    return;
  }
  _readingBackground = background;
  QSettings settings;
  settings.setValue(g_readingBackgroundKey, static_cast<int>(_readingBackground));
  emit readingBackgroundChanged();
}

bool SettingsController::autoOpenBook() const { return _autoOpenBook; }

void SettingsController::setAutoOpenBook(bool enabled) {
  if (_autoOpenBook == enabled) {
    return;
  }
  _autoOpenBook = enabled;
  QSettings settings;
  settings.setValue(g_autoOpenBookKey, _autoOpenBook);
  emit autoOpenBookChanged();
}

QString SettingsController::appVersion() { return QCoreApplication::applicationVersion(); }

void SettingsController::setInstance(SettingsController *instance) { s_instance = instance; }

SettingsController *SettingsController::create(QQmlEngine *engine, QJSEngine *scriptEngine) {
  Q_UNUSED(engine)
  Q_UNUSED(scriptEngine)
  Q_ASSERT_X(s_instance, "SettingsController::create", "setInstance() must be called before the QML engine loads");
  QQmlEngine::setObjectOwnership(s_instance, QQmlEngine::CppOwnership);
  return s_instance;
}

} // namespace readary::controllers
