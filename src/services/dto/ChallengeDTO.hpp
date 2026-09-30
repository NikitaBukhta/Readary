#ifndef READARY_SERVICES_CHALLENGEDTO_HPP
#define READARY_SERVICES_CHALLENGEDTO_HPP

#include <QDate>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QVariantMap>
#include <QtTypes>

#include <cstdint>

namespace readary::services {

// Values up to AuthorBooks mirror the `metric` column of challenges; the rest
// only ever back a built-in challenge.
enum class ChallengeMetric : std::uint8_t {
  BooksFinished,
  PagesRead,
  MinutesRead,
  DistinctGenres,
  DistinctAuthors,
  ReadingStreak,
  Manual,
  GenreBooks,
  AuthorBooks,
  SameAuthorBooks,
  Languages,
  MorningStreak,
  NightSessions,
  WeekendDays,
  Weekdays,
  CalendarMonths,
  BooksInWindow,
  LongBooks,
  ShortBooks,
  PagesInSession,
  MinutesInSession,
  PagesInDay,
  ClassicBooks,
  NewReleases,
  RatedBooks,
  LibrarySize,
  WishlistSize,
  Comeback,
  OneDayFinish,
  NewYearReading,
  MidnightSession,
  Count,
};

enum class ChallengeCategory : std::uint8_t {
  Milestones,
  Habits,
  Explorer,
  Feats,
  Secret,
  Custom,
  Count,
};

struct CustomChallengeDTO {
  qint64 id = 0;
  QString title;
  QString description;
  QString icon;
  ChallengeMetric metric = ChallengeMetric::BooksFinished;
  int target = 0;
  QString filter;
  QDate startsOn;
  QDate endsOn;
  int progress = 0;
  QDateTime createdAt;

  QString key() const;
  bool isValid() const;

  static bool isCreatable(ChallengeMetric metric);
  static bool needsFilter(ChallengeMetric metric);
  static QString keyOf(qint64 id);
  static CustomChallengeDTO fromMap(const QVariantMap &data);

  friend bool operator==(const CustomChallengeDTO &, const CustomChallengeDTO &) = default;
};

struct ChallengeStateDTO {
  bool pinned = false;
  int seenTiers = 0;

  friend bool operator==(const ChallengeStateDTO &, const ChallengeStateDTO &) = default;
};

} // namespace readary::services

#endif // READARY_SERVICES_CHALLENGEDTO_HPP
