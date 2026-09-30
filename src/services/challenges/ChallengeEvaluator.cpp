#include "services/challenges/ChallengeEvaluator.hpp"

#include "services/dto/BookStatus.hpp"

#include <QHash>
#include <QSet>

#include <algorithm>
#include <utility>

namespace readary::services {

namespace {

constexpr int g_secondsPerMinute = 60;

using FinishedBook = ReadingHistory::FinishedBook;

QString normalized(const QString &text) { return text.trimmed().toCaseFolded(); }

QDate dayOf(const ReadingSessionDTO &session) { return session.startedAt.date(); }

int hourOf(const ReadingSessionDTO &session) { return session.startedAt.time().hour(); }

template <typename Keep>
QList<ChallengeStep> countFinished(const ReadingHistory &history, const ChallengeWindow &window, Keep keep) {
  QList<ChallengeStep> steps;
  int count = 0;
  for (const FinishedBook &finished : history.finished()) {
    if (window.contains(finished.finishedOn) && keep(finished)) {
      steps.append({.on = finished.finishedOn, .value = ++count});
    }
  }
  return steps;
}

template <typename Keys>
QList<ChallengeStep> distinctFinished(const ReadingHistory &history, const ChallengeWindow &window, Keys keysOf) {
  QList<ChallengeStep> steps;
  QSet<QString> seen;
  for (const FinishedBook &finished : history.finished()) {
    if (!window.contains(finished.finishedOn)) {
      continue;
    }
    const qsizetype before = seen.size();
    for (const QString &key : keysOf(finished.book)) {
      const QString folded = normalized(key);
      if (!folded.isEmpty()) {
        seen.insert(folded);
      }
    }
    if (seen.size() > before) {
      steps.append({.on = finished.finishedOn, .value = static_cast<int>(seen.size())});
    }
  }
  return steps;
}

QList<ChallengeStep> sameAuthor(const ReadingHistory &history, const ChallengeWindow &window) {
  QList<ChallengeStep> steps;
  QHash<QString, int> perAuthor;
  int best = 0;
  for (const FinishedBook &finished : history.finished()) {
    const QString author = normalized(finished.book.authorName);
    if (author.isEmpty() || !window.contains(finished.finishedOn)) {
      continue;
    }
    auto known = perAuthor.find(author);
    if (known == perAuthor.end()) {
      known = perAuthor.insert(author, 0);
    }
    const int count = ++*known;
    if (count > best) {
      best = count;
      steps.append({.on = finished.finishedOn, .value = best});
    }
  }
  return steps;
}

QList<ChallengeStep> booksWithinDays(const ReadingHistory &history, const ChallengeWindow &window, int days) {
  QList<QDate> dates;
  for (const FinishedBook &finished : history.finished()) {
    if (finished.finishedOn.isValid() && window.contains(finished.finishedOn)) {
      dates.append(finished.finishedOn);
    }
  }
  QList<ChallengeStep> steps;
  int best = 0;
  qsizetype first = 0;
  for (qsizetype last = 0; last < dates.size(); ++last) {
    while (dates.at(first).daysTo(dates.at(last)) >= days) {
      ++first;
    }
    const int inside = static_cast<int>(last - first + 1);
    if (inside > best) {
      best = inside;
      steps.append({.on = dates.at(last), .value = best});
    }
  }
  return steps;
}

template <typename Weight>
QList<ChallengeStep> sumSessions(const ReadingHistory &history, const ChallengeWindow &window, int divisor,
                                 Weight weightOf) {
  QList<ChallengeStep> steps;
  qint64 total = 0;
  int shown = 0;
  for (const ReadingSessionDTO &session : history.sessions()) {
    if (!window.contains(dayOf(session))) {
      continue;
    }
    total += weightOf(session);
    const int value = static_cast<int>(total / divisor);
    if (value > shown) {
      shown = value;
      steps.append({.on = dayOf(session), .value = value});
    }
  }
  return steps;
}

template <typename Value>
QList<ChallengeStep> bestSession(const ReadingHistory &history, const ChallengeWindow &window, Value valueOf) {
  QList<ChallengeStep> steps;
  int best = 0;
  for (const ReadingSessionDTO &session : history.sessions()) {
    const int value = valueOf(session);
    if (value > best && window.contains(dayOf(session))) {
      best = value;
      steps.append({.on = dayOf(session), .value = best});
    }
  }
  return steps;
}

template <typename Keep>
QList<ChallengeStep> countSessions(const ReadingHistory &history, const ChallengeWindow &window, Keep keep) {
  QList<ChallengeStep> steps;
  int count = 0;
  for (const ReadingSessionDTO &session : history.sessions()) {
    if (window.contains(dayOf(session)) && keep(session)) {
      steps.append({.on = dayOf(session), .value = ++count});
    }
  }
  return steps;
}

QList<ChallengeStep> bestDay(const ReadingHistory &history, const ChallengeWindow &window) {
  QList<ChallengeStep> steps;
  QDate day;
  int pages = 0;
  int best = 0;
  for (const ReadingSessionDTO &session : history.sessions()) {
    if (!window.contains(dayOf(session))) {
      continue;
    }
    if (dayOf(session) != day) {
      day = dayOf(session);
      pages = 0;
    }
    pages += session.pagesRead();
    if (pages > best) {
      best = pages;
      steps.append({.on = day, .value = best});
    }
  }
  return steps;
}

template <typename Keep>
QList<QDate> daysWith(const ReadingHistory &history, const ChallengeWindow &window, Keep keep) {
  QList<QDate> days;
  for (const ReadingSessionDTO &session : history.sessions()) {
    const QDate day = dayOf(session);
    if (day.isValid() && window.contains(day) && keep(session) && (days.isEmpty() || days.last() != day)) {
      days.append(day);
    }
  }
  return days;
}

QList<QDate> readingDaysIn(const ReadingHistory &history, const ChallengeWindow &window) {
  QList<QDate> days;
  for (const QDate &day : history.readingDays()) {
    if (window.contains(day)) {
      days.append(day);
    }
  }
  return days;
}

QList<ChallengeStep> bestStreak(const QList<QDate> &days) {
  QList<ChallengeStep> steps;
  int run = 0;
  int best = 0;
  for (qsizetype i = 0; i < days.size(); ++i) {
    run = (i > 0 && days.at(i - 1).daysTo(days.at(i)) == 1) ? run + 1 : 1;
    if (run > best) {
      best = run;
      steps.append({.on = days.at(i), .value = best});
    }
  }
  return steps;
}

template <typename Keep> QList<ChallengeStep> countDays(const QList<QDate> &days, Keep keep) {
  QList<ChallengeStep> steps;
  int count = 0;
  for (const QDate &day : days) {
    if (keep(day)) {
      steps.append({.on = day, .value = ++count});
    }
  }
  return steps;
}

template <typename Key> QList<ChallengeStep> distinctDays(const QList<QDate> &days, Key keyOf) {
  QList<ChallengeStep> steps;
  QSet<int> seen;
  for (const QDate &day : days) {
    const qsizetype before = seen.size();
    seen.insert(keyOf(day));
    if (seen.size() > before) {
      steps.append({.on = day, .value = static_cast<int>(seen.size())});
    }
  }
  return steps;
}

QList<ChallengeStep> comebacks(const QList<QDate> &days, int gapDays) {
  QList<ChallengeStep> steps;
  int count = 0;
  for (qsizetype i = 1; i < days.size(); ++i) {
    if (days.at(i - 1).daysTo(days.at(i)) - 1 >= gapDays) {
      steps.append({.on = days.at(i), .value = ++count});
    }
  }
  return steps;
}

template <typename Keep> QList<ChallengeStep> countUndated(const QList<BookDTO> &books, Keep keep) {
  QList<ChallengeStep> steps;
  int count = 0;
  for (const BookDTO &book : books) {
    if (keep(book)) {
      steps.append({.on = {}, .value = ++count});
    }
  }
  return steps;
}

QList<ChallengeStep> midnightSessions(const ReadingHistory &history, const ChallengeWindow &window) {
  QList<ChallengeStep> steps;
  int count = 0;
  for (const ReadingSessionDTO &session : history.sessions()) {
    const QDate ended = session.endedAt.date();
    if (window.contains(dayOf(session)) && ended.isValid() && ended > dayOf(session)) {
      steps.append({.on = ended, .value = ++count});
    }
  }
  return steps;
}

QList<ChallengeStep> measureBooks(ChallengeMetric metric, int param, const QString &filter,
                                  const ReadingHistory &history, const ChallengeWindow &window, QDate today) {
  const QString wanted = normalized(filter);
  switch (metric) {
  case ChallengeMetric::GenreBooks:
    return countFinished(history, window, [&wanted](const FinishedBook &finished) {
      return std::ranges::any_of(finished.book.genres,
                                 [&wanted](const QString &genre) { return normalized(genre) == wanted; });
    });
  case ChallengeMetric::AuthorBooks:
    return countFinished(history, window, [&wanted](const FinishedBook &finished) {
      return normalized(finished.book.authorName) == wanted;
    });
  case ChallengeMetric::LongBooks:
    return countFinished(history, window,
                         [param](const FinishedBook &finished) { return finished.book.totalPages >= param; });
  case ChallengeMetric::ShortBooks:
    return countFinished(history, window, [param](const FinishedBook &finished) {
      return finished.book.totalPages > 0 && finished.book.totalPages < param;
    });
  case ChallengeMetric::ClassicBooks:
    return countFinished(history, window, [param](const FinishedBook &finished) {
      return finished.book.year > 0 && finished.book.year < param;
    });
  case ChallengeMetric::NewReleases:
    return countFinished(history, window, [&today](const FinishedBook &finished) {
      const int year = finished.finishedOn.isValid() ? finished.finishedOn.year() : today.year();
      return finished.book.year >= year - 1;
    });
  case ChallengeMetric::OneDayFinish:
    return countFinished(history, window, [](const FinishedBook &finished) {
      return finished.startedOn.isValid() && finished.startedOn == finished.finishedOn;
    });
  default:
    return countFinished(history, window, [](const FinishedBook &) { return true; });
  }
}

QList<ChallengeStep> measureSessions(ChallengeMetric metric, int param, const ReadingHistory &history,
                                     const ChallengeWindow &window) {
  switch (metric) {
  case ChallengeMetric::PagesRead:
    return sumSessions(history, window, 1, [](const ReadingSessionDTO &session) { return session.pagesRead(); });
  case ChallengeMetric::MinutesRead:
    return sumSessions(history, window, g_secondsPerMinute,
                       [](const ReadingSessionDTO &session) { return session.durationSeconds(); });
  case ChallengeMetric::PagesInSession:
    return bestSession(history, window, [](const ReadingSessionDTO &session) { return session.pagesRead(); });
  case ChallengeMetric::MinutesInSession:
    return bestSession(history, window,
                       [](const ReadingSessionDTO &session) { return session.durationSeconds() / g_secondsPerMinute; });
  case ChallengeMetric::PagesInDay:
    return bestDay(history, window);
  case ChallengeMetric::NightSessions:
    return countSessions(history, window, [](const ReadingSessionDTO &session) {
      const int hour = hourOf(session);
      return hour >= ChallengeEvaluator::kNightFrom || hour < ChallengeEvaluator::kNightUntil;
    });
  case ChallengeMetric::MorningStreak:
    return bestStreak(daysWith(history, window, [](const ReadingSessionDTO &session) {
      const int hour = hourOf(session);
      return hour >= ChallengeEvaluator::kMorningFrom && hour < ChallengeEvaluator::kMorningUntil;
    }));
  case ChallengeMetric::MidnightSession:
    return midnightSessions(history, window);
  default:
    break;
  }

  const QList<QDate> days = readingDaysIn(history, window);
  switch (metric) {
  case ChallengeMetric::WeekendDays:
    return countDays(days, [](QDate day) { return day.dayOfWeek() >= Qt::Saturday; });
  case ChallengeMetric::Weekdays:
    return distinctDays(days, [](QDate day) { return day.dayOfWeek(); });
  case ChallengeMetric::CalendarMonths:
    return distinctDays(days, [](QDate day) { return day.month(); });
  case ChallengeMetric::NewYearReading:
    return countDays(days, [](QDate day) { return day.month() == 1 && day.day() == 1; });
  case ChallengeMetric::Comeback:
    return comebacks(days, param);
  default:
    return bestStreak(days);
  }
}

void applyTiers(ChallengeProgressDTO &progress, const QList<ChallengeStep> &steps) {
  progress.current = steps.isEmpty() ? 0 : steps.last().value;
  for (const int tier : std::as_const(progress.tiers)) {
    const auto reached = std::ranges::find_if(steps, [tier](const ChallengeStep &step) { return step.value >= tier; });
    if (reached == steps.cend()) {
      break;
    }
    progress.tierDates.append(reached->on);
    ++progress.tiersAchieved;
  }

  progress.points = 0;
  for (int i = 0; i < progress.tiersAchieved; ++i) {
    progress.points += progress.pointsFor(i);
  }
  progress.nextPoints = progress.isCompleted() ? 0 : progress.pointsFor(progress.tiersAchieved);
}

} // namespace

ReadingHistory::ReadingHistory(QList<BookDTO> books, QList<ReadingSessionDTO> sessions)
    : _books{std::move(books)}, _sessions{std::move(sessions)} {
  _sessions.removeIf([](const ReadingSessionDTO &session) { return !session.startedAt.isValid(); });
  std::ranges::sort(_sessions,
                    [](const ReadingSessionDTO &lhs, const ReadingSessionDTO &rhs) { return lhs.startedBefore(rhs); });

  QHash<qint64, QPair<QDate, QDate>> spanByBook;
  for (const ReadingSessionDTO &session : std::as_const(_sessions)) {
    const QDate day = dayOf(session);
    auto span = spanByBook.find(session.bookIsbn);
    if (span == spanByBook.end()) {
      spanByBook.insert(session.bookIsbn, {day, day});
    } else {
      span->second = day;
    }
    if (_readingDays.isEmpty() || _readingDays.last() != day) {
      _readingDays.append(day);
    }
  }

  for (const BookDTO &book : std::as_const(_books)) {
    if (book.status != BookStatus::Finished) {
      continue;
    }
    const auto span = spanByBook.constFind(book.isbn);
    const bool dated = span != spanByBook.cend();
    _finished.append(
        {.book = book, .startedOn = dated ? span->first : QDate{}, .finishedOn = dated ? span->second : QDate{}});
  }
  std::ranges::stable_sort(_finished, [](const FinishedBook &lhs, const FinishedBook &rhs) {
    if (lhs.finishedOn != rhs.finishedOn) {
      return !lhs.finishedOn.isValid() || (rhs.finishedOn.isValid() && lhs.finishedOn < rhs.finishedOn);
    }
    return lhs.book.isbn < rhs.book.isbn;
  });
}

int ReadingHistory::currentStreak(QDate today) const {
  if (_readingDays.isEmpty() || _readingDays.last().daysTo(today) > 1) {
    return 0;
  }
  int streak = 1;
  for (qsizetype i = _readingDays.size() - 1; i > 0; --i) {
    if (_readingDays.at(i - 1).daysTo(_readingDays.at(i)) != 1) {
      break;
    }
    ++streak;
  }
  return streak;
}

bool ChallengeWindow::contains(QDate day) const {
  if (!from.isValid() && !to.isValid()) {
    return true;
  }
  return day.isValid() && (!from.isValid() || day >= from) && (!to.isValid() || day <= to);
}

QList<ChallengeStep> ChallengeEvaluator::measure(ChallengeMetric metric, int param, const QString &filter,
                                                 const ReadingHistory &history, const ChallengeWindow &window,
                                                 QDate today) {
  switch (metric) {
  case ChallengeMetric::BooksFinished:
  case ChallengeMetric::GenreBooks:
  case ChallengeMetric::AuthorBooks:
  case ChallengeMetric::LongBooks:
  case ChallengeMetric::ShortBooks:
  case ChallengeMetric::ClassicBooks:
  case ChallengeMetric::NewReleases:
  case ChallengeMetric::OneDayFinish:
    return measureBooks(metric, param, filter, history, window, today);
  case ChallengeMetric::DistinctGenres:
    return distinctFinished(history, window, [](const BookDTO &book) { return book.genres; });
  case ChallengeMetric::DistinctAuthors:
    return distinctFinished(history, window, [](const BookDTO &book) { return QStringList{book.authorName}; });
  case ChallengeMetric::Languages:
    return distinctFinished(history, window, [](const BookDTO &book) { return QStringList{book.language}; });
  case ChallengeMetric::SameAuthorBooks:
    return sameAuthor(history, window);
  case ChallengeMetric::BooksInWindow:
    return booksWithinDays(history, window, std::max(1, param));
  case ChallengeMetric::RatedBooks:
    return countUndated(history.books(),
                        [param](const BookDTO &book) { return book.userRating > 0 && book.userRating >= param; });
  case ChallengeMetric::LibrarySize:
    return countUndated(history.books(), [](const BookDTO &) { return true; });
  case ChallengeMetric::WishlistSize:
    return countUndated(history.books(), [](const BookDTO &book) { return book.inWishList; });
  case ChallengeMetric::Manual:
  case ChallengeMetric::Count:
    return {};
  default:
    return measureSessions(metric, param, history, window);
  }
}

ChallengeProgressDTO ChallengeEvaluator::evaluate(const ChallengeDefinition &definition, const ReadingHistory &history,
                                                  QDate today) {
  ChallengeProgressDTO progress{.key = definition.key,
                                .category = definition.category,
                                .metric = definition.metric,
                                .param = definition.param,
                                .icon = definition.icon,
                                .secret = definition.secret,
                                .tiers = definition.tiers,
                                .basePoints = definition.basePoints};
  applyTiers(progress, measure(definition.metric, definition.param, {}, history, {}, today));
  return progress;
}

ChallengeProgressDTO ChallengeEvaluator::evaluate(const CustomChallengeDTO &challenge, const ReadingHistory &history,
                                                  QDate today) {
  ChallengeProgressDTO progress{.key = challenge.key(),
                                .customId = challenge.id,
                                .category = ChallengeCategory::Custom,
                                .metric = challenge.metric,
                                .filter = challenge.filter,
                                .title = challenge.title,
                                .description = challenge.description,
                                .icon = challenge.icon,
                                .tiers = {challenge.target},
                                .basePoints = ChallengeCatalog::kCustomPoints,
                                .startsOn = challenge.startsOn,
                                .endsOn = challenge.endsOn};

  QList<ChallengeStep> steps;
  if (challenge.metric == ChallengeMetric::Manual) {
    if (challenge.progress > 0) {
      steps.append({.on = {}, .value = challenge.progress});
    }
  } else {
    steps = measure(challenge.metric, 0, challenge.filter, history,
                    {.from = challenge.startsOn, .to = challenge.endsOn}, today);
  }
  applyTiers(progress, steps);

  if (challenge.endsOn.isValid()) {
    progress.daysLeft = std::max(0, static_cast<int>(today.daysTo(challenge.endsOn)) + 1);
    progress.expired = !progress.isCompleted() && today > challenge.endsOn;
  }
  return progress;
}

} // namespace readary::services
