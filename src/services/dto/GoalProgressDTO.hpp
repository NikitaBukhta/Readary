#ifndef READARY_SERVICES_GOALPROGRESSDTO_HPP
#define READARY_SERVICES_GOALPROGRESSDTO_HPP

#include "services/dto/ReadingGoalDTO.hpp"

#include <QDate>

#include <cstdint>

namespace readary::services {

enum class GoalPace : std::uint8_t {
  Upcoming,
  Behind,
  OnTrack,
  Ahead,
  Done,
  Missed,
};

struct GoalProgressDTO {
  ReadingGoalDTO goal;
  QDate from;
  QDate to;
  int current = 0;
  int expected = 0;
  int daysLeft = 0;
  int perDayNeeded = 0;
  GoalPace pace = GoalPace::OnTrack;

  bool isRunning() const { return pace == GoalPace::Behind || pace == GoalPace::OnTrack || pace == GoalPace::Ahead; }
  bool isArchived() const { return pace == GoalPace::Missed || (pace == GoalPace::Done && daysLeft == 0); }

  friend bool operator==(const GoalProgressDTO &, const GoalProgressDTO &) = default;
};

} // namespace readary::services

#endif // READARY_SERVICES_GOALPROGRESSDTO_HPP
