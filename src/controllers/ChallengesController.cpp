#include "controllers/ChallengesController.hpp"

#include "services/challenges/ChallengeCatalog.hpp"
#include "services/challenges/ChallengeEvaluator.hpp"

#include <QLoggingCategory>
#include <QQmlEngine>

#include <algorithm>
#include <utility>

namespace {
Q_LOGGING_CATEGORY(lcChallenges, "readary.controllers.challenges")

constexpr qsizetype g_suggestionCount = 12;

// Most frequent first, ties alphabetical; spelled the way the library first
// spelled them, matched case-insensitively.
QStringList mostCommon(const QStringList &values) {
  QHash<QString, std::pair<QString, int>> counts;
  for (const QString &value : values) {
    const QString trimmed = value.trimmed();
    if (trimmed.isEmpty()) {
      continue;
    }
    auto entry = counts.find(trimmed.toCaseFolded());
    if (entry == counts.end()) {
      entry = counts.insert(trimmed.toCaseFolded(), {trimmed, 0});
    }
    ++entry->second;
  }

  QList<std::pair<QString, int>> ranked = counts.values();
  std::ranges::sort(ranked, [](const auto &lhs, const auto &rhs) {
    if (lhs.second != rhs.second) {
      return lhs.second > rhs.second;
    }
    return lhs.first.compare(rhs.first, Qt::CaseInsensitive) < 0;
  });

  QStringList result;
  for (const auto &entry : std::as_const(ranked)) {
    if (result.size() == g_suggestionCount) {
      break;
    }
    result.append(entry.first);
  }
  return result;
}

} // namespace

