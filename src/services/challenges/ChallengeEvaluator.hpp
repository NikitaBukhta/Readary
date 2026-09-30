#ifndef READARY_SERVICES_CHALLENGEEVALUATOR_HPP
#define READARY_SERVICES_CHALLENGEEVALUATOR_HPP

#include "services/challenges/ChallengeCatalog.hpp"
#include "services/dto/BookDTO.hpp"
#include "services/dto/ChallengeDTO.hpp"
#include "services/dto/ChallengeProgressDTO.hpp"
#include "services/dto/ReadingSessionDTO.hpp"

#include <QDate>
#include <QList>
#include <QString>

namespace readary::services {

// The library and journal digested once per refresh, so thirty-odd
// challenges measure against the same sorted facts instead of re-deriving them.
class ReadingHistory {
public:
  struct FinishedBook {
    BookDTO book;
    QDate startedOn;
    QDate finishedOn;
  };

  ReadingHistory(QList<BookDTO> books, QList<ReadingSessionDTO> sessions);

  const QList<BookDTO> &books() const { return _books; }
  const QList<ReadingSessionDTO> &sessions() const { return _sessions; }
  const QList<FinishedBook> &finished() const { return _finished; }
  const QList<QDate> &readingDays() const { return _readingDays; }

  int currentStreak(QDate today) const;

private:
  QList<BookDTO> _books;
  QList<ReadingSessionDTO> _sessions;
  QList<FinishedBook> _finished;
  QList<QDate> _readingDays;
};

// A running measure: `value` is what the challenge stood at once the event on
// `on` had happened. Values never go down; an invalid `on` is an undated event
// (a book finished without any journal entry, a rating) and sorts first.
struct ChallengeStep {
  QDate on;
  int value = 0;

  friend bool operator==(const ChallengeStep &, const ChallengeStep &) = default;
};

struct ChallengeWindow {
  QDate from;
  QDate to;

  bool contains(QDate day) const;
};

class ChallengeEvaluator {
public:
  static constexpr int kMorningFrom = 5;
  static constexpr int kMorningUntil = 10;
  static constexpr int kNightFrom = 22;
  static constexpr int kNightUntil = 4;

  static QList<ChallengeStep> measure(ChallengeMetric metric, int param, const QString &filter,
                                      const ReadingHistory &history, const ChallengeWindow &window, QDate today);

  static ChallengeProgressDTO evaluate(const ChallengeDefinition &definition, const ReadingHistory &history,
                                       QDate today);
  static ChallengeProgressDTO evaluate(const CustomChallengeDTO &challenge, const ReadingHistory &history, QDate today);
};

} // namespace readary::services

#endif // READARY_SERVICES_CHALLENGEEVALUATOR_HPP
