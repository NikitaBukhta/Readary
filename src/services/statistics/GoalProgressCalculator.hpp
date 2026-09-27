#ifndef READARY_SERVICES_GOALPROGRESSCALCULATOR_HPP
#define READARY_SERVICES_GOALPROGRESSCALCULATOR_HPP

#include "services/dto/BookDTO.hpp"
#include "services/dto/GoalProgressDTO.hpp"
#include "services/dto/ReadingGoalDTO.hpp"
#include "services/dto/ReadingSessionDTO.hpp"
#include "services/dto/StatisticsRange.hpp"

#include <QDate>
#include <QList>

namespace readary::services {

class GoalProgressCalculator {
public:
  static StatisticsRange occurrence(const ReadingGoalDTO &goal, int index);
  static StatisticsRange rangeOf(const ReadingGoalDTO &goal, QDate today);
  static GoalProgressDTO compute(const ReadingGoalDTO &goal, const QList<BookDTO> &books,
                                 const QList<ReadingSessionDTO> &sessions, QDate today);
};

} // namespace readary::services

#endif // READARY_SERVICES_GOALPROGRESSCALCULATOR_HPP
