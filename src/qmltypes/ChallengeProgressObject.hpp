#ifndef READARY_QMLTYPES_CHALLENGEPROGRESSOBJECT_HPP
#define READARY_QMLTYPES_CHALLENGEPROGRESSOBJECT_HPP

#include "services/dto/ChallengeProgressDTO.hpp"

#include <QString>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include <utility>

namespace readary::qmltypes {

struct ChallengeProgressObject : public services::ChallengeProgressDTO {
  Q_GADGET
  QML_VALUE_TYPE(challengeProgressObject)

  Q_PROPERTY(bool valid READ isValid)
  Q_PROPERTY(QString key MEMBER key)
  Q_PROPERTY(qint64 customId MEMBER customId)
  Q_PROPERTY(bool custom READ isCustom)
  Q_PROPERTY(int category READ categoryValue)
  Q_PROPERTY(int metric READ metricValue)
  Q_PROPERTY(int param MEMBER param)
  Q_PROPERTY(QString filter MEMBER filter)
  Q_PROPERTY(QString title MEMBER title)
  Q_PROPERTY(QString description MEMBER description)
  Q_PROPERTY(QString icon MEMBER icon)
  Q_PROPERTY(bool secret MEMBER secret)
  Q_PROPERTY(bool hidden READ isHidden)
  Q_PROPERTY(QList<int> tiers MEMBER tiers)
  // Empty for a tier reached by an undated event (a rating, a book finished
  // with no journal entry); QDate would cross as an invalid Date instead.
  Q_PROPERTY(QStringList tierDates READ tierDatesIso)
  Q_PROPERTY(int tiersAchieved MEMBER tiersAchieved)
  Q_PROPERTY(int current MEMBER current)
  Q_PROPERTY(int target READ target)
  Q_PROPERTY(double ratio READ ratio)
  Q_PROPERTY(int basePoints MEMBER basePoints)
  Q_PROPERTY(int points MEMBER points)
  Q_PROPERTY(int nextPoints MEMBER nextPoints)
  Q_PROPERTY(bool completed READ isCompleted)
  Q_PROPERTY(QString startsOn READ startsOnIso)
  Q_PROPERTY(QString endsOn READ endsOnIso)
  Q_PROPERTY(int daysLeft MEMBER daysLeft)
  Q_PROPERTY(bool expired MEMBER expired)
  Q_PROPERTY(bool pinned MEMBER pinned)
  Q_PROPERTY(bool isNew READ isNew)

public:
  ChallengeProgressObject() = default;
  explicit ChallengeProgressObject(const services::ChallengeProgressDTO &base) : services::ChallengeProgressDTO{base} {}
  explicit ChallengeProgressObject(services::ChallengeProgressDTO &&base) noexcept
      : services::ChallengeProgressDTO{std::move(base)} {}

  bool isValid() const { return !key.isEmpty(); }
  int categoryValue() const { return static_cast<int>(category); }
  int metricValue() const { return static_cast<int>(metric); }
  QString startsOnIso() const { return startsOn.isValid() ? startsOn.toString(Qt::ISODate) : QString{}; }
  QString endsOnIso() const { return endsOn.isValid() ? endsOn.toString(Qt::ISODate) : QString{}; }

  QStringList tierDatesIso() const {
    QStringList dates;
    dates.reserve(tierDates.size());
    for (const QDate &date : tierDates) {
      dates.append(date.isValid() ? date.toString(Qt::ISODate) : QString{});
    }
    return dates;
  }
};

} // namespace readary::qmltypes

#endif // READARY_QMLTYPES_CHALLENGEPROGRESSOBJECT_HPP
