# Controllers

The QML singletons live in `src/controllers/`. All follow the same pattern:
the C++ instance is created by `AppInitializer`, registered via
`setInstance()`, and the QML factory `create()` returns the prepared instance
with `QQmlEngine::CppOwnership`.

- `BookController` — book form/list state, character model, reading-history
  model, reading-timer entry points.
- `NavigationController` — page stack and routing.
- `SettingsController` — façade for user preferences. Owns
  `LanguageModel` and `FontModel`, and holds the theme, reading-background
  and auto-open preferences itself. See
  [i18n.md](i18n.md) for the language pipeline end-to-end.
- `BookStatisticsController` — everything the statistics page shows about the
  one book the detail page has open.
- `ProfileController` — the same idea one level up: what the library as a
  whole adds up to, for the profile page.
- `ReadingStatisticsController` — the statistics page's charts summed over
  the whole library for a chosen period, for the reading-statistics page.
- `GoalsController` — the reader's goals (books/pages/time/hand-counted,
  repeating every N days/weeks/months/years or over one date span) and how far
  each one has got.
- `ChallengesController` — achievements: a built-in catalog of tiered
  challenges measured over the whole reading history, the reader's own
  challenges, and the XP / level they add up to.
- `BookFilterController` — the filter criteria shared by the library lists and
  the online search; see [filtering.md](filtering.md).
- `GlobalBookSearchController` — the online catalog search; see
  [online-book-search.md](online-book-search.md).

## `BookController`

The single entry point for QML to anything book-related. It mixes two
responsibilities deliberately, since both are book-scoped and small:

- **Form state** — currently selected book id, derived data, error message.
- **List state** — which list (`activeKind`) is currently shown, plus the
  search proxy that QML binds to.

### QML-visible API

| Member | Kind | Purpose |
|--------|------|---------|
| `currentBookId` | property (R/W, `qint64`) | id of the book being shown/edited; 0 = none |
| `currentBookData` | property (RO, `bl::qmltypes::BookDTOObject` Q_GADGET) | typed snapshot of the current book: scalar fields inherited from `BookDTO` plus `genres` (`QStringList`) loaded from `BookTable`; cached per id. Characters are NOT here — see `charactersModel` |
| `errorMessage` | property (RO, `QString`) | last validation/error string |
| `activeKind` | property (R/W, `ListKind`) | which category is currently active |
| `searchModel` | property (RO, `BookSearchProxyModel*`) | what QML lists bind to |
| `charactersModel` | property (RO, `BookCharactersModel*`) | per-current-book character list with paged exposure (`canLoadMore` / `loadMore()` to expand by 5; `canHide` / `hide()` to collapse back to first page); auto-syncs when `currentBookId` changes |
| `deleteReadingSession(sessionId)` | `Q_INVOKABLE` | drops one `reading_sessions` row and reloads the history model. The id comes in as a `QString` — 64-bit values do not survive the QML boundary, same reason as the timer invokables below. Idempotent: an id that matches no row is not an error. Leaves `books.pagesRead` alone — the journal is not the reading position. QML confirms first |
| `readingHistoryModel` | property (RO, `ReadingHistoryModel*`) | per-current-book journal of finished reading sessions, newest first, paged the same way as `charactersModel`. Re-reads whenever `currentBookIsbn` changes — which covers a saved session too, since `bookSaved` refreshes the list model and that reset re-emits the signal |
| `getSortFilterProxyForKind(kind)` | `Q_INVOKABLE` | proxy for a specific kind |
| `openBook(id)` | `Q_INVOKABLE` | sets `currentBookId` and emits `bookOpenRequested(id)` for the router to pick up |
| `addCustomBook(fields)` | `Q_INVOKABLE` → `bool` | stores a hand-typed book from a `QVariantMap` keyed by SQL column names (`name`, `author`, `year`, `publisher`, `totalPages`, `description`, `coverUrl`, `genres`) — the shape `BookDTO::fromMap` already reads. Trims the text, applies a staged PDF over it, then requires a title and an author (otherwise sets `errorMessage` and returns false), resolves the ISBN (below), marks the row `isCustom` and files it under `WantToRead` so it lands in a category list, then emits `bookSaved` and `openBook`s it. Backs [`AddBookPage`](../../qml/pages/addBookPage/AddBookPage.qml) |
| `deleteCurrentBook()` | `Q_INVOKABLE` → `bool` | removes the current book from the library for good, cascading to its genres, characters and reading sessions, dropping both timer caches and its stored files (`BookFileStore::removeAll`). Refuses anything but a custom book — a catalog book only ever leaves a category, since it can be found online again. Clears the selection before emitting `bookSaved`, so `currentBookData` stops resolving a row that is gone. QML confirms first, then calls `NavigationController.goBack()` |
| `stagePdf(fileUrl)` | `Q_INVOKABLE` → `QVariantMap` | parses a PDF the **add form** just picked and holds it as pending. Returns `{ok, pageCount, title, author, isbn, coverPreview}` so the form can show the overwrite instead of letting it happen silently on save. `coverPreview` is the rendered first page as a `data:image/png;base64,…` url — inline because the stored cover is named after an isbn that does not exist until the add commits, so there is no file for the form to point at; on failure `{ok: false}` and `errorMessage` is set. Nothing is written yet — the stored file is named after the isbn, which does not exist until the add commits |
| `clearStagedPdf()` | `Q_INVOKABLE` | drops the pending PDF. `AddBookPage` calls it on destruction: the controller would otherwise hold it until the next add and attach it to a different book |
| `attachPdfToCurrentBook(fileUrl)` | `Q_INVOKABLE` → `bool` | parses, stores and attaches a PDF to the book on screen, replacing one that is already there. Refused when `pdfSource` is `Server`. Metadata overrides the book's own fields **only for a custom book** — a catalog book took its fields from the catalog, and the PDF has no better claim on them |
| `removePdfFromCurrentBook()` | `Q_INVOKABLE` → `bool` | deletes the stored PDF and clears both columns. Only for `PdfSource::User`; the cover stays, since once rendered it is the book's own picture. QML confirms first |

