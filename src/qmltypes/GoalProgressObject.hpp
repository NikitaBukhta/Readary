#ifndef READARY_QMLTYPES_GOALPROGRESSOBJECT_HPP
#define READARY_QMLTYPES_GOALPROGRESSOBJECT_HPP

#include "services/dto/GoalProgressDTO.hpp"

#include <QString>
#include <QtQml/qqmlregistration.h>

#include <algorithm>
#include <utility>

namespace readary::qmltypes {

struct GoalProgressObject : public services::GoalProgressDTO {
  Q_GADGET
  QML_VALUE_TYPE(goalProgressObject)

  Q_PROPERTY(qint64 goalId READ goalId)
  Q_PROPERTY(int metric READ metric)
  Q_PROPERTY(int period READ period)
  Q_PROPERTY(int repeatEvery READ repeatEvery)
  Q_PROPERTY(QString title READ title)
  Q_PROPERTY(int target READ target)
  Q_PROPERTY(int current MEMBER current)
  Q_PROPERTY(int expected MEMBER expected)
  Q_PROPERTY(int daysLeft MEMBER daysLeft)
  Q_PROPERTY(int perDayNeeded MEMBER perDayNeeded)
  Q_PROPERTY(int pace READ paceValue)
  Q_PROPERTY(double ratio READ ratio)
  Q_PROPERTY(QString periodStart READ periodStart)
  Q_PROPERTY(QString periodEnd READ periodEnd)
  Q_PROPERTY(bool archived READ isArchived)
  Q_PROPERTY(bool manual READ isManual)

public:
  GoalProgressObject() = default;
  explicit GoalProgressObject(const services::GoalProgressDTO &base) : services::GoalProgressDTO{base} {}
  explicit GoalProgressObject(services::GoalProgressDTO &&base) noexcept : services::GoalProgressDTO{std::move(base)} {}

  qint64 goalId() const { return goal.id; }
  int metric() const { return static_cast<int>(goal.metric); }
  int period() const { return static_cast<int>(goal.period); }
  int repeatEvery() const { return goal.repeatEvery; }
  QString title() const { return goal.title; }
  int target() const { return goal.target; }
  int paceValue() const { return static_cast<int>(pace); }
  double ratio() const { return goal.target > 0 ? std::min(1.0, static_cast<double>(current) / goal.target) : 0.0; }
  QString periodStart() const { return from.toString(Qt::ISODate); }
  QString periodEnd() const { return to.toString(Qt::ISODate); }
  bool isManual() const { return goal.metric == services::GoalMetric::Custom; }
};

} // namespace readary::qmltypes

#endif // READARY_QMLTYPES_GOALPROGRESSOBJECT_HPP