namespace readary::controllers {

static_assert(static_cast<int>(ChallengesController::Metric::MidnightSession) + 1 ==
                  static_cast<int>(services::ChallengeMetric::Count),
              "ChallengesController::Metric must list every services::ChallengeMetric");
static_assert(static_cast<int>(ChallengesController::Category::Custom) + 1 ==
                  static_cast<int>(services::ChallengeCategory::Count),
              "ChallengesController::Category must list every services::ChallengeCategory");

ChallengesController *ChallengesController::s_instance = nullptr;

ChallengesController::ChallengesController(std::shared_ptr<services::ChallengeTable> challengeTable,
                                           std::shared_ptr<services::BookTable> bookTable, QObject *parent)
    : ChallengesController{std::move(challengeTable), std::move(bookTable), &QDate::currentDate, parent} {}

ChallengesController::ChallengesController(std::shared_ptr<services::ChallengeTable> challengeTable,
                                           std::shared_ptr<services::BookTable> bookTable, Clock today, QObject *parent)
    : QObject{parent}, _challengeTable{std::move(challengeTable)}, _bookTable{std::move(bookTable)},
      _today{std::move(today)}, _model{new models::ChallengeListModel{this}},
      _proxy{new models::ChallengeFilterProxyModel{this}} {
  _proxy->setSourceModel(_model);
}

void ChallengesController::setInstance(ChallengesController *instance) { s_instance = instance; }

ChallengesController *ChallengesController::create(QQmlEngine *engine, QJSEngine *scriptEngine) {
  Q_UNUSED(engine)
  Q_UNUSED(scriptEngine)
  Q_ASSERT_X(s_instance, "ChallengesController::create", "setInstance() must be called before the QML engine loads");
  QQmlEngine::setObjectOwnership(s_instance, QQmlEngine::CppOwnership);
  return s_instance;
}

models::ChallengeFilterProxyModel *ChallengesController::challenges() const { return _proxy; }

models::ChallengeListModel *ChallengesController::allChallenges() const { return _model; }

int ChallengesController::source() const { return static_cast<int>(_proxy->source()); }

void ChallengesController::setSource(int source) {
  if (source < static_cast<int>(Source::All) || source > static_cast<int>(Source::Mine) || source == this->source()) {
    return;
  }
  _proxy->setSource(static_cast<models::ChallengeFilterProxyModel::Source>(source));
  emit sourceChanged();
}

int ChallengesController::category() const { return _proxy->category(); }

void ChallengesController::setCategory(int category) {
  if (category < models::ChallengeFilterProxyModel::kAnyCategory ||
      category >= static_cast<int>(services::ChallengeCategory::Count) || category == this->category()) {
    return;
  }
  _proxy->setCategory(category);
  emit categoryChanged();
}

int ChallengesController::xp() const { return _summary.xp; }
int ChallengesController::level() const { return _summary.level; }
int ChallengesController::levelFloorXp() const { return _summary.levelFloorXp; }
int ChallengesController::nextLevelXp() const { return _summary.nextLevelXp; }
int ChallengesController::unlockedTiers() const { return _summary.unlockedTiers; }
int ChallengesController::totalTiers() const { return _summary.totalTiers; }
int ChallengesController::completedCount() const { return _summary.completedCount; }
int ChallengesController::totalCount() const { return _summary.totalCount; }
int ChallengesController::customCount() const { return _summary.customCount; }
int ChallengesController::newCount() const { return _summary.newCount; }
int ChallengesController::currentStreak() const { return _summary.currentStreak; }
int ChallengesController::customPoints() { return services::ChallengeCatalog::kCustomPoints; }

QStringList ChallengesController::genreSuggestions() const { return _genreSuggestions; }

QStringList ChallengesController::authorSuggestions() const { return _authorSuggestions; }

bool ChallengesController::createChallenge(const QString &title, const QString &description, const QString &icon,
                                           int metric, int target, const QString &filter, const QString &endIso) {
  if (metric < 0 || metric >= static_cast<int>(services::ChallengeMetric::Count) ||
      !services::CustomChallengeDTO::isCreatable(static_cast<services::ChallengeMetric>(metric))) {
    qCWarning(lcChallenges) << "Ignoring a challenge with a metric that cannot be created:" << metric;
    return false;
  }

  services::CustomChallengeDTO challenge;
  challenge.title = title.trimmed();
  challenge.description = description.trimmed();
  challenge.icon = icon.trimmed();
  challenge.metric = static_cast<services::ChallengeMetric>(metric);
  challenge.target = target;
  if (services::CustomChallengeDTO::needsFilter(challenge.metric)) {
    challenge.filter = filter.trimmed();
  }
  challenge.startsOn = _today();
  challenge.endsOn = QDate::fromString(endIso, Qt::ISODate);
  if (!endIso.isEmpty() && !challenge.endsOn.isValid()) {
    qCWarning(lcChallenges) << "Ignoring a challenge with an unreadable deadline:" << endIso;
    return false;
  }

  if (!challenge.isValid()) {
    qCWarning(lcChallenges) << "Ignoring an invalid challenge — metric:" << metric << "target:" << target
                            << "deadline:" << endIso;
    return false;
  }
  if (_challengeTable->addChallenge(challenge) <= 0) {
    return false;
  }
  refresh();
  return true;
}

bool ChallengesController::deleteChallenge(qint64 challengeId) {
  if (!_challengeTable->deleteChallenge(challengeId)) {
    return false;
  }
  _achieved.remove(services::CustomChallengeDTO::keyOf(challengeId));
  refresh();
  return true;
}

bool ChallengesController::adjustProgress(qint64 challengeId, int delta) {
  const services::ChallengeProgressDTO *row = _model->find(services::CustomChallengeDTO::keyOf(challengeId));
  if (row == nullptr || row->metric != services::ChallengeMetric::Manual) {
    qCWarning(lcChallenges) << "adjustProgress: no hand-counted challenge with id:" << challengeId;
    return false;
  }

  if (row->endsOn.isValid() && _today() > row->endsOn) {
    qCWarning(lcChallenges) << "adjustProgress: the deadline has passed for id:" << challengeId;
    return false;
  }

  const int progress = std::max(0, row->current + delta);
  if (progress == row->current || !_challengeTable->setProgress(challengeId, progress)) {
    return false;
  }
  refresh();
  return true;
}

bool ChallengesController::setPinned(const QString &key, bool pinned) {
  const services::ChallengeProgressDTO *row = _model->find(key);
  if (row == nullptr || row->isHidden()) {
    return false;
  }
  if (row->pinned == pinned) {
    return true;
  }
  if (!_challengeTable->setPinned(key, pinned)) {
    return false;
  }
  refresh();
  return true;
}

void ChallengesController::markSeen(const QString &key) {
  const services::ChallengeProgressDTO *row = _model->find(key);
  if (row == nullptr || !row->isNew()) {
    return;
  }
  if (_challengeTable->setSeenTiers(key, row->tiersAchieved)) {
    refresh();
  }
}

void ChallengesController::markAllSeen() {
  bool changed = false;
  for (const services::ChallengeProgressDTO &row : _model->challenges()) {
    if (row.isNew()) {
      changed = _challengeTable->setSeenTiers(row.key, row.tiersAchieved) || changed;
    }
  }
  if (changed) {
    refresh();
  }
}

qmltypes::ChallengeProgressObject ChallengesController::details(const QString &key) const {
  const services::ChallengeProgressDTO *row = _model->find(key);
  return row == nullptr ? qmltypes::ChallengeProgressObject{} : qmltypes::ChallengeProgressObject{*row};
}

void ChallengesController::refresh() {
  QList<services::BookDTO> books = _bookTable->getAllBooks();
  updateSuggestions(books);
  const services::ReadingHistory history{std::move(books), _bookTable->getAllReadingSessions()};
  const QHash<QString, services::ChallengeStateDTO> states = _challengeTable->getStates();
  const QDate today = _today();

  QList<services::ChallengeProgressDTO> rows;
  for (const services::ChallengeDefinition &definition : services::ChallengeCatalog::builtIn()) {
    rows.append(services::ChallengeEvaluator::evaluate(definition, history, today));
  }
  for (const services::CustomChallengeDTO &challenge : _challengeTable->getAllChallenges()) {
    if (!challenge.isValid()) {
      qCWarning(lcChallenges) << "Skipping a stored challenge that does not validate, id:" << challenge.id;
      continue;
    }
    rows.append(services::ChallengeEvaluator::evaluate(challenge, history, today));
  }
  for (services::ChallengeProgressDTO &row : rows) {
    const services::ChallengeStateDTO state = states.value(row.key);
    row.pinned = state.pinned && !row.isHidden();
    row.seenTiers = state.seenTiers;
  }

  _model->setChallenges(rows);
  updateSummary(rows, history.currentStreak(today));
  announceUnlocks(rows);
}

void ChallengesController::announceUnlocks(const QList<services::ChallengeProgressDTO> &rows) {
  // A high-water mark, not the last refresh: dropping a tier (a book set back
  // to "reading", a −1) and regaining it is not a second unlock.
  const bool primed = std::exchange(_primed, true);
  for (const services::ChallengeProgressDTO &row : rows) {
    const int before = std::max(_achieved.value(row.key, 0), row.seenTiers);
    _achieved.insert(row.key, std::max(before, row.tiersAchieved));
    if (primed && row.tiersAchieved > before) {
      qCInfo(lcChallenges) << "Unlocked" << row.key << "tier" << row.tiersAchieved;
      emit challengeUnlocked(row.key, row.tiersAchieved, row.title, row.icon);
    }
  }
}

void ChallengesController::updateSummary(const QList<services::ChallengeProgressDTO> &rows, int currentStreak) {
  Summary summary;
  for (const services::ChallengeProgressDTO &row : rows) {
    summary.xp += row.points;
    summary.unlockedTiers += row.tiersAchieved;
    summary.totalTiers += static_cast<int>(row.tiers.size());
    summary.completedCount += row.isCompleted() ? 1 : 0;
    summary.customCount += row.isCustom() ? 1 : 0;
    summary.newCount += row.isNew() ? 1 : 0;
  }
  summary.totalCount = static_cast<int>(rows.size());
  const services::ChallengeCatalog::Level level = services::ChallengeCatalog::levelOf(summary.xp);
  summary.level = level.level;
  summary.levelFloorXp = level.floorXp;
  summary.nextLevelXp = level.nextXp;
  summary.currentStreak = currentStreak;

  if (summary == _summary) {
    return;
  }
  _summary = summary;
  emit summaryChanged();
}

void ChallengesController::updateSuggestions(const QList<services::BookDTO> &books) {
  QStringList genres;
  QStringList authors;
  for (const services::BookDTO &book : books) {
    genres.append(book.genres);
    authors.append(book.authorName);
  }
  QStringList topGenres = mostCommon(genres);
  QStringList topAuthors = mostCommon(authors);
  if (topGenres == _genreSuggestions && topAuthors == _authorSuggestions) {
    return;
  }
  _genreSuggestions = std::move(topGenres);
  _authorSuggestions = std::move(topAuthors);
  emit suggestionsChanged();
}

} // namespace readary::controllers