The four PDF actions and `deleteCurrentBook` are reached from the detail page's
"⋮" overflow menu, which builds its entries from the book's state — see
[qml.md](qml.md#bookdetailpageqml). The C++ side re-checks every rule anyway:
the menu decides what to show, not what is allowed.
| `openCurrentBookPdf()` | `Q_INVOKABLE` (const) → `bool` | hands the stored file to the platform viewer through `QDesktopServices` — rendering a whole book is not this app's job |
| `updateReadingProgress(pageNumber, durationSeconds)` | `Q_INVOKABLE` | persists current reading position in `books.pagesRead` and logs a row in `reading_sessions`; emits `bookSaved` so the list refreshes |
| `setBookStatus(status)` | `Q_INVOKABLE` | writes `books.status` for the current book (values from `BookStatus`); emits `bookSaved` |
| `toggleWantToRead()` | `Q_INVOKABLE` | flips the current book's status between `WantToRead` and `None`. Not meant for an in-progress book — QML routes that case through the move-warning dialog to `moveInProgressToWantToRead()` |
| `toggleWishList()` | `Q_INVOKABLE` | flips `books.inWishList` (the "want to buy" flag); independent of `status` |
| `moveInProgressToWantToRead()` | `Q_INVOKABLE` | for an in-progress book: snapshots `pagesRead` into `ReadingProgressCache` (only when > 0), clears the reading-timer cache, then resets `pagesRead` to 0 and sets status `WantToRead`. Confirmed via a warning dialog because it discards visible progress |
| `hasCachedProgress()` | `Q_INVOKABLE` (const) | true if the current book has a cached progress snapshot (i.e. it was moved out of in-progress). Drives the "restore progress?" prompt shown when reading is (re)started |
| `restoreCachedProgress()` | `Q_INVOKABLE` | takes-and-clears the cached snapshot, writing it back to `books.pagesRead` and setting status `InProgress`; emits `bookSaved` |
| `discardCachedProgress()` | `Q_INVOKABLE` (const) | drops the cached snapshot without restoring (the "start over" choice) |
| `saveReadingSession(bookIsbn, seconds, phase)` | `Q_INVOKABLE static` | per-book timer-state writer; parses `bookIsbn` (string) and forwards to `services::ReadingSessionCache::save`. Static because there's no instance state — the ISBN is explicit |
| `takeReadingSession(bookIsbn)` | `Q_INVOKABLE static` | reads-and-clears the timer-state group via `ReadingSessionCache::takeState`. Returns `{}` if nothing saved |
| `clearReadingSession(bookIsbn)` | `Q_INVOKABLE static` | drops the timer-state group |
| `bookSaved` | signal | emitted after a successful save; wired to `BookListModel::refresh` |
| `bookOpenRequested(qint64 id)` | signal | wired in `AppInitializer` to `NavigationController::setCurrentPage(BookDetailPage)` |

`ListKind` enum (`Q_ENUM`):

```
WantToRead = 0   // status == 1 in the DB
WantToBuy  = 1   // inWishList == true
AlreadyRead= 2   // status == 3
InProgress = 3   // status == 2 (used by "Currently reading" section)
```

QML accesses values as `BookController.WantToRead`, etc.

For the `status` enum used on the detail page (`BookStatus.Finished`,
`BookStatus.InProgress`, …), see [`BookStatus`](../../src/services/dto/BookStatus.hpp)
— it's a separate Q_GADGET to avoid name clashes with `ListKind` members.

For the reading-timer phase (`ReadingPhase.Stopped` / `Running` / `Paused`),
see [`ReadingPhase`](../../src/services/dto/ReadingPhase.hpp) — also Q_GADGET,
single source of truth shared between `ReadingSessionCache` (C++) and
`ReadingProgressTimer` (QML).

### How a custom book gets its ISBN

Never by generating one. In order of precedence:

1. **The PDF** — `PdfMetadataReader` scans the page text for a labelled ISBN
   and `addCustomBook` takes it over anything typed, the same precedence the
   rest of the PDF metadata has.
2. **The form** — the optional `isbnText` field, run through
   `IsbnValidator::convert`, which validates the checksum and normalises an
   ISBN-10 to its ISBN-13 form so a hand-typed book keys the same row an
   import of it would. A typed-but-invalid ISBN is **refused**, not ignored:
   quietly dropping it would file the book under no ISBN while the user
   believes otherwise.
3. **Neither** — the book is stored with no ISBN at all and keyed by
   `BookTable::nextLocalKey()` (see [database.md](database.md#booktable)).

An ISBN already in the library is refused up front, so the duplicate surfaces
as "That book is already in your library" rather than a failed insert.

### `openBook(id)` flow

QML callsites use a single Q_INVOKABLE instead of duplicating the pair
"set id + change page":

```qml
// in any list delegate
onClicked: BookController.openBook(model.bookId)
```

Internally:
```cpp
void BookController::openBook(qint64 id) {
  if (id <= 0) return;
  setCurrentBookId(id);              // updates state, invalidates cache
  emit bookOpenRequested(id);        // AppInitializer routes this to navigation
}
```

The signal is wired in [`AppInitializer::initModels`](../../src/core/app/AppInitializer.cpp):

```cpp
connect(_bookController, &BookController::bookOpenRequested, _contextModel,
        [this](qint64) {
          _contextModel->setCurrentPage(NavigationController::Page::BookDetailPage);
        });
```

This decouples `BookController` from `NavigationController` (no
cross-include between controllers).

### `currentBookData` caching

The getter performs one side-table read (`getGenres`) per `currentBookId`.
To avoid hitting the DB on every QML binding evaluation:

- `mutable BookDTOObject _cachedBookData;` + `mutable bool _cacheValid` are
  filled lazily on first read.
- Invalidated in `setCurrentBookId(id)` when id changes.
- Invalidated on `_listModel->modelReset` (followed by re-emitting
  `currentBookIdChanged` so QML re-evaluates with fresh data).

`currentBookId` and `currentBookData` share the `currentBookIdChanged`
NOTIFY signal — semantically slightly fuzzy but functionally correct.

### `charactersModel`

A [`BookCharactersModel`](../../src/models/books/details/BookCharactersModel.hpp)
(`QAbstractListModel`) owned by the controller and auto-synced to
`currentBookId` via the same `currentBookIdChanged` signal: on every
emit the model calls `setBookId(currentBookId)` which reloads the full
list from `BookTable::getCharacters` in one SQL query, then exposes
the first 5 rows. `loadMore()` advances the visible window by another
page through `beginInsertRows`/`endInsertRows`; `hide()` collapses it
back to the first page through `beginRemoveRows`/`endRemoveRows` —
no extra DB queries, no full model reset, no scroll jump. `canLoadMore`
and `canHide` (`Q_PROPERTY`s) drive the QML "Show more" / "Show less"
button visibility.

### Reading-timer flow

The `ReadingProgressTimer` QML component drives a stopwatch over the current
reading session. State (`seconds`, `phase`) is persisted via
[`ReadingSessionCache`](../../src/services/caching/ReadingSessionCache.hpp) (QSettings
under `readingSession/<bookId>/`) so it survives app restarts.

Two distinct paths through `BookController`:

- **Per-tick state** — `saveReadingSession`/`takeReadingSession`/`clearReadingSession`
  proxy to `ReadingSessionCache::*`. They take the ISBN explicitly so the QML
  side can capture it at component creation and use the same value at
  destruction even if `currentBookIsbn` shifts in between. Static because they
  carry no controller state of their own. The ISBN is passed as a **string**,
  not `qint64`: a 13-digit ISBN silently arrives as `0` through a `qint64` QML
  invokable parameter (see [qml.md](qml.md) and the note in
  `ReadingProgressTimer.qml`), so these methods parse the string back to
  `qint64` internally.
- **Final progress** — when the user confirms the page on session end,
  `updateReadingProgress(pageNumber, durationSeconds)` runs a real DB write:
  - `BookTable::updatePagesRead` → `UPDATE books SET pagesRead = ?`
  - `BookTable::insertReadingSession` → `INSERT INTO reading_sessions (...)`
    with `started_at = now − duration`. Failure here is logged but does not
    block the primary update.
  - `emit bookSaved` triggers `BookListModel::refresh`, which rebuilds the
    list (and our cache invalidates), so any QML binding on
    `currentBookData.pagesRead` reflects the new value immediately.

### Internal layout

The constructor builds four `BookSortFilterProxyModel` instances, one per
`ListKind`, and configures each with the corresponding filter strategy
(see [models-and-filters.md](models-and-filters.md#strategy-pattern)):

```cpp
_proxies.insert(ListKind::WantToRead, buildProxy(_listModel, WantToReadFilterStrategy{}));
_proxies.insert(ListKind::WantToBuy,  buildProxy(_listModel, WantToBuyFilterStrategy{}));
_proxies.insert(ListKind::AlreadyRead,buildProxy(_listModel, AlreadyReadFilterStrategy{}));
_proxies.insert(ListKind::InProgress, buildProxy(_listModel, ReadInProgressFilterStrategy{}));

applyActiveSourceToSearchProxy();   // _searchProxy->setSourceModel(activeProxy)
```

When `setActiveKind(kind)` runs, it updates `_activeKind` and reapplies the
source on `_searchProxy`. From QML this is a single property assignment:

```qml
BookController.activeKind = BookController.WantToBuy
```

### File map

| File | Purpose |
|------|---------|
| [src/controllers/BookController.hpp](../../src/controllers/BookController.hpp) | Class declaration, properties, enum, signals |
| [src/controllers/BookController.cpp](../../src/controllers/BookController.cpp) | Wiring of proxies, activeKind logic, form state, cache |

## `BookStatisticsController`

Backs [`BookStatisticsPage`](../../qml/pages/bookStatisticsPage/BookStatisticsPage.qml).
It never picks a book itself: `AppInitializer` pushes
`BookController::currentBookIsbn` in whenever the open book changes, and
re-runs the computation on `BookController::readingJournalChanged`. Everything
is derived from that book's `reading_sessions` rows on read — nothing is
stored, and there is no cache to invalidate.

The ISBN is **not** QML-visible: the page never picks a book, and a 64-bit
ISBN written from QML would truncate anyway. The C++ setter early-returns on
an unchanged ISBN, which matters because `currentBookIsbnChanged` doubles as
a cache-invalidation ping — `BookController` re-emits it on every book-list
reset, so without the guard an unrelated edit like a wishlist toggle would
re-read the journal. The two channels then split cleanly: that signal picks
the book, `readingJournalChanged` recomputes it.

### QML-visible API

| Member | Kind | Purpose |
|--------|------|---------|
| `statistics` | property (RO, `readary::qmltypes::BookStatisticsObject` Q_GADGET) | the whole set in one value (below) |
| `hasData` | property (RO, `bool`) | whether the book has any finished session at all |
| `refresh()` | `Q_INVOKABLE` | recomputes from the journal as it stands now, and stays silent when the figures come back unchanged — the page calls this on every open, and an emit there would tear down and rebuild every chart delegate for an identical result |

`statistics` fields, as QML sees them:

| Field | Meaning |
|-------|---------|
| `sessionCount` | finished sessions for this book |
| `timedSessionCount` | how many of those carry a reading speed — the only way to tell a displayed `0` p/h from "nothing was ever timed", since both leave the three speeds at `0.0` |
| `pagesRead` | journal total, re-reads included — **not** the reading position (`books.pagesRead` is that) |
| `totalSeconds` | summed session durations |
| `averagePagesPerHour` | pages over time across the **timed** sessions — the duration-weighted mean of their speeds, not a plain mean |
| `minPagesPerHour` / `maxPagesPerHour` | slowest and fastest single session |
| `weeklyPages` | seven ints, Monday..Sunday of the **current** week — the buckets of `StatisticsPeriods::week()`, the same week the reading-statistics page uses; always seven, so the chart keeps a column per weekday even for a book last read months ago |
| `progressPoints` | `[{session, page}]`, oldest session first — the page reached when each session ended |

### Which sessions carry a speed

All three speeds come from the same set: the sessions that were actually
timed **and** logged an end page. A session saved the instant it started has
no duration to divide by, so it carries no speed. Neither does one whose
`pages_to` is NULL — `db/init.sql` permits that on a finished row and
`ReadingSessionDTO` reads it back as `0`, which is a missing measurement, not
zero pages; `pagesTo < pagesFrom` identifies it exactly, because the schema's
CHECK forbids every other way to get there. A timed session that really did
gain no page is **kept** — 0 p/h is a real, and the reader's slowest,
session, which is why the page needs `timedSessionCount` to render it as `0`
rather than as a dash.

Sharing one set is what keeps the card honest: the average is then the
duration-weighted mean of the per-session speeds, so it can never fall
outside `minPagesPerHour`..`maxPagesPerHour`, which is exactly what the card
prints it between. Computing the average over the whole journal instead —
`pagesRead / totalSeconds` — reads as the more obvious definition but lets
untimed sessions push it outside its own range.

`pagesRead`, `totalSeconds` and `sessionCount` stay whole-journal sums
regardless: a session that measured no speed was still time the reader
spent. The three tiles are therefore not divisible into one another once an
untimed row exists — Pages and Reading are whole-journal, Pages/h is
timed-only.

### File map

| File | Purpose |
|------|---------|
| [src/controllers/BookStatisticsController.hpp](../../src/controllers/BookStatisticsController.hpp) | Properties, singleton wiring |
| [src/controllers/BookStatisticsController.cpp](../../src/controllers/BookStatisticsController.cpp) | Journal read + recompute |
| [src/services/statistics/BookStatisticsCalculator.hpp](../../src/services/statistics/BookStatisticsCalculator.hpp) | The pure computation, testable without a database |
| [src/services/dto/BookStatisticsDTO.hpp](../../src/services/dto/BookStatisticsDTO.hpp) | The plain, moc-free result struct |
| [src/qmltypes/BookStatisticsObject.hpp](../../src/qmltypes/BookStatisticsObject.hpp) | Q_GADGET wrapper at the QML boundary |

## `ProfileController`

Backs [`ProfilePage`](../../qml/pages/profilePage/ProfilePage.qml). Where
`BookStatisticsController` describes one book, this one describes the shelf:
how many books are behind the reader, how many pages that is, and how long
the timer has run across all of them. Everything is recomputed from `books`
and `reading_sessions` on read — nothing is stored, and there is no cache to
invalidate.

`AppInitializer` re-runs it on `BookListModel::modelReset` (which fires after
any book write, since `BookController::bookSaved` reloads the list) and on
`BookController::readingJournalChanged`. The page also calls `refresh()` on
open, because it lives behind `Main.qml`'s `Loader` and is rebuilt each time
while the controller's figures are not.

### QML-visible API

| Member | Kind | Purpose |
|--------|------|---------|
| `statistics` | property (RO, `readary::qmltypes::LibraryStatisticsObject` Q_GADGET) | the whole set in one value (below) |
| `readerLevel` | property (RO, `ReaderLevel`) | the badge over the profile card, derived from `booksFinished` alone |
| `hasData` | property (RO, `bool`) | whether the library holds any book at all |
| `refresh()` | `Q_INVOKABLE` | recomputes from the library as it stands now, and stays silent when the figures come back unchanged |

`statistics` fields, as QML sees them:

| Field | Meaning |
|-------|---------|
| `booksTotal` | rows in `books` |
| `booksFinished` | `status = Finished` |
| `booksInProgress` | `status = InProgress` |
| `pagesRead` | pages behind the reader across the library (below) |
| `totalSeconds` | summed durations of every finished session, all books |
| `sessionCount` | finished sessions, all books |

`ReaderLevel` steps with `booksFinished`: `Newcomer` at 0, `Reader` from 1,
`Bookworm` from 5, `Bibliophile` from 20. The thresholds live in C++ so they
are testable; QML owns the wording, so `retranslate` reaches it.

### Why pages are counted per book, not from the journal

`BookStatisticsDTO::pagesRead` sums the journal, which is right for one book:
re-reading it really is more pages read. Across the library that sum would be
wrong twice over — it double-counts re-reads against the shelf, and it is
empty for anyone who never used the reading timer, which is most of a library
imported from a catalog. So each book contributes its own reading position
(`books.pagesRead`) instead, with two adjustments: a book marked `Finished`
counts its whole `totalPages`, because setting the status from the detail page
never writes a position; and a position past the stated length wins over it,
because an imported page count can simply be too low.

`totalSeconds` and `sessionCount` still come from the journal — that is the
only place the timer records anything.

### File map

| File | Purpose |
|------|---------|
| [src/controllers/ProfileController.hpp](../../src/controllers/ProfileController.hpp) | Properties, `ReaderLevel` thresholds, singleton wiring |
| [src/controllers/ProfileController.cpp](../../src/controllers/ProfileController.cpp) | Library read + recompute |
| [src/services/statistics/LibraryStatisticsCalculator.hpp](../../src/services/statistics/LibraryStatisticsCalculator.hpp) | The pure computation, testable without a database |
| [src/services/dto/LibraryStatisticsDTO.hpp](../../src/services/dto/LibraryStatisticsDTO.hpp) | The plain, moc-free result struct |
| [src/qmltypes/LibraryStatisticsObject.hpp](../../src/qmltypes/LibraryStatisticsObject.hpp) | Q_GADGET wrapper at the QML boundary |

## `ReadingStatisticsController`

Backs [`ReadingStatisticsPage`](../../qml/pages/readingStatisticsPage/ReadingStatisticsPage.qml).
`BookStatisticsController`'s page, for every book at once and for one
**period** the reader picks — plus the two things that only make sense across
the shelf: books finished over time, and where each book in progress stands.
Computed from `books` and `reading_sessions`; nothing is stored.

`refresh()` is the only call that reads the database: it loads the shelf and
the whole journal once and keeps them. Switching the period, or applying a
custom range, recomputes from that copy — a chip tap never goes back to
SQLite. `AppInitializer` wires `refresh()` exactly like `ProfileController`'s:
to `BookListModel::modelReset` and `BookController::readingJournalChanged`, so
the copy is replaced whenever the library changes, and the page calls it on
open. The period lives in the singleton, so it survives leaving and reopening
the page (not a relaunch).

"Today" comes from a `Clock` (`std::function<QDate()>`) passed to the
constructor. `AppInitializer` uses the two-argument overload, which defaults it
to `QDate::currentDate`; tests pass a fixed date, so a suite run just after
midnight or at a month end sees the same periods as any other.

### QML-visible API

| Member | Kind | Purpose |
|--------|------|---------|
| `statistics` | property (RO, `readary::qmltypes::ReadingStatisticsObject` Q_GADGET) | the whole set for the chosen period (below) |
| `hasData` | property (RO, `bool`) | whether the **library** has anything to show — a session, a finished or an in-progress book. Deliberately not about the period: an empty day keeps the chips and charts on screen instead of the first-run message |
| `period` | property (R/W, `Period`) | the chosen period; `AllTime` at start. Values outside the enum are ignored |
| `setCustomRange(from, to)` | `Q_INVOKABLE` → `bool` | switches to `Custom` over `from`..`to`, ISO `"yyyy-MM-dd"` text, either order. `false` and no change when either end does not parse |
| `refresh()` | `Q_INVOKABLE` | recomputes from the library as it stands now, and stays silent when the figures come back unchanged |
| `Period` | `Q_ENUM` | `Day`, `Week`, `Month`, `Year`, `AllTime`, `Custom` |
| `Granularity` | `Q_ENUM` | `ByHour`, `ByDay`, `ByMonth`, `ByYear` — how `buckets` split the range. The `By` keeps its names from shadowing `Period`'s: QML reads both unscoped |

`Period` exists only here: services never see it. The controller maps each
value to a [`StatisticsPeriods`](../../src/services/statistics/StatisticsPeriods.hpp)
factory in one `switch` without a `default`, so a new period that is not
handled is a compiler warning — and the analysis gate turns that into a failed
build. `Granularity` mirrors
[`services::StatisticsGranularity`](../../src/services/dto/StatisticsRange.hpp),
which the range itself carries; a `static_assert` against its `Count`
sentinel fails the build if a granularity is added in services and not here.

Neither is a Q_GADGET in services the way `BookStatus` is: an uppercase gadget
is an invalid QML value-type name (Qt warns at registration) and qmllint
reports every use of it as unqualified access, while an enum on a singleton
resolves cleanly, as `ProfileController.ReaderLevel` does.

`statistics` fields, as QML sees them:

| Field | Meaning |
|-------|---------|
| `rangeStart` / `rangeEnd` | the dates the period covers, inclusive, ISO text. Not `QDate`: it reaches JavaScript as a `Date` at UTC midnight, the previous day west of Greenwich |
| `granularity` | a `Granularity` value |
| `booksFinished` | finished inside the range (below); all time also counts the undated ones |
| `sessionCount` / `timedSessionCount` / `pagesRead` / `totalSeconds` | as on `BookStatisticsController`, over the sessions that **started** inside the range |
| `averagePagesPerHour` / `minPagesPerHour` / `maxPagesPerHour` | as on `BookStatisticsController`, over the timed sessions inside the range |
| `buckets` | `[{year, month, day, hour, pages, books}]`, one per hour/day/month/year of the range, oldest first. Dates as parts for the same reason as above; `month` is 1..12, `hour` only means anything by the hour |
| `booksRead` | `[{isbn, name, fromPage, toPage, pagesInPeriod, totalPages}]`, the books read in the range (below), at most five, most recently read first |

### What each period covers

[`StatisticsPeriods`](../../src/services/statistics/StatisticsPeriods.hpp) has one
factory per period, turning today's date into a
[`StatisticsRange`](../../src/services/dto/StatisticsRange.hpp) — dates and a
granularity:

| Period | Range | Buckets |
|--------|-------|---------|
| `Day` | today | 24 hours |
| `Week` | Monday..Sunday of this week | days |
| `Month` | this calendar month | days |
| `Year` | this calendar year | months |
| `AllTime` | first session's month (at least `kMinAllTimeMonths` = 6 back) .. end of this month; everything counts regardless | months, years past `kMaxMonthBuckets` |
| `Custom` | the picked ends, put in order | hours for one day, then the finest of days / months / years that fits `kMaxDayBuckets` (62) / `kMaxMonthBuckets` (24) |

Calendar periods, not rolling ones: "this week" includes the days still ahead,
which is what the per-book page's week always did. All time's dates only frame
its chart — the half-year floor keeps a new library from being one lonely
point — so every session and every finished book counts in it, dated or not.

`StatisticsRange` is plain data plus its bucket geometry: `bucketCount()`,
`bucketOf(moment)` — which bucket a moment falls in — and `bucketStart(index)`
— the first day of a bucket. The last two are each other's inverse and live
side by side, so the calculator never does month arithmetic of its own.

A session belongs to the bucket it **started** in, the rule the per-book week
already uses. The journal half is not re-derived: the calculator runs
`BookStatisticsCalculator::journalFigures` over the sessions inside the range —
the totals and speeds alone, without the per-book weekly buckets and progress
curve — so the "which sessions carry a speed" rule above holds here unchanged.
Both statistics DTOs inherit those fields from `JournalFiguresDTO`, so each
calculator takes them over in one initialisation rather than field by field.

### Progress by book

`booksRead` is read off the journal the same way everything else on the page
is: the books with at least one session that **started** inside the range.
For each, `fromPage` is where the range's first session started, `toPage`
where its last one ended — and `pagesInPeriod` the journal sum in between,
re-reads included, so it can exceed `toPage - fromPage` exactly as the Pages
figures can. The session order and the "no end page" rule are
`ReadingSessionDTO::startedBefore` and `endPage()`, the same two the per-book
progress curve uses: chronological by start, row id breaking a tie, and a
session with `pages_to` NULL holding at its `pages_from`.

`toPage` is what the period reached, not `books.pagesRead`: last week's row
for a book shows where last week left it, even if it has moved on since.
Finished books appear like any other — reading one to the end is progress.

All time additionally lists the books in progress that were never timed, at
their stored position with nothing gained, after the timed ones: all time is
"everything on the go", and such a book is. A bounded period cannot claim
them, having no date to put them on.

### When a book counts as finished

No finish date is stored, so a finished book is dated by the **start** of its
last session — which is why `getAllReadingSessions` carries each row's
`book_isbn`. `db/init.sql` suggests `MAX(ended_at)`; the start is used instead
because every other figure on the page goes by start, and mixing the two
splits a session across midnight: one read Sunday 23:40–00:20 would put its
pages in last week and the finished book in this one. The last session is
looked up over the whole journal, not the range: a book finished this week may
have been started long before it. A book marked finished by hand and never
timed has no such date, so it counts only in all time and lands in no bucket.
The alternative — a `finished_at` column — needs a schema change with no
migration runner behind it, for a figure the journal already answers for every
book that was read with the timer.

### File map

| File | Purpose |
|------|---------|
| [src/controllers/ReadingStatisticsController.hpp](../../src/controllers/ReadingStatisticsController.hpp) | Properties, `Period`/`Granularity` enums, singleton wiring |
| [src/controllers/ReadingStatisticsController.cpp](../../src/controllers/ReadingStatisticsController.cpp) | Period state, cached library, period → range, recompute |
| [src/services/statistics/StatisticsPeriods.hpp](../../src/services/statistics/StatisticsPeriods.hpp) | One range factory per period |
| [src/services/dto/StatisticsRange.hpp](../../src/services/dto/StatisticsRange.hpp) | Dates + granularity, and the bucket geometry both ways |
| [src/services/statistics/ReadingStatisticsCalculator.hpp](../../src/services/statistics/ReadingStatisticsCalculator.hpp) | The pure computation, testable without a database |
| [src/services/dto/ReadingStatisticsDTO.hpp](../../src/services/dto/ReadingStatisticsDTO.hpp) | The plain, moc-free result structs |
| [src/qmltypes/ReadingStatisticsObject.hpp](../../src/qmltypes/ReadingStatisticsObject.hpp) | Q_GADGET wrapper at the QML boundary |

## `GoalsController`

Backs [`GoalsPage`](../../qml/pages/goalsPage/GoalsPage.qml) and the goal card
on [`MainPage`](../../qml/pages/mainPage/MainPage.qml). A goal is a stored row
in `goals` (see [database.md](database.md)); its **progress is never
stored** except for the hand-counted kind — it is measured from `books` and
`reading_sessions` on every `refresh()`, so a session saved or a book finished
anywhere moves every goal with no extra bookkeeping.

`AppInitializer` wires `refresh()` like the statistics controllers: to
`BookListModel::modelReset` and `BookController::readingJournalChanged`. Both
pages also call it on open — a week or month goal rolls over at midnight, and
nothing else would notice. "Today" comes from a `Clock`, as on
`ReadingStatisticsController`, so tests pin the date.

### QML-visible API

| Member | Kind | Purpose |
|--------|------|---------|
| `goals` | property (RO, `GoalListModel*`) | every goal with its progress — active ones first, nearest deadline on top, then the archived ones. Carries `activeCount` / `archivedCount` |
| `featuredGoal` | property (RO, `readary::qmltypes::GoalProgressObject` Q_GADGET) | a goal **in progress** (`Behind` / `OnTrack` / `Ahead`) drawn at random — what the main page's card shows (below) |
| `hasFeaturedGoal` | property (RO, `bool`) | whether any goal is in progress; the card turns into a "set a goal" prompt without one |
| `createGoal(metric, period, repeatEvery, target, title, start, end, occurrences)` | `Q_INVOKABLE` → `bool` | stores a goal. `title` only counts for `Custom` metric (and is required there). A **recurring** period repeats every `repeatEvery` units from `start` (ISO; empty = today); it ends on `end` when given, or after `occurrences` when that is above 0 — turned into the last occurrence's final day, so only an end date is stored. A `Custom` period is the one-off `start`..`end` span, either order. `false` and nothing stored on unknown enums, `target <= 0`, `repeatEvery` outside 1..999, a blank title, an end before the start or an unparsable span |
| `deleteGoal(id)` | `Q_INVOKABLE` → `bool` | drops the row; the reading it measured stays |
| `adjustProgress(id, delta)` | `Q_INVOKABLE` → `bool` | steps a **hand-counted** goal, clamped at 0. `false` for a measured goal — its count is not the reader's to edit |
| `refresh()` | `Q_INVOKABLE` | re-measures every goal. Keeps the featured goal while it is still in progress; `featuredGoalChanged` stays quiet when it did not change |
| `shuffleFeaturedGoal()` | `Q_INVOKABLE` | draws the featured goal again; the main page calls it on open |
| `Metric` | `Q_ENUM` | `Books`, `Pages`, `Minutes`, `Custom` |
| `Period` | `Q_ENUM` | `Day`, `Week`, `Month`, `Year` (recurring), `Custom` (one-off span) |
| `Pace` | `Q_ENUM` | `Upcoming`, `Behind`, `OnTrack`, `Ahead`, `Done`, `Missed` |

All three enums mirror plain `std::uint8_t` enums in
[`ReadingGoalDTO.hpp`](../../src/services/dto/ReadingGoalDTO.hpp) /
[`GoalProgressDTO.hpp`](../../src/services/dto/GoalProgressDTO.hpp) value for
value; `static_assert`s against the `Count` sentinels fail the build when one
side grows. They sit on the singleton for the reason `Granularity` does.

`GoalListModel` roles: `goalId`, `metric`, `period`, `repeatEvery`, `title`,
`target`, `current`, `expected`, `ratio` (0..1, capped), `pace`, `daysLeft`,
`perDayNeeded`, `periodStart` / `periodEnd` (the current occurrence, ISO
text), `archived`, `manual`.

`setGoals()` does **not** reset the model. It syncs against the rows it holds,
matched on the goal id — removes, inserts, moves, and a `dataChanged` for a row
whose figures moved. A reset rebuilds every delegate, so one +1 on a
hand-counted card used to redraw the whole page; now it touches that one row
and the card's `ProgressBar` animates to the new width.

**Featured goal.** Only a goal in progress qualifies — a reached one has
nothing left to nudge towards, and an upcoming one has not begun. The pick is
random (`QRandomGenerator`, injected as a `Picker` so tests choose) and sticky:
`refresh()` keeps it while it still qualifies, so a saved session or a +1 never
swaps the card under the reader. It is drawn again when it drops out, and on
`shuffleFeaturedGoal()`.

### How progress is measured

[`GoalProgressCalculator`](../../src/services/statistics/GoalProgressCalculator.hpp)
turns the goal into its **current occurrence** and reads the figure off
`ReadingStatisticsCalculator::compute` for it. A recurring goal's occurrences
are blocks of `repeatEvery` units laid end to end from the one holding
`startsOn` — weeks from its Monday, months and years from their first day, days
from the day itself — so "every 2 weeks" set on a Wednesday still runs Monday
to Sunday. Today picks the block; before `startsOn` it is the first one
(`Upcoming`), after an end date the last one, clipped to that date. `Custom` is
the stored span. Going through the statistics calculator is deliberate: "books
finished this month" on the goal and on the statistics page are then the same
number by construction, including the rule that a book is dated by the start
of its last session (see [When a book counts as finished](#when-a-book-counts-as-finished)).
`Minutes` is `totalSeconds / 60`; `Custom` is the stored `progress`.

The pace compares against the days **already behind** today, not including
it: `expected = target × daysBehind / totalDays`. Counting today would call a
reader behind on the morning of day one. `perDayNeeded` spreads what is left
over the days left, today included. A goal whose last day has passed — the
end of a custom span, or a recurring goal's end date — is `Missed` or `Done`
and **archived**: it sinks to a "past goals" section. A recurring goal with no
end never archives.

### File map

| File | Purpose |
|------|---------|
| [src/controllers/GoalsController.hpp](../../src/controllers/GoalsController.hpp) | Properties, enums, invokables, singleton wiring |
| [src/controllers/GoalsController.cpp](../../src/controllers/GoalsController.cpp) | Validation, refresh, featured goal |
| [src/models/goals/GoalListModel.hpp](../../src/models/goals/GoalListModel.hpp) | Ordered goal rows + counts |
| [src/services/statistics/GoalProgressCalculator.hpp](../../src/services/statistics/GoalProgressCalculator.hpp) | Period → range, measurement, pace |
| [src/services/storage/GoalTable.hpp](../../src/services/storage/GoalTable.hpp) | CRUD over `goals` |
| [src/services/dto/ReadingGoalDTO.hpp](../../src/services/dto/ReadingGoalDTO.hpp) | Stored goal + its enums |
| [src/services/dto/GoalProgressDTO.hpp](../../src/services/dto/GoalProgressDTO.hpp) | Measured progress + `GoalPace` |
| [src/qmltypes/GoalProgressObject.hpp](../../src/qmltypes/GoalProgressObject.hpp) | Q_GADGET wrapper at the QML boundary |

## `ChallengesController`

Backs [`ChallengesPage`](../../qml/pages/challengesPage/ChallengesPage.qml) and
the "achievement unlocked" toast in [`Main.qml`](../../qml/Main.qml).
Challenges are **not goals**: a goal is a recurring target with a pace, a
challenge is an achievement over the reader's whole history. The built-in ones
live in code ([`ChallengeCatalog`](../../src/services/challenges/ChallengeCatalog.cpp)
— 32 challenges in five categories, 91 tiers), each a ladder of tiers over one
measure (books finished, longest streak, most books inside any 90 days, a
session past midnight, …). Reaching a tier earns `basePoints × (tier + 1)` XP;
XP adds up to a reader level. The reader's own challenges are rows in
`challenges` (see [database.md](database.md)) with one target, counted from the
day they were made, optionally until a deadline.

Nothing about progress is stored: every `refresh()` re-measures the catalog and
the stored challenges from `books` and `reading_sessions`, like goals. The only
reader state is `challenge_state` — whether a challenge is pinned, and how many
of its tiers the reader has already been shown (`seen_tiers`), which is what
the **NEW** badge compares against.

`AppInitializer` wires `refresh()` to `BookListModel::modelReset` and
`BookController::readingJournalChanged`, and calls it once at start-up so the
first measurement is the baseline. From then on a tier that lands during a
refresh fires `challengeUnlocked` — after the model and summary are updated, so a handler reads the new state. It compares against a per-run high-water mark (and `seen_tiers`), so losing a tier and regaining it does not toast twice. `Main.qml` batches unlocks into one toast.
"Today" comes from a `Clock` so tests pin it.

### QML-visible API

| Member | Kind | Purpose |
|--------|------|---------|
| `challenges` | property (RO, `ChallengeFilterProxyModel*`) | the list the page shows — filtered by `source` / `category`, grouped by section (in progress, completed, time is up) for the page's `ListView` sections, then ordered pinned → new → closest to done, locked secrets last, completed most recent first. Carries `activeCount` / `completedCount` / `expiredCount` for the section captions |
| `source` | property (R/W, `Source`) | `All`, `BuiltIn` or `Mine`; out-of-range writes are ignored |
| `category` | property (R/W, `Category`) | `AnyCategory` (-1) or one category; out-of-range writes are ignored. Ignored on `Mine` — the chips are hidden there, so a category picked on another tab must not empty it |
| `xp`, `level`, `levelFloorXp`, `nextLevelXp` | properties (RO, `int`) | the reader level. Level *n* starts at `50 × n(n−1)/2` XP |
| `unlockedTiers` / `totalTiers`, `completedCount` / `totalCount`, `customCount`, `newCount` | properties (RO, `int`) | summary figures over every challenge, ignoring the filter |
| `currentStreak` | property (RO, `int`) | consecutive reading days ending today (or yesterday, before today's session) |
| `customPoints` | property (CONSTANT, `int`) | XP for completing a challenge of one's own |
| `genreSuggestions` / `authorSuggestions` | properties (RO, `QStringList`) | the library's most used genres / authors, for the form |
| `createChallenge(title, description, icon, metric, target, filter, endIso)` | `Q_INVOKABLE` → `bool` | stores a challenge starting today. Only the creatable metrics (`BooksFinished` … `AuthorBooks`) are accepted; `filter` is required for `GenreBooks` / `AuthorBooks` and dropped otherwise; `endIso` empty = no deadline. `false` on a blank title, `target <= 0`, an unreadable or past deadline |
| `deleteChallenge(id)` | `Q_INVOKABLE` → `bool` | drops the row and its state |
| `adjustProgress(id, delta)` | `Q_INVOKABLE` → `bool` | steps a `Manual` challenge, clamped at 0; `false` for a measured one and once its deadline has passed (a stray − must not turn a finished challenge into an expired one) |
| `setPinned(key, pinned)` | `Q_INVOKABLE` → `bool` | pins a challenge to the top. Refused for a locked secret |
| `markSeen(key)` / `markAllSeen()` | `Q_INVOKABLE` | clears the NEW badge (writes `seen_tiers`) |
| `details(key)` | `Q_INVOKABLE` → `ChallengeProgressObject` | the full row for the detail sheet — every tier, the date each was reached, `basePoints`. `valid` is false for an unknown key |
| `refresh()` | `Q_INVOKABLE` | re-measures everything |
| `challengeUnlocked(key, tier, title, icon)` | signal | a tier landed while the app was running. `title` / `icon` are only set for the reader's own challenge; QML names a built-in one from its key |
| `Source`, `Category`, `Section`, `Metric` | `Q_ENUM` | mirror the `std::uint8_t` enums in [`ChallengeDTO.hpp`](../../src/services/dto/ChallengeDTO.hpp) / [`ChallengeProgressDTO.hpp`](../../src/services/dto/ChallengeProgressDTO.hpp); `static_assert`s against `Count` catch drift |

`ChallengeListModel` roles: `key`, `customId`, `category`, `metric`, `param`,
`filter`, `title`, `description`, `icon`, `secret`, `hidden` (a secret not yet
earned), `tiers`, `tierCount`, `tiersAchieved`, `current`, `target` (the next
tier, or the last once complete), `ratio`, `points`, `nextPoints`,
`achievedOn`, `endsOn`, `daysLeft` (-1 without a deadline), `section`
(`Active` / `Completed` / `Expired`), `pinned`, `isNew`, `custom`. Like
`GoalListModel`, `setChallenges()` syncs row by row on the key instead of
resetting. Display text — titles, descriptions, hints, rank names — lives in
the [`ChallengeText`](../../qml/utils/ChallengeText.qml) QML singleton, keyed
by catalog key and metric, so the C++ side carries no strings.

### How progress is measured

[`ChallengeEvaluator`](../../src/services/challenges/ChallengeEvaluator.hpp)
digests the library once per refresh into a `ReadingHistory` — sessions sorted,
reading days, finished books dated by their **last** session (the same rule as
the statistics, see [When a book counts as finished](#when-a-book-counts-as-finished))
— and turns each metric into a *timeline*: a list of `(date, value)` steps
that never goes down. `current` is the last value; a tier is reached on the
date of the first step at or above it. That is how every tier knows its date
without anything being stored. "Best ever" measures (longest streak, best
90-day window, most pages in a session) are running maxima, so a broken streak
keeps its tier. Events with no date — a rating, a finished book with no
journal — count, but their tier has no date. A reader's own challenge measures
only inside its `starts_on..ends_on` window; one past its deadline and short
of the target is `Expired`.

Hours are local: a morning session starts 05:00–09:59, a night one 22:00–03:59;
"past midnight" is a session whose end falls on a later day than its start.

### File map

| File | Purpose |
|------|---------|
| [src/controllers/ChallengesController.hpp](../../src/controllers/ChallengesController.hpp) | Properties, enums, invokables, singleton wiring |
| [src/controllers/ChallengesController.cpp](../../src/controllers/ChallengesController.cpp) | Validation, refresh, summary, unlock detection |
| [src/models/challenges/ChallengeListModel.hpp](../../src/models/challenges/ChallengeListModel.hpp) | One row per challenge |
| [src/models/challenges/ChallengeFilterProxyModel.hpp](../../src/models/challenges/ChallengeFilterProxyModel.hpp) | Source / category filter, ordering, section counts |
| [src/services/challenges/ChallengeCatalog.hpp](../../src/services/challenges/ChallengeCatalog.hpp) | Built-in definitions, level curve |
| [src/services/challenges/ChallengeEvaluator.hpp](../../src/services/challenges/ChallengeEvaluator.hpp) | `ReadingHistory`, metric timelines, tiers, deadlines |
| [src/services/storage/ChallengeTable.hpp](../../src/services/storage/ChallengeTable.hpp) | CRUD over `challenges`, `challenge_state` |
| [src/services/dto/ChallengeDTO.hpp](../../src/services/dto/ChallengeDTO.hpp) | Stored challenge, state, metric/category enums |
| [src/services/dto/ChallengeProgressDTO.hpp](../../src/services/dto/ChallengeProgressDTO.hpp) | Measured progress + `ChallengeSection` |
| [src/qmltypes/ChallengeProgressObject.hpp](../../src/qmltypes/ChallengeProgressObject.hpp) | Q_GADGET wrapper for `details()` |

## `SettingsController`

Every user preference, each persisted to `QSettings` on write and read back in
the constructor.

### QML-visible API

| Member | Kind | Purpose |
|--------|------|---------|
| `languageModel` | property (CONSTANT) | UI language — see [i18n.md](i18n.md) |
| `fontModel` | property (CONSTANT) | UI font family |
| `themes` | property (CONSTANT, QStringList) | the valid theme ids in picker order — the single source of truth; `Theme.qml` only maps each id to a label and a palette |
| `theme` | property (R/W, string) | current id (`ui/theme`, default `defaultTheme()` = `"pink"`); an id not in `themes`, whether written or found in storage, is rejected / falls back to the default, so QML never sees an unknown id |
| `readingBackground` | property (R/W, `ReadingBackground`) | `Genre` / `CoverBlur` / `Plain` (`reading/background`, default `CoverBlur`); an out-of-range value — written from QML as an int, or found in storage — is rejected / falls back to the default. Rendered by `BookBackdrop` behind the book page's header |
| `autoOpenBook` | property (R/W, bool) | open the book's PDF in the platform viewer when a reading session starts (`reading/autoOpenBook`, default off, so "Start reading" keeps its old behaviour until the reader opts in) |
| `appVersion` | property (CONSTANT, string) | `QCoreApplication::applicationVersion()`, set in `main.cpp` from the CMake project version; the About row hides the value when it is empty |

### File map

| File | Purpose |
|------|---------|
| [src/controllers/SettingsController.hpp](../../src/controllers/SettingsController.hpp) | Properties + `ReadingBackground` enum |
| [src/controllers/SettingsController.cpp](../../src/controllers/SettingsController.cpp) | `QSettings` persistence |
| [qml/pages/settingsPage/SettingsPage.qml](../../qml/pages/settingsPage/SettingsPage.qml) | The page bound to it |

## `NavigationController`

Tiny stack-based router. Holds a `QStack<Page>`; pushing a page that
already sits below the top is rejected (no duplicate pushes). Levels enforce
hierarchy — a higher-level page replaces lower-or-equal levels on push, so
pushing `MainPage` (level 1) over `CategoryListPage` (level 2) collapses
back to the root.

### QML-visible API

| Member | Kind | Purpose |
|--------|------|---------|
| `currentPage` | property (R/W, `Page`) | top of the stack |
| `currentPagePath` | property (RO, QUrl) | qrc URL of the QML for the top page |
| `goBack()` | `Q_INVOKABLE` | pops one page; no-op if stack has 1 entry |

`Page`:

```
MainPage         = 1   level 1   qrc:/qt/qml/pages/mainPage/MainPage.qml
CategoryListPage = 2   level 2   qrc:/qt/qml/pages/categoryListPage/CategoryListPage.qml
SearchPage       = 3   level 1   qrc:/qt/qml/pages/searchPage/SearchPage.qml
GoalsPage        = 4   level 1   qrc:/qt/qml/pages/goalsPage/GoalsPage.qml
ChallengesPage   = 5   level 1   qrc:/qt/qml/pages/challengesPage/ChallengesPage.qml
ProfilePage      = 6   level 1   qrc:/qt/qml/pages/profilePage/ProfilePage.qml
SettingsPage     = 7   level 2   qrc:/qt/qml/pages/settingsPage/SettingsPage.qml
AddBookPage        = 8   level 3   qrc:/qt/qml/pages/addBookPage/AddBookPage.qml
BookDetailPage     = 9   level 3   qrc:/qt/qml/pages/bookDetailPage/BookDetailPage.qml
BookStatisticsPage = 10  level 4   qrc:/qt/qml/pages/bookStatisticsPage/BookStatisticsPage.qml
ReadingStatisticsPage = 11  level 2   qrc:/qt/qml/pages/readingStatisticsPage/ReadingStatisticsPage.qml
```

`SettingsPage` is level 2 under `ProfilePage`: it is reached from the profile
page's section list, so its back arrow has to land there rather than unwind to
the library. It is not a bottom-nav destination of its own.
`ReadingStatisticsPage` sits beside it at level 2 for the same reason; a book
opened from its in-progress card stacks on top at level 3, so that book's back
arrow returns to the statistics.

`AddBookPage` deliberately shares level 3 with `BookDetailPage`: a successful
add ends in `BookController::openBook`, and a same-level push replaces the
form instead of stacking on top of it — so `goBack` from the new book's detail
page lands on the search page, never on a filled-in form.

`BookStatisticsPage` is the only level-4 page: it is reached from the detail
page's Statistics tile and describes the book that page has open, so its back
arrow has to land back on it rather than unwind to the list.

### Wiring in QML

Top-level `Main.qml` holds a `Loader` whose `source` is bound to
`NavigationController.currentPagePath`. Anything that wants to navigate sets
`NavigationController.currentPage = …` (or calls `goBack()`).

For book detail entry the canonical path is `BookController.openBook(id)`,
not direct `currentPage = BookDetailPage` — see the section above.

### File map

| File | Purpose |
|------|---------|
| [src/controllers/NavigationController.hpp](../../src/controllers/NavigationController.hpp) | Enum + properties |
| [src/controllers/NavigationController.cpp](../../src/controllers/NavigationController.cpp) | Stack logic, page→URL mapping |
| [qml/Main.qml](../../qml/Main.qml) | `Loader.source: NavigationController.currentPagePath` |
