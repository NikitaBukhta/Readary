#ifndef READARY_CONTROLLERS_CHALLENGESCONTROLLER_HPP
#define READARY_CONTROLLERS_CHALLENGESCONTROLLER_HPP

#include "models/challenges/ChallengeFilterProxyModel.hpp"
#include "models/challenges/ChallengeListModel.hpp"
#include "qmltypes/ChallengeProgressObject.hpp"
#include "services/dto/ChallengeDTO.hpp"
#include "services/dto/ChallengeProgressDTO.hpp"
#include "services/storage/BookTable.hpp"
#include "services/storage/ChallengeTable.hpp"

#include <QDate>
#include <QHash>
#include <QJSEngine>
#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include <cstdint>
#include <functional>
#include <memory>

namespace readary::controllers {

class ChallengesController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON

  Q_PROPERTY(readary::models::ChallengeFilterProxyModel *challenges READ challenges CONSTANT FINAL)
  Q_PROPERTY(int source READ source WRITE setSource NOTIFY sourceChanged FINAL)
  Q_PROPERTY(int category READ category WRITE setCategory NOTIFY categoryChanged FINAL)

  Q_PROPERTY(int xp READ xp NOTIFY summaryChanged FINAL)
  Q_PROPERTY(int level READ level NOTIFY summaryChanged FINAL)
  Q_PROPERTY(int levelFloorXp READ levelFloorXp NOTIFY summaryChanged FINAL)
  Q_PROPERTY(int nextLevelXp READ nextLevelXp NOTIFY summaryChanged FINAL)
  Q_PROPERTY(int unlockedTiers READ unlockedTiers NOTIFY summaryChanged FINAL)
  Q_PROPERTY(int totalTiers READ totalTiers NOTIFY summaryChanged FINAL)
  Q_PROPERTY(int completedCount READ completedCount NOTIFY summaryChanged FINAL)
  Q_PROPERTY(int totalCount READ totalCount NOTIFY summaryChanged FINAL)
  Q_PROPERTY(int customCount READ customCount NOTIFY summaryChanged FINAL)
  Q_PROPERTY(int newCount READ newCount NOTIFY summaryChanged FINAL)
  Q_PROPERTY(int currentStreak READ currentStreak NOTIFY summaryChanged FINAL)
  Q_PROPERTY(int customPoints READ customPoints CONSTANT FINAL)

  Q_PROPERTY(QStringList genreSuggestions READ genreSuggestions NOTIFY suggestionsChanged FINAL)
  Q_PROPERTY(QStringList authorSuggestions READ authorSuggestions NOTIFY suggestionsChanged FINAL)

public:
  enum class Source : std::uint8_t {
    All = static_cast<std::uint8_t>(models::ChallengeFilterProxyModel::Source::All),
    BuiltIn = static_cast<std::uint8_t>(models::ChallengeFilterProxyModel::Source::BuiltIn),
    Mine = static_cast<std::uint8_t>(models::ChallengeFilterProxyModel::Source::Mine),
  };
  Q_ENUM(Source)

  enum class Category : std::int8_t {
    AnyCategory = models::ChallengeFilterProxyModel::kAnyCategory,
    Milestones = static_cast<std::int8_t>(services::ChallengeCategory::Milestones),
    Habits = static_cast<std::int8_t>(services::ChallengeCategory::Habits),
    Explorer = static_cast<std::int8_t>(services::ChallengeCategory::Explorer),
    Feats = static_cast<std::int8_t>(services::ChallengeCategory::Feats),
    Secret = static_cast<std::int8_t>(services::ChallengeCategory::Secret),
    Custom = static_cast<std::int8_t>(services::ChallengeCategory::Custom),
  };
  Q_ENUM(Category)

  enum class Section : std::uint8_t {
    Active = static_cast<std::uint8_t>(services::ChallengeSection::Active),
    Completed = static_cast<std::uint8_t>(services::ChallengeSection::Completed),
    Expired = static_cast<std::uint8_t>(services::ChallengeSection::Expired),
  };
  Q_ENUM(Section)

