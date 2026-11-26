#ifndef READARY_CONTROLLERS_SETTINGSCONTROLLER_HPP
#define READARY_CONTROLLERS_SETTINGSCONTROLLER_HPP

#include "models/settings/FontModel.hpp"
#include "models/settings/LanguageModel.hpp"

#include <QJSEngine>
#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include <cstdint>

namespace readary::controllers {

class SettingsController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON

  Q_PROPERTY(readary::models::LanguageModel *languageModel READ languageModel CONSTANT FINAL)
  Q_PROPERTY(readary::models::FontModel *fontModel READ fontModel CONSTANT FINAL)
  Q_PROPERTY(QStringList themes READ themes CONSTANT FINAL)
  Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY themeChanged FINAL)
  Q_PROPERTY(ReadingBackground readingBackground READ readingBackground WRITE setReadingBackground NOTIFY
                 readingBackgroundChanged FINAL)
  Q_PROPERTY(bool autoOpenBook READ autoOpenBook WRITE setAutoOpenBook NOTIFY autoOpenBookChanged FINAL)
  Q_PROPERTY(QString appVersion READ appVersion CONSTANT FINAL)

public:
  enum class ReadingBackground : std::uint8_t { Genre = 0, CoverBlur, Plain };
  Q_ENUM(ReadingBackground)

  explicit SettingsController(QObject *parent = nullptr);
  ~SettingsController() override;

  models::LanguageModel *languageModel() const;
  models::FontModel *fontModel() const;

  static QStringList themes();
  static QString defaultTheme();

  QString theme() const;
  void setTheme(const QString &theme);

  ReadingBackground readingBackground() const;
  void setReadingBackground(ReadingBackground background);

  bool autoOpenBook() const;
  void setAutoOpenBook(bool enabled);

  static QString appVersion();

  static SettingsController *create(QQmlEngine *engine, QJSEngine *scriptEngine);
  static void setInstance(SettingsController *instance);

signals:
  void themeChanged();
  void readingBackgroundChanged();
  void autoOpenBookChanged();

private:
  static SettingsController *s_instance;

  models::LanguageModel *_languageModel;
  models::FontModel *_fontModel;
  QString _theme;
  ReadingBackground _readingBackground;
  bool _autoOpenBook;
};

} // namespace readary::controllers

#endif // READARY_CONTROLLERS_SETTINGSCONTROLLER_HPP
