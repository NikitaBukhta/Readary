#ifndef READARY_CONTROLLERS_GOALSCONTROLLER_HPP
#define READARY_CONTROLLERS_GOALSCONTROLLER_HPP

#include "models/goals/GoalListModel.hpp"
#include "qmltypes/GoalProgressObject.hpp"
#include "services/dto/GoalProgressDTO.hpp"
#include "services/dto/ReadingGoalDTO.hpp"
#include "services/storage/BookTable.hpp"
#include "services/storage/GoalTable.hpp"

#include <QDate>
#include <QJSEngine>
#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <cstdint>
#include <functional>
#include <memory>

namespace readary::controllers {

class GoalsController : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON

  Q_PROPERTY(readary::models::GoalListModel *goals READ goals CONSTANT FINAL)
  Q_PROPERTY(readary::qmltypes::GoalProgressObject featuredGoal READ featuredGoal NOTIFY featuredGoalChanged FINAL)
  Q_PROPERTY(bool hasFeaturedGoal READ hasFeaturedGoal NOTIFY featuredGoalChanged FINAL)

public:
  enum class Metric : std::uint8_t {
    Books = static_cast<std::uint8_t>(services::GoalMetric::Books),
    Pages = static_cast<std::uint8_t>(services::GoalMetric::Pages),
    Minutes = static_cast<std::uint8_t>(services::GoalMetric::Minutes),
    Custom = static_cast<std::uint8_t>(services::GoalMetric::Custom),
  };
  Q_ENUM(Metric)

  enum class Period : std::uint8_t {
    Day = static_cast<std::uint8_t>(services::GoalPeriod::Day),
    Week = static_cast<std::uint8_t>(services::GoalPeriod::Week),
    Month = static_cast<std::uint8_t>(services::GoalPeriod::Month),
    Year = static_cast<std::uint8_t>(services::GoalPeriod::Year),
    Custom = static_cast<std::uint8_t>(services::GoalPeriod::Custom),
  };
  Q_ENUM(Period)

  enum class Pace : std::uint8_t {
    Upcoming = static_cast<std::uint8_t>(services::GoalPace::Upcoming),
    Behind = static_cast<std::uint8_t>(services::GoalPace::Behind),
    OnTrack = static_cast<std::uint8_t>(services::GoalPace::OnTrack),
    Ahead = static_cast<std::uint8_t>(services::GoalPace::Ahead),
    Done = static_cast<std::uint8_t>(services::GoalPace::Done),
    Missed = static_cast<std::uint8_t>(services::GoalPace::Missed),
  };
  Q_ENUM(Pace)

  using Clock = std::function<QDate()>;
  // Returns an index below `count`; injected so tests can tell which goal wins.
  using Picker = std::function<qsizetype(qsizetype count)>;

  GoalsController(std::shared_ptr<services::GoalTable> goalTable, std::shared_ptr<services::BookTable> bookTable,
                  QObject *parent);
  GoalsController(std::shared_ptr<services::GoalTable> goalTable, std::shared_ptr<services::BookTable> bookTable,
                  Clock today, Picker pick, QObject *parent);

  models::GoalListModel *goals() const;
  const qmltypes::GoalProgressObject &featuredGoal() const;
  bool hasFeaturedGoal() const;

  Q_INVOKABLE bool createGoal(int metric, int period, int repeatEvery, int target, const QString &title,
                              const QString &startIso, const QString &endIso, int occurrences);
  Q_INVOKABLE bool deleteGoal(qint64 goalId);
  Q_INVOKABLE bool adjustProgress(qint64 goalId, int delta);
  Q_INVOKABLE void refresh();
  Q_INVOKABLE void shuffleFeaturedGoal();

  static GoalsController *create(QQmlEngine *engine, QJSEngine *scriptEngine);
  static void setInstance(GoalsController *instance);

signals:
  void featuredGoalChanged();

private:
  void updateFeaturedGoal(bool reshuffle);

  static GoalsController *s_instance;

  std::shared_ptr<services::GoalTable> _goalTable;
  std::shared_ptr<services::BookTable> _bookTable;
  Clock _today;
  Picker _pick;
  models::GoalListModel *_goals;
  qmltypes::GoalProgressObject _featuredGoal;
  bool _hasFeaturedGoal{false};
};

} // namespace readary::controllers

#endif // READARY_CONTROLLERS_GOALSCONTROLLER_HPP