  enum class Metric : std::uint8_t {
    BooksFinished = static_cast<std::uint8_t>(services::ChallengeMetric::BooksFinished),
    PagesRead = static_cast<std::uint8_t>(services::ChallengeMetric::PagesRead),
    MinutesRead = static_cast<std::uint8_t>(services::ChallengeMetric::MinutesRead),
    DistinctGenres = static_cast<std::uint8_t>(services::ChallengeMetric::DistinctGenres),
    DistinctAuthors = static_cast<std::uint8_t>(services::ChallengeMetric::DistinctAuthors),
    ReadingStreak = static_cast<std::uint8_t>(services::ChallengeMetric::ReadingStreak),
    Manual = static_cast<std::uint8_t>(services::ChallengeMetric::Manual),
    GenreBooks = static_cast<std::uint8_t>(services::ChallengeMetric::GenreBooks),
    AuthorBooks = static_cast<std::uint8_t>(services::ChallengeMetric::AuthorBooks),
    SameAuthorBooks = static_cast<std::uint8_t>(services::ChallengeMetric::SameAuthorBooks),
    Languages = static_cast<std::uint8_t>(services::ChallengeMetric::Languages),
    MorningStreak = static_cast<std::uint8_t>(services::ChallengeMetric::MorningStreak),
    NightSessions = static_cast<std::uint8_t>(services::ChallengeMetric::NightSessions),
    WeekendDays = static_cast<std::uint8_t>(services::ChallengeMetric::WeekendDays),
    Weekdays = static_cast<std::uint8_t>(services::ChallengeMetric::Weekdays),
    CalendarMonths = static_cast<std::uint8_t>(services::ChallengeMetric::CalendarMonths),
    BooksInWindow = static_cast<std::uint8_t>(services::ChallengeMetric::BooksInWindow),
    LongBooks = static_cast<std::uint8_t>(services::ChallengeMetric::LongBooks),
    ShortBooks = static_cast<std::uint8_t>(services::ChallengeMetric::ShortBooks),
    PagesInSession = static_cast<std::uint8_t>(services::ChallengeMetric::PagesInSession),
    MinutesInSession = static_cast<std::uint8_t>(services::ChallengeMetric::MinutesInSession),
    PagesInDay = static_cast<std::uint8_t>(services::ChallengeMetric::PagesInDay),
    ClassicBooks = static_cast<std::uint8_t>(services::ChallengeMetric::ClassicBooks),
    NewReleases = static_cast<std::uint8_t>(services::ChallengeMetric::NewReleases),
    RatedBooks = static_cast<std::uint8_t>(services::ChallengeMetric::RatedBooks),
    LibrarySize = static_cast<std::uint8_t>(services::ChallengeMetric::LibrarySize),
    WishlistSize = static_cast<std::uint8_t>(services::ChallengeMetric::WishlistSize),
    Comeback = static_cast<std::uint8_t>(services::ChallengeMetric::Comeback),
    OneDayFinish = static_cast<std::uint8_t>(services::ChallengeMetric::OneDayFinish),
    NewYearReading = static_cast<std::uint8_t>(services::ChallengeMetric::NewYearReading),
    MidnightSession = static_cast<std::uint8_t>(services::ChallengeMetric::MidnightSession),
  };
  Q_ENUM(Metric)

  using Clock = std::function<QDate()>;

  ChallengesController(std::shared_ptr<services::ChallengeTable> challengeTable,
                       std::shared_ptr<services::BookTable> bookTable, QObject *parent);
  ChallengesController(std::shared_ptr<services::ChallengeTable> challengeTable,
                       std::shared_ptr<services::BookTable> bookTable, Clock today, QObject *parent);

  models::ChallengeFilterProxyModel *challenges() const;
  models::ChallengeListModel *allChallenges() const;

  int source() const;
  void setSource(int source);
  int category() const;
  void setCategory(int category);

  int xp() const;
  int level() const;
  int levelFloorXp() const;
  int nextLevelXp() const;
  int unlockedTiers() const;
  int totalTiers() const;
  int completedCount() const;
  int totalCount() const;
  int customCount() const;
  int newCount() const;
  int currentStreak() const;
  static int customPoints();

  QStringList genreSuggestions() const;
  QStringList authorSuggestions() const;

  Q_INVOKABLE bool createChallenge(const QString &title, const QString &description, const QString &icon, int metric,
                                   int target, const QString &filter, const QString &endIso);
  Q_INVOKABLE bool deleteChallenge(qint64 challengeId);
  Q_INVOKABLE bool adjustProgress(qint64 challengeId, int delta);
  Q_INVOKABLE bool setPinned(const QString &key, bool pinned);
  Q_INVOKABLE void markSeen(const QString &key);
  Q_INVOKABLE void markAllSeen();
  Q_INVOKABLE readary::qmltypes::ChallengeProgressObject details(const QString &key) const;
  Q_INVOKABLE void refresh();

  static ChallengesController *create(QQmlEngine *engine, QJSEngine *scriptEngine);
  static void setInstance(ChallengesController *instance);

signals:
  void sourceChanged();
  void categoryChanged();
  void summaryChanged();
  void suggestionsChanged();
  // A tier landed while the app was running. `title` / `icon` are only set for
  // a challenge of the reader's own; a built-in one is named from its key.
  void challengeUnlocked(const QString &key, int tier, const QString &title, const QString &icon);

private:
  struct Summary {
    int xp = 0;
    int level = 1;
    int levelFloorXp = 0;
    int nextLevelXp = 0;
    int unlockedTiers = 0;
    int totalTiers = 0;
    int completedCount = 0;
    int totalCount = 0;
    int customCount = 0;
    int newCount = 0;
    int currentStreak = 0;

    friend bool operator==(const Summary &, const Summary &) = default;
  };

  void announceUnlocks(const QList<services::ChallengeProgressDTO> &rows);
  void updateSummary(const QList<services::ChallengeProgressDTO> &rows, int currentStreak);
  void updateSuggestions(const QList<services::BookDTO> &books);

  static ChallengesController *s_instance;

  std::shared_ptr<services::ChallengeTable> _challengeTable;
  std::shared_ptr<services::BookTable> _bookTable;
  Clock _today;
  models::ChallengeListModel *_model;
  models::ChallengeFilterProxyModel *_proxy;
  Summary _summary;
  QStringList _genreSuggestions;
  QStringList _authorSuggestions;
  QHash<QString, int> _achieved;
  bool _primed = false;
};

} // namespace readary::controllers

#endif // READARY_CONTROLLERS_CHALLENGESCONTROLLER_HPP
