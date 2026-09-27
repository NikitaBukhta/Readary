#include "controllers/GoalsController.hpp"

#include "services/statistics/GoalProgressCalculator.hpp"

#include <QLoggingCategory>
#include <QQmlEngine>
#include <QRandomGenerator>

#include <algorithm>
#include <utility>

namespace {
Q_LOGGING_CATEGORY(lcGoals, "readary.controllers.goals")

bool fitsEnum(int value, int count) { return value >= 0 && value < count; }
} // namespace

namespace readary::controllers {

static_assert(static_cast<int>(GoalsController::Metric::Custom) + 1 == static_cast<int>(services::GoalMetric::Count),
              "GoalsController::Metric must list every services::GoalMetric");
static_assert(static_cast<int>(GoalsController::Period::Day) + 1 == static_cast<int>(services::GoalPeriod::Count),
              "GoalsController::Period must list every services::GoalPeriod");

GoalsController *GoalsController::s_instance = nullptr;

GoalsController::GoalsController(std::shared_ptr<services::GoalTable> goalTable,
                                 std::shared_ptr<services::BookTable> bookTable, QObject *parent)
    : GoalsController{
          std::move(goalTable), std::move(bookTable), &QDate::currentDate,
          [](qsizetype count) { return static_cast<qsizetype>(QRandomGenerator::global()->bounded(count)); }, parent} {}

GoalsController::GoalsController(std::shared_ptr<services::GoalTable> goalTable,
                                 std::shared_ptr<services::BookTable> bookTable, Clock today, Picker pick,
                                 QObject *parent)
    : QObject{parent}, _goalTable{std::move(goalTable)}, _bookTable{std::move(bookTable)}, _today{std::move(today)},
      _pick{std::move(pick)}, _goals{new models::GoalListModel{this}} {}

void GoalsController::setInstance(GoalsController *instance) { s_instance = instance; }

GoalsController *GoalsController::create(QQmlEngine *engine, QJSEngine *scriptEngine) {
  Q_UNUSED(engine)
  Q_UNUSED(scriptEngine)
  Q_ASSERT_X(s_instance, "GoalsController::create", "setInstance() must be called before the QML engine loads");
  QQmlEngine::setObjectOwnership(s_instance, QQmlEngine::CppOwnership);
  return s_instance;
}

models::GoalListModel *GoalsController::goals() const { return _goals; }

const qmltypes::GoalProgressObject &GoalsController::featuredGoal() const { return _featuredGoal; }

bool GoalsController::hasFeaturedGoal() const { return _hasFeaturedGoal; }

bool GoalsController::createGoal(int metric, int period, int repeatEvery, int target, const QString &title,
                                 const QString &startIso, const QString &endIso, int occurrences) {
  if (!fitsEnum(metric, static_cast<int>(services::GoalMetric::Count)) ||
      !fitsEnum(period, static_cast<int>(services::GoalPeriod::Count))) {
    qCWarning(lcGoals) << "Ignoring goal with unknown metric/period:" << metric << period;
    return false;
  }

  services::ReadingGoalDTO goal;
  goal.metric = static_cast<services::GoalMetric>(metric);
  goal.period = static_cast<services::GoalPeriod>(period);
  goal.target = target;
  if (goal.metric == services::GoalMetric::Custom) {
    goal.title = title.trimmed();
  }
  goal.startsOn = QDate::fromString(startIso, Qt::ISODate);
  goal.endsOn = QDate::fromString(endIso, Qt::ISODate);

  if (goal.isRecurring()) {
    goal.repeatEvery = repeatEvery;
    if (startIso.isEmpty()) {
      goal.startsOn = _today();
    }
    if (occurrences > 0 && goal.startsOn.isValid()) {
      goal.endsOn = services::GoalProgressCalculator::occurrence(goal, occurrences - 1).to;
    }
  } else {
    if (goal.startsOn.isValid() && !goal.endsOn.isValid()) {
      goal.endsOn = goal.startsOn;
    }
    if (goal.endsOn < goal.startsOn) {
      std::swap(goal.startsOn, goal.endsOn);
    }
  }

  if (!goal.isValid()) {
    qCWarning(lcGoals) << "Ignoring invalid goal — metric:" << metric << "period:" << period << "every:" << repeatEvery
                       << "target:" << target << "from:" << startIso << "to:" << endIso;
    return false;
  }
  if (_goalTable->addGoal(goal) <= 0) {
    return false;
  }
  refresh();
  return true;
}

bool GoalsController::deleteGoal(qint64 goalId) {
  if (!_goalTable->deleteGoal(goalId)) {
    return false;
  }
  refresh();
  return true;
}

bool GoalsController::adjustProgress(qint64 goalId, int delta) {
  const auto &rows = _goals->goals();
  const auto row = std::ranges::find_if(
      rows, [goalId](const services::GoalProgressDTO &progress) { return progress.goal.id == goalId; });
  if (row == rows.cend() || row->goal.metric != services::GoalMetric::Custom) {
    qCWarning(lcGoals) << "adjustProgress: no hand-counted goal with id:" << goalId;
    return false;
  }

  const int progress = std::max(0, row->goal.progress + delta);
  if (progress == row->goal.progress || !_goalTable->setProgress(goalId, progress)) {
    return false;
  }
  refresh();
  return true;
}

void GoalsController::refresh() {
  const QList<services::BookDTO> books = _bookTable->getAllBooks();
  const QList<services::ReadingSessionDTO> sessions = _bookTable->getAllReadingSessions();
  const QDate today = _today();

  QList<services::GoalProgressDTO> computed;
  for (const services::ReadingGoalDTO &goal : _goalTable->getAllGoals()) {
    if (!goal.isValid()) {
      qCWarning(lcGoals) << "Skipping a stored goal that does not validate, id:" << goal.id;
      continue;
    }
    computed.append(services::GoalProgressCalculator::compute(goal, books, sessions, today));
  }
  _goals->setGoals(std::move(computed));
  updateFeaturedGoal(false);
}

void GoalsController::shuffleFeaturedGoal() { updateFeaturedGoal(true); }

// Only a goal still in progress is featured: a reached one has nothing left to
// nudge the reader towards, and an upcoming one has not begun. The pick stays
// put across refreshes — a +1 or a saved session must not swap the card — and
// is drawn again only when it drops out, or when the main page asks.
void GoalsController::updateFeaturedGoal(bool reshuffle) {
  QList<services::GoalProgressDTO> running;
  for (const services::GoalProgressDTO &row : _goals->goals()) {
    if (row.isRunning()) {
      running.append(row);
    }
  }

  services::GoalProgressDTO featured;
  const bool has = !running.isEmpty();
  if (has) {
    const auto kept = std::ranges::find_if(
        running, [this](const services::GoalProgressDTO &row) { return row.goal.id == _featuredGoal.goal.id; });
    if (!reshuffle && _hasFeaturedGoal && kept != running.cend()) {
      featured = *kept;
    } else {
      featured = running.at(std::clamp<qsizetype>(_pick(running.size()), 0, running.size() - 1));
    }
  }

  if (has == _hasFeaturedGoal && featured == _featuredGoal) {
    return;
  }
  _hasFeaturedGoal = has;
  _featuredGoal = qmltypes::GoalProgressObject{featured};
  qCInfo(lcGoals) << "Featured goal:" << (has ? featured.goal.id : 0) << "of" << running.size() << "running";
  emit featuredGoalChanged();
}

} // namespace readary::controllers
