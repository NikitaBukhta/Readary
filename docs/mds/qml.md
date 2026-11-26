# QML structure

QML module URI: `Library`. All `.qml` files under `qml/` are bundled by
`qt_add_qml_module`, with three QML singletons (`Geometry`, `Styles`,
`Theme`) declared via `QT_QML_SINGLETON_TYPE TRUE` in CMake.
[`BookStatus`](../../src/services/dto/BookStatus.hpp) and
[`ReadingPhase`](../../src/services/dto/ReadingPhase.hpp) are also visible from
QML as Q_GADGET enum-namespaces (registered via `QML_ELEMENT`).

## Layout

```
qml/
  Main.qml                         Window root, page Loader
  pages/
    mainPage/
      MainPage.qml                 Home/dashboard
      WelcomeHeader.qml            Greeting block
      GoalCard.qml                 A random goal in progress with a progress ring, or a "set a goal" prompt; a tap opens GoalsPage
      CurrentlyReadingSection.qml  Horizontal list of "InProgress" books
      ReadingBookCard.qml          Card delegate used in the section above
      CategoriesSection.qml        Three category rows
    categoryListPage/
      CategoryListPage.qml         Vertical list per category, with search
    profilePage/
      ProfilePage.qml              Reader level + the section list, bound to ProfileController
      ProfileHeaderCard.qml        Avatar + reader level + "N books read"
      ProfileMenuRow.qml           One section row; dimmed and inert when its page does not exist yet
    goalsPage/
      GoalsPage.qml                "+" toggles NewGoalForm; current goals, then past ones — bound to GoalsController
      NewGoalForm.qml              Metric, then a Google-Calendar-style repeat: Day/Week/Month/Year × every N, start, ends never / on a date / after N times; or a one-off span
      GoalProgressCard.qml         One goal: title + period, bar + count, pace line; "⋮" delete menu, −/+ for hand-counted goals
      GoalsEmptyState.qml          No active goal: one-tap presets + "Create your own"
    challengesPage/
      ChallengesPage.qml           Level card, NEW banner, All/Built-in/Mine tabs + category chips, then in progress / completed / time is up — bound to ChallengesController
      ChallengeCard.qml            One challenge: icon tile, title + NEW / tier badge / pin, description, bar + count, deadline or completion date, −/+ for hand-counted ones
      ChallengeLevelCard.qml       Reader level ring, rank, XP to the next level, tiers / completed / streak figures
      ChallengeDetailSheet.qml     Popup: hero icon, category, progress, every tier with its date and XP, how it is counted; pin, −/+, delete
      NewChallengeForm.qml         Icon, name, what counts (9 kinds), genre/author with suggestions, target, deadline, optional note
      ChallengesEmptyState.qml     "Mine" with nothing yet: one-tap templates that prefill the form
    readingStatisticsPage/
      ReadingStatisticsPage.qml    Whole-library statistics, bound to ReadingStatisticsController.statistics; reached from ProfilePage, so it carries a back arrow
      PeriodSelector.qml           Current-period chip opening an ActionMenu of Day / Week / Month / Year / All time / Custom + the dates it covers
      BooksReadCard.qml            Books read in the period: pages gained + a two-tone bar; a tap opens that book
    settingsPage/
      SettingsPage.qml             Theme swatches, reading background, auto-open toggle, language menu, sync/privacy placeholders, version — bound to SettingsController; reached from ProfilePage, so it carries a back arrow
      SettingsRow.qml              Flat pressable row inside a settings card: title, optional subtitle and value, trailing slot, optional divider; Tab-focusable, Space/Enter activate, Button or RadioButton (`checkable`/`checked`) for accessibility
      ThemeSwatchGrid.qml          `themes` split by `palette.dark` into a light and a dark 5-column grid; each cell (swatch + label, ≥ touchTarget) is an AbstractButton/RadioButton; the swatch is the palette's primary inside a band of its background; emits picked(themeId)
      RadioMark.qml                Circle with a primary dot when `checked`
    addBookPage/
      AddBookPage.qml              Form for a hand-added book; submits to BookController.addCustomBook
      CoverPicker.qml              Tap-to-pick cover slot with a dashed placeholder (QtQuick.Dialogs FileDialog)
      PdfPicker.qml                Tap-to-pick PDF row; parses through BookController and reports the numbers back
      GenrePicker.qml              Preset genre chips plus a free-text slot behind "Other"
    bookDetailPage/
      BookDetailPage.qml           Detail page bound to BookController.currentBookData
      BookDetailHeader.qml         Back arrow + "⋮" overflow button + cover + title/author/meta + inline rating
      ReadingProgressCard.qml      Progress block + action button OR embedded ReadingProgressTimer
      ReadingProgressTimer.qml     Stopwatch (Phase enum) + end-session form; persists via BookController
      RatingsCard.qml              Two RatingTile halves separated by a divider
      RatingTile.qml               Optional label + value/total + optional StarRating row
      BookBackdrop.qml             Behind the header, per SettingsController.readingBackground: blurred cover under a scrim, a Theme.genreColor tint for the first genre, or nothing; fades into Theme.background
      BookDetailSummary.qml        Composes BookDetailHeader/ReadingProgressCard/RatingsCard/description/actions for the book overview block
      CharacterRow.qml             Avatar + name/role; PressableSurface base
      CharactersListDelegate.qml   Wrapper around CharacterRow used as the inner ListView delegate (anchored side margins)
      CharactersListHeader.qml     "Characters" title + "+ Add" — used as ListView.header
      ReadingHistorySection.qml    ListView of finished reading sessions as a timeline (header + rows + paging toggle); collapses when the book was never read
      ReadingHistoryListHeader.qml "Reading history" title — used as ListView.header
      ReadingHistoryDelegate.qml   Wrapper around ReadingHistoryRow used as the inner ListView delegate (anchored side margins)
      ReadingHistoryRow.qml        Timeline dot on a rail + stamp / page range + delta / duration / delete tile
      BookGenreTags.qml            Flow of TagPill for genres, sits below the characters ListView
    bookStatisticsPage/
      BookStatisticsPage.qml       Per-book statistics, bound to BookStatisticsController.statistics
      BookProgressChart.qml        Canvas line chart of the page reached per session
  components/                      Reusable widgets, grouped by role
    base/                          The chassis everything else is built on
      SurfaceCard.qml              Rectangle + radius.lg + Theme.surface + MultiEffect shadow
      PressableSurface.qml         SurfaceCard + MouseArea + signal clicked + readonly pressed alias
      PaddedCard.qml               SurfaceCard with contentPadding and auto implicit size
      TouchTarget.qml              Item wrapping content with positive padding + click area
      DashedOutline.qml            Canvas-painted dashed rounded outline for an empty slot
      IconGlyph.qml                Emoji/glyph or image renderer; collapses to 0×0 when empty; `tinted` colorizes the emoji SVG
    buttons/
      PrimaryButton.qml            PressableSurface in primary fill, pill, opacity press feedback
      SecondaryButton.qml          PressableSurface in primarySoft fill, pill, primary content
      ActionButton.qml             PressableSurface with icon + label, surface fill, primarySoft tint on press
      IconButton.qml               Circular PressableSurface (radius=width/2); pressedColor defaults to restColor
      TextButton.qml               TouchTarget with a single Text — used for Cancel / "+ Add" style links
      FilterButton.qml             Funnel button that opens FilterSheet; shows the active-criteria count
    input/
      AppSearchField.qml           Pill-shaped text field with magnifier glyph
      ChoiceRow.qml                Equal-width FilterChips, one of which is `current`; emits picked(value)
      ToggleSwitch.qml             Pill on/off AbstractButton; the caller owns `checked` and flips it in onClicked (mouse, Space); CheckBox role for accessibility; off track is Theme.textMuted
      NumberStepper.qml            − value + between `from` and `to`; the form's "every N" and "N times"
      SegmentTabs.qml              Horizontally scrollable pill tabs, the selected one filled with Theme.primary; emits picked(value)
      FormField.qml                FieldLabel + filled input box; single-line or multiline, optional digits-only
      FieldLabel.qml               Caption above a form input
      RangeField.qml               From/to numeric pair used by the filter sheet (pages, year, rating)
      StarRating.qml               Row of ★/☆ glyphs with rounded fill against value
    display/
      SectionHeader.qml            "Title + trailing badge" header; titleSize steps it down inside a card
      StatColumn.qml               A figure over its caption; the statistics cards stack three across
      TagPill.qml                  Pill-shaped genre/tag label
      FilterChip.qml               Selectable chip for one filter value
      StatTile.qml                 IconGlyph over a StatColumn, three across the top of a statistics page; `iconTinted` (default true) tints the emoji to the accent
      ReadingSpeedCard.qml         Slowest / average / fastest pages per hour
      PagesBarChart.qml            Bar chart of pages per bucket, one caption per bar
      BooksCurveChart.qml          Canvas area curve of a count per bucket, one caption per point
      ChartCaptions.qml            The caption row under both charts; thins itself past Geometry.chart.maxBarLabels and reports `dense`
    feedback/
      ProgressBar.qml              Linear bar (track + fill); height defaults to Styles.progressBar.sm; optional `startProgress` draws the part already behind subdued
      ProgressRing.qml             Canvas-based circular progress
      LoadingSpinner.qml           Indeterminate spinner shown while an online search is in flight
      Toast.qml                    Transient message banner anchored under the window top
      ToastService.qml             Singleton: the queue Toast renders; call `ToastService.show(text)`, or `show(text, emoji)` to replace the "!" badge with an emoji
    lists/
      BookListRow.qml              Vertical-list book row (cover + meta)
      CategoryRow.qml              "Want to read 4 books >" row
      PagedListToggle.qml          Show less / Show more pair for any model exposing canHide/canLoadMore — used as ListView.footer; centered, hidden when nothing to do
    navigation/
      BottomNavBar.qml             5-item nav bar driven by NavigationController
      BottomNavItem.qml            Single nav item
    overlays/
      ConfirmDialog.qml            Yes/no confirmation over a dimmed backdrop
      FilterSheet.qml              Bottom sheet of filter criteria, bound to BookFilterController
      DateRangeSheet.qml           Month calendar for picking a from..to range; ISO text in and out
      ActionMenu.qml               Dropdown of actions behind a "⋮" button; items are plain objects supplied by the caller
  theme/
    Theme.qml                      Singleton: the 10 themes, forwards the current palette's colors + global tokens (starColor, inkOnDark, …)
    palettes/
      PaletteBase.qml              The palette type: every colour slot + `dark`
      light: Pink, Yellow, Green, Blue, Purple · dark: Black, Navy, Velvet, Forest, Plum (…Palette.qml, each a PaletteBase)
  utils/
    Geometry.qml                   Singleton: spacing/radius/size/chart sub-specs
    Styles.qml                     Singleton: font sizes, weights, elevation, opacity, duration, progressBar
    Format.qml                     Singleton: locale-aware duration (h/m/s), K/M-suffixed compact numbers, entry stamp formatting, and the `blank` dash for a value that does not exist
    ChallengeText.qml              Singleton: every challenge's title / description / hint by catalog key and metric, category and rank names, tier numerals, medal colours
```

Sub-folders are for humans only — `qt_add_qml_module` registers every `.qml`
under `qml/` into the one `Library` module URI by its file name, so a component
is still used as `SurfaceCard { }` after `import Library`, wherever it sits.
Moving a component between folders needs no import changes; only the page URLs
in [`NavigationController`](../../src/controllers/NavigationController.cpp)
name a path.

## Base components

These are the chassis used to build every card / button on the detail page
(and elsewhere). Once you understand them the page-specific files are short.

### `SurfaceCard`

```qml
Rectangle {
    radius: Geometry.radius.lg
    color: Theme.surface
    layer.effect: MultiEffect { /* shadow with overridable offset/blur */ }
}
```

Two override knobs: `shadowOffset` (default `Styles.elevation.cardOffset`)
and `shadowBlur` (default `Styles.elevation.cardBlur`). Use
`Styles.elevation.subtleOffset/Blur` for low cards (`ActionButton`,
`CharacterRow`), `heroOffset/Blur` for the cover.

**Effects need the GPU.** The software renderer (the fallback when no
hardware backend works — see `GraphicsBackend` in architecture.md) cannot run
shaders, and an item whose `layer.effect` is a `MultiEffect` renders *blank*
there. Every effect layer is therefore gated with
`layer.enabled: GraphicsInfo.api !== GraphicsInfo.Software`, so shadows,
masks and icon tinting are simply dropped; `BookBackdrop` shows the genre tint
instead of the blurred cover. Do the same for any new effect.

### `PressableSurface : SurfaceCard`

Adds `MouseArea` + `signal clicked` + `readonly property alias pressed:
pressArea.pressed`. Press feedback via swapping `restColor` ↔ `pressedColor`
on the chassis. The `pressed` alias lets subclasses (like `PrimaryButton`)
build their own feedback (e.g. content opacity).

### `PaddedCard : SurfaceCard`

Adds `property real contentPadding: Geometry.spacing.xl` and uses an inner
`Item { anchors.fill: parent; anchors.margins: contentPadding }` exposed via
`default property alias content`. Auto-computes the card's `implicitWidth /
implicitHeight` from the **first** child's implicit size + `2 *
contentPadding`. Safe with `anchors.fill: parent` on the child because
`Layout.implicitHeight` is derived from Layout's children, not from
Layout's actual height.

Use this for cards that wrap a single Layout (RatingsCard,
ReadingProgressCard). For chassis used by buttons (PressableSurface descendants)
stay on `SurfaceCard` — they need MouseArea on the chassis, not inside the
content `Item`.

### `TouchTarget`

```qml
Item {
    default property alias content: container.children
    property int padding: Geometry.spacing.sm
    signal clicked
    // implicit size = first-child implicit + 2 * padding
    // MouseArea fills the whole expanded area
}
```

Wraps a small icon/text in a click area larger than the icon itself.
Used for the back-arrow in `BookDetailHeader` and the "+ Add" link inline
in `BookDetailPage`'s ListView header. Replaces the older "negative-margin
MouseArea" pattern.

### `PrimaryButton : PressableSurface`

Pill-shaped action button: `restColor: Theme.primary`, pill radius, content
opacity dimmed on press (so the shadow stays full). Used inside
`ReadingProgressCard` for the Continue/Read again/Start reading button and
inside `ReadingProgressTimer` for the Save action.

### `SecondaryButton : PressableSurface`

Pill-shaped, but with `restColor: Theme.primarySoft` and primary-coloured
content. Visual middle ground between `PrimaryButton` and `ActionButton`.
Used for «End session and save progress» in `ReadingProgressTimer`.

### `ActionButton : PressableSurface`

Surface-coloured button with icon + label: `pressedColor:
Theme.primarySoft`. Used for PDF / Statistics / Favorite on the detail page.

### `IconButton : PressableSurface`

Circular icon-only button (`radius: width / 2`). `pressedColor` defaults to
`restColor` (binding) — press feedback flows through `opacity` so caller
overrides only `restColor`/`iconColor`. Used for the play/pause and reset
controls inside `ReadingProgressTimer`.

### `TextButton : TouchTarget`

A `Text` inside a `TouchTarget` with `padding: Geometry.spacing.md`. Caller
sets `label`, `labelColor`, `labelSize`, `labelWeight`. Used for muted
"Cancel" actions and primary-coloured "+ Add"-style links — anywhere a
button without chrome is needed.

## Pages

### `Main.qml`

```qml
ApplicationWindow {
    Loader {
        id: pageLoader
        anchors.fill: parent
        source: NavigationController.currentPagePath
    }

    Component {
        id: bottomNavBarComponent
        BottomNavBar { Layout.fillWidth: true }
    }
    footer: Loader {
        id: bottomNavBarLoader
        sourceComponent: bottomNavBarComponent
    }

    readonly property var _retranslatableLoaders: [pageLoader, bottomNavBarLoader]
    Connections {
        target: SettingsController.languageModel
        function onCurrentChanged() {
            for (let i = 0; i < root._retranslatableLoaders.length; ++i) {
                root._retranslatableLoaders[i].active = false;
                root._retranslatableLoaders[i].active = true;
            }
        }
    }
}
```

Two things going on here:

- `pageLoader` swaps in whichever page corresponds to
  `NavigationController.currentPage` — this is the standard router pattern.
- `bottomNavBarLoader` wraps `BottomNavBar` in its own `Loader`, even though
  the nav bar is static, so the same `active = false → true` toggle that
  refreshes the page works for the footer too.

Why the toggle: `QQmlEngine::retranslate()` is called from the C++ side
whenever `LanguageModel.currentChanged` fires (queued), and it refreshes
*direct* `text: qsTr("…")` bindings. It does **not** reliably re-evaluate
`qsTr()` calls nested inside object literals stored in `var` properties
(e.g. `BottomNavBar._navItems`), and it sometimes leaves the active page
behind a `Loader` stale until you navigate away and back. Toggling
`active` releases the loaded item and re-instantiates it from the same
`source` / `sourceComponent` — every `qsTr()` re-evaluates against the
*already-installed* new `QTranslator`, so the UI snaps to the new
language without further plumbing.

To wire a new translatable subtree, add its `Loader` to
`_retranslatableLoaders` — the handler picks it up automatically.

Full pipeline (Python `translate` command, `LanguageModel`,
`SettingsController` façade, runtime hooks): see [i18n.md](i18n.md).

### `MainPage.qml`

Vertical scroll. Layout (top → bottom):

1. `WelcomeHeader` — greeting + app title.
2. `AppSearchField` — bound two-way to `BookController.searchModel.searchQuery`.
3. `GoalCard` — `GoalsController.featuredGoal` (a random goal still in
   progress, never a reached one) as title, `current/target` and a ring;
   with none in progress it turns into a "set a goal" prompt. A tap opens
   `GoalsPage`. On open the page calls `GoalsController.refresh()` — a goal
   rolls over at midnight — then `shuffleFeaturedGoal()`, so each visit to
   the library can show a different goal while refreshes in between leave
   it alone.
4. `CurrentlyReadingSection` — bound to
   `BookController.getSortFilterProxyForKind(BookController.InProgress)`.
   Horizontal list of `ReadingBookCard`. Tapping a card calls
   `BookController.openBook(model.bookId)`.
5. `CategoriesSection` — three categories. On click: sets
   `BookController.activeKind = categoryId` and
   `NavigationController.currentPage = NavigationController.CategoryListPage`.

### `CategoryListPage.qml`

Vertical list page. Header (back arrow + title), subtitle "%n book(s)",
`AppSearchField` bound to the shared `searchModel`, then `ListView` whose
delegate `BookListRow` calls `BookController.openBook(model.bookId)` on
tap.

### `AddBookPage.qml`

Reached from the "+ Add your own" link on the search page, next to the result
count. Header (back arrow + title), then a `Flickable` holding a `CoverPicker`,
seven `FormField`s (title, author, year, publisher, page count, ISBN,
description), a `PdfPicker`, a `GenrePicker` and the submit `PrimaryButton`.

- Nothing is bound two-way. `_submit()` reads each field's `value` into a
  `QVariantMap` keyed by SQL column names and hands it to
  `BookController.addCustomBook`, which validates. On failure the page toasts
  `BookController.errorMessage`; on success the controller opens the new book,
  which swaps this page out — so the detail page *is* the confirmation and no
  QML runs after the call. See
  [controllers.md](controllers.md#bookcontroller) for the field keys.
- The page holds no reset path: it lives behind `Main.qml`'s page `Loader`, so
  leaving and coming back builds a fresh, empty form.
- `CoverPicker` stores a local file URL straight into `coverUrl`; `Image`
  loads it the same as a remote cover, and an empty pick falls back to the
  usual 📖 placeholder.
- `GenrePicker` chips show translated labels but contribute untranslated ids
  (`"Fantasy"`, `"Sci-Fi"`, …) — rows in the `genres` table are
  language-independent keys shared with imported books, so a translated label
  must never reach storage. "Other" reveals a `FormField` whose raw text is
  appended as-is.
- `PdfPicker` calls `BookController.stagePdf()` on pick and re-emits the result
  as `parsed(info)`; the page pushes those values into the title, author and
  page-count and ISBN fields through `FormField.setValue`, and the rendered first page
  into `CoverPicker.previewUrl`. That is **display only** — the controller
  applies the same override again when it stores the book, so the rule holds
  even if QML never showed it. The trash tile emits `cleared()` and drops the
  staged file via `clearStagedPdf()`, which the page uses to clear the preview.
- `CoverPicker` keeps the two apart: `imageUrl` is what the user picked and what
  the form submits, `previewUrl` is the PDF's first page and wins for display —
  matching the controller, which lets the PDF override a hand-picked cover on a
  custom book. The preview arrives as a `data:` url because the stored cover has
  no file until the book has an isbn to be named after.

### `BookDetailPage.qml`

Bound to `BookController.currentBookData` (a `bl::qmltypes::BookDTOObject`
Q_GADGET — wrapper that inherits from the plain `BookDTO` data struct
and adds Q_PROPERTY aliases plus the detail-only `genres` field). Caches
the gadget once into `_book` and child sections read its members
directly. (Characters are NOT in `_book` — they're owned by a separate
model, see below.)

The page is an outer `Flickable` (single scroll surface) holding a
`ColumnLayout` with four top-level sections: a `BookDetailSummary`
(everything about the book), a `ReadingHistorySection`, a focused
`ListView` for the character rows, and a `BookGenreTags` `Flow`. The
character `ListView`'s only job is the rows — `header` is a
`CharactersListHeader` ("Characters" title + "+ Add"), `footer` is a
`PagedListToggle` (Show less / Show more), `delegate` is
`CharactersListDelegate`. It runs with
`interactive: false` and `implicitHeight: contentHeight` so the outer
`Flickable` owns the scroll; the C++-side model already caps `rowCount`
at `_visibleCount` (5 by default), so only the buffered rows
instantiate.

The character model is `BookController.charactersModel`
([`BookCharactersModel`](../../src/models/books/details/BookCharactersModel.hpp)) —
a `QAbstractListModel` that pulls all rows for the current book in one
SQL query and exposes them in pages of 5 via internal `_visibleCount`.
The `PagedListToggle` buttons are bound to `canHide` / `canLoadMore`
and call `hide()` / `loadMore()`; each click does the matching
`beginInsertRows`/`endInsertRows` (or remove pair) on the changed page —
no SQL, no model reset, no scroll jump.

Layout (top → bottom, all inside the page-level Flickable's ColumnLayout):

**1. `BookDetailSummary`** (single component, contents in order):
1.1. `BookDetailHeader` — back arrow, cover (`SurfaceCard` with hero shadow),
     title/author/meta (`%n page(s)` plural), optional star rating row.
1.2. `ReadingProgressCard` — progress block (Progress label, % indicator,
     `ProgressBar`, "X of N pages") visible only when `pagesTotal > 0`.
     Below it, **either** the `PrimaryButton` (visible when timer is
     `Stopped`) whose label is computed by `BookDetailSummary` from
     `status` — `BookStatus.Finished` / `InProgress` / default →
     `Read again` / `Continue reading` / `Start reading` — **or** the
     `ReadingProgressTimer` (visible when timer is active). The two
     never co-exist.
1.3. `RatingsCard` — two `RatingTile`s separated by a HiDPI-aware divider
     (`Math.max(1, Math.ceil(Screen.devicePixelRatio))`). Left: user's
     rating with stars (decimals: 0). Right: global rating without stars
     (decimals: 1). Each tile shows "Not rated" when `value <= 0`.
1.4. Description — header + body text, hidden when description is empty.
1.5. Three `ActionButton`s: Want to read / Want to buy as a pair, then
     Statistics spanning both columns. The PDF actions and the book
     deletion are **not** here — they live in the overflow menu below,
     because each of them only applies to some books and a grid of
     half-disabled tiles reads worse than a short menu.

**The overflow menu.** `BookDetailHeader` carries a "⋮" `TouchTarget` at the
right of its back-arrow row, shown only when `hasMenu` (the page passes
`_menuActions.length > 0`, so there is never an empty menu to open). The page
owns the `ActionMenu` next to its dialogs and builds `_menuActions` from the
book's state:

| Entry | Present when |
|-------|--------------|
| Open PDF | the book has a `pdfPath` |
| Attach PDF / Replace PDF | `pdfSource !== PdfSource.Server` — a catalog-supplied file is the book's, not the user's |
| Remove PDF | `pdfSource === PdfSource.User` |
| Delete book | `isCustom`; drawn under a divider |

`_runMenuAction(id)` routes the ids: open goes straight to
`BookController.openCurrentBookPdf()` (toasting on failure), attach opens a
`FileDialog`, and both removals go through a `ConfirmDialog` first. Deleting
the book also stops the reading timer, so a running session is not flushed
back to the cache under a dead ISBN, then calls
`BookController.deleteCurrentBook()` and `NavigationController.goBack()`.

**2. `ReadingHistorySection`** — the `reading_sessions` journal for the
current book, newest first, bound to `BookController.readingHistoryModel`
([`ReadingHistoryModel`](../../src/models/books/details/ReadingHistoryModel.hpp)):
- `header`: `ReadingHistoryListHeader` — "Reading history" title.
- `delegate`: `ReadingHistoryDelegate` over `ReadingHistoryRow` — a timeline
  dot on a vertical rail, the `d MMM, HH:mm` stamp, `p. from → to` with a
  `· +N` pages delta (hidden when the session gained no pages), the duration,
  and a delete tile. Stamps and durations come from the `Format` singleton
  (`qml/utils/Format.qml`).
- `spacing: 0` — deliberate: each row paints its own slice of the rail, so any
  gap would break the line. The rail's ends are trimmed by
  `railAbove: index > 0` / `railBelow: index < count - 1`.
- `footer`: `PagedListToggle` — same five-at-a-time paging as the characters
  list, backed by the same `canHide` / `canLoadMore` contract.
- The whole section is `visible: totalCount > 0`, so a book that was never
  read shows nothing (a `ColumnLayout` drops invisible items entirely).
- The delete tile only asks: the row emits `deleteRequested(sessionId)`, the
  section forwards it, and `BookDetailPage` confirms through a `ConfirmDialog`
  before calling `BookController.deleteReadingSession`. The id travels as a
  `string` the whole way — a QML signal cannot declare `qint64` and an `int`
  would clip it.

**3. Characters `ListView`** (focused — only the rows live here):
- `header`: `CharactersListHeader` ("Characters" title + "+ Add" button).
- `delegate`: `CharactersListDelegate` over `BookController.charactersModel`
  (the model exposes the first 5 rows, the rest stay buffered in C++).
- `footer`: `PagedListToggle` — centered "Show less" (visible while
  `canHide`) and "Show more" (visible while `canLoadMore`); each click
  shrinks/expands the model's visible window by one page.
- `interactive: false`, `implicitHeight: contentHeight` so the page's
  outer `Flickable` owns the scroll.

**4. `BookGenreTags`** — `Flow` of `TagPill`, hidden when empty.

Status semantics: see [`BookStatus`](../../src/services/dto/BookStatus.hpp).
The page references `BookStatus.Finished` / `InProgress` directly — the
component (`ReadingProgressCard`) takes `actionLabel: string` and stays
ignorant of status meaning.

### `BookStatisticsPage.qml`

Reached from the Statistics tile in
[`BookDetailSummary`](../../qml/pages/bookDetailPage/BookDetailSummary.qml),
which only emits `statsRequested`; the page above it sets
`NavigationController.currentPage = BookStatisticsPage`. Level 4, so the back
arrow lands on the detail page it came from. Everything on it describes the
one book that page has open — the page itself never names a book, it only
reads `BookStatisticsController.statistics`
(see [controllers.md](controllers.md#bookstatisticscontroller)).

`Component.onCompleted` calls `BookStatisticsController.refresh()`. The page
is rebuilt behind `Main.qml`'s `Loader` on every open while the controller's
figures are not, and the weekly buckets are relative to *today* — without the
refresh, a set computed last week would still be on screen. The controller
stays silent when the recomputed figures are unchanged, so the usual case
costs one query and no relayout.

The cards are inset once by the content `ColumnLayout`, not per card.

Layout (top → bottom, inside a page-level `Flickable`):

1. Three `StatTile`s in a row — pages read, reading time
   (`Format.duration`), average pages per hour. Each is an `IconGlyph` over a
   `StatColumn`. A value that does not exist yet shows `Format.blank` rather
   than a zero.
2. Either one muted card or the three below it, on
   `BookStatisticsController.hasData` — three separate "no data" lines read
   worse than one. `PagesBarChart` keeps its own empty line (`emptyText`) for
   the case that still happens *with* data: a book not read this week.
3. `PagesBarChart` — one bar per bucket, `Layout.fillWidth` so they share
   the card evenly. Heights scale against the week's own peak, not the book's
   total: the shape of the week is what the card is for. Every day that was
   read carries its page count just above its bar, which is why the plot
   reserves a label's worth of headroom — measured off a `TextMetrics`, not a
   constant, so it follows the app font. A day with nothing read has no bar,
   so it gets no number either. The chart renders however many buckets it is
   handed and takes the week length from `values.length`; the calculator owns
   the "always seven" guarantee, by bucketing over `StatisticsPeriods::week()`. The page hands in `labels` too — the locale's
   weekday names from `Qt.locale().dayName()`, which counts from Sunday while
   the buckets start on Monday, hence the `(i + 1) % 7`. The caption row is
   `ChartCaptions`: past `Geometry.chart.maxBarLabels` buckets it reports
   `dense`, the numbers over the bars go, the bar spacing narrows, and only
   every n-th caption stays — spilling over its narrow column rather than
   eliding to "…".
4. `ReadingSpeedCard` — slowest / average / fastest pages per hour, three
   `StatColumn`s with the average picked out in `Theme.primary`. It takes
   `hasSpeed` rather than testing the numbers: a measured 0 p/h and "nothing
   was ever timed" are both `0.0`, and only the first should print as `0`.
5. `BookProgressChart` — a `Canvas` line chart of the page reached at the end
   of each session, x = session ordinal.

All three cards head themselves with a `SectionHeader` at
`Styles.fontSize.title`.

**Inside `BookProgressChart`.** The `Canvas` paints no text at all: it takes a
CSS font string, and the only family this app exposes is `Theme.fontFamily` —
the bundled emoji face, which carries no digits, so ticks drawn with it came
out blank. Every label is a `Text` item positioned off the same shared
plot-rect properties (`_plotLeft`, `_plotBottom`, `_xAt`, `_rowY`) the paint
routine uses, so the two cannot drift apart. The colours are `readonly`
properties with `requestPaint()` handlers, the way `ProgressRing` does, so a
theme switch repaints.

Numbers alone do not say what they measure, so the card carries a `subtitle`
and an axis caption in each gutter — `valueAxisCaption` rotated -90 down the
left, `stepAxisCaption` centred under the tick numbers.
`Geometry.chart.axisGutterLeft` / `axisGutterBottom` are sized for tick
labels **plus** a caption. The plot rect is inset on the right by the marker
radius and on top by half a label so the newest point and the peak tick are
not sliced by the canvas edge, and the grid is stroked **over** the filled
area — with two sessions the fill covers most of the plot and would bury it.

Hovering near the curve raises a tooltip over the nearest point with the page
it stands for; tapping pins it, which is the only half that works on a touch
screen. Points are matched on **x alone**, within
`Geometry.chart.pointHitRadius` — the reader aims at a column of the chart,
not at a 4px dot. The bubble is a `Popup` with `closePolicy: CloseOnEscape |
CloseOnPressOutside`, so Controls owns press-anywhere dismissal and the
escape key, the same mechanism `ActionMenu`, `ConfirmDialog` and `FilterSheet`
use. It is clamped inside the plot so the newest session's tooltip does not
hang off the card, and flips below the marker when the point sits too high to
fit above.

There is no "books per month" chart here on purpose: this page is scoped to
one book, and a month-by-month count of *books* belongs to a library-wide
statistics page that does not exist yet.

Chart dimensions live in `Geometry.chart` (plot heights, axis gutters, point
and hit radii, grid rows and dash, `maxAxisLabels`) so neither chart carries a
raw number. Tokens that already existed are reused rather than restated —
`Geometry.radius.xs` for the bar corners, `Geometry.size.borderWidth` for the
grid stroke.

### `GoalsPage.qml`

Bottom-nav destination (level 1). Bound to `GoalsController` only
([controllers.md](controllers.md#goalscontroller)); calls `refresh()` on open.
Layout, top → bottom:

1. Header — "Goals" + a round `IconButton` "+" that rotates to "×" while
   `NewGoalForm` is open.
2. `NewGoalForm` — the metric `ChoiceRow` (Books / Pages / Time / Custom,
   with a title field for Custom), then the repeat, modelled on Google
   Calendar's custom recurrence: Day / Week / Month / Year / Once. A
   recurring choice shows "every N" with a `NumberStepper`, the start date
   (today unless changed) and Ends — Never / On a date / After N times. Once
   is a one-off span. Every date goes through `DateRangeSheet`; a single tap
   and Apply picks one day. Under the amount, a one-line summary ("Every 2
   weeks · from 14 Apr · 5 times") and a pace hint ("About 7 pages a day")
   show what is about to be saved. "Create goal" stays disabled until the
   input would pass `createGoal`'s own validation.
3. `GoalsEmptyState` — only without an active goal and with the form closed:
   three presets that create a goal in one tap, and "Create your own".
4. "Current goals" — a `GoalProgressCard` per active row: 🎯 (✅ once done),
   the title from `Format.goalTitle`, the period from `Format.goalPeriod`
   ("April 2026", "13 Apr – 19 Apr", "2026"), a thick `ProgressBar` and
   `current/target` (time goals through `Format.duration`), then a pace line
   coloured by `Theme.positive` / `Theme.caution` — "Behind pace · 21 pages a
   day" says what closes the gap, not only that there is one. Hand-counted
   goals get −/+ `IconButton`s instead of the days-left caption. "⋮" opens an
   `ActionMenu` with Delete, confirmed by a `ConfirmDialog`.
5. "Past goals" — custom-span goals whose dates have passed, dimmed.

Both sections are two `Repeater`s over the one `GoalListModel`, each hiding
the other's rows; the model already orders active before archived.

### `ChallengesPage.qml`

Bottom-nav destination (level 1). Bound to `ChallengesController` only
([controllers.md](controllers.md#challengescontroller)); calls `refresh()` on
open. It is deliberately not a second goals page: nothing here has a period
or a pace — it is a collection of achievements over the whole history.
Layout, top → bottom:

1. Header — "Challenges" + a round "+" that toggles `NewChallengeForm`.
2. `NewChallengeForm` — icon grid, a name, *what counts* as `FilterChip`s
   (Books, Pages, Time, A genre, An author, Genre variety, Author variety,
   Streak, By hand), a genre / author field with the library's most used ones
   as chips, the target, a deadline (None / A week / A month / 3 months / a
   date from `DateRangeSheet`) and an optional note. A preview line reads the
   challenge back through `ChallengeText.description`. Creating switches the
   tab to Mine.
3. `ChallengeLevelCard` — a `ProgressRing` round the level number, the rank
   name, XP and what is left to the next level, then tiers unlocked /
   completed / current day streak.
4. A NEW banner while `newCount > 0`; "Got it" calls `markAllSeen()`.
5. `SegmentTabs` All / Built-in / Mine (with the count), and — except on
   Mine — a scrollable row of category `FilterChip`s. Both write straight to
   the controller's `source` / `category`.
6. `ChallengesEmptyState` on Mine with nothing yet — templates that prefill
   the form rather than create blindly (one uses the library's top genre).
7. "In progress", "Completed" and "Time is up" — the cards are a `ListView`
   over the proxy with `section.property: "section"` (the proxy sorts by
   section first), and items 2–6 are its `header`. A `ListView` builds only
   the cards on screen: the first cut used three `Repeater`s in a `Flickable`,
   each instantiating every row and hiding two thirds, and ~100 shadowed cards
   made the page take over two seconds to open. For the same reason the form,
   the empty state, the detail sheet, the delete dialog and a card's −/+
   buttons sit behind `Loader`s and are built only when shown.

A `ChallengeCard` follows the reference design — tinted icon tile, title,
description, thick bar and `current/target` — and adds the NEW badge, the
highest tier reached as a medal-coloured numeral, a 📌 when pinned, the
deadline or completion date, and −/+ for a hand-counted challenge. A secret
not yet earned shows 🔒 "Secret challenge" and no numbers. A tap opens
`ChallengeDetailSheet`, which also marks the challenge seen.

Unlocks surface anywhere in the app: `Main.qml` listens to
`challengeUnlocked`, collects what lands in one refresh for
`Styles.duration.normal`, and shows a single 🏆 toast ("… and 2 more").

### `ReadingStatisticsPage.qml`

`BookStatisticsPage` one level up: the same charts over the whole library, for
a period the reader picks. Reached from the "Reading statistics" row of
`ProfilePage`; level 2, beside `SettingsPage`, so its back arrow lands on the
profile. It reads only `ReadingStatisticsController`
(see [controllers.md](controllers.md#readingstatisticscontroller)) and calls
`refresh()` on open for the same reason the per-book page does — every period
but Custom is relative to today.

It shares `StatTile`, `PagesBarChart` and `ReadingSpeedCard` with the
per-book page; they, `BooksCurveChart` and `ChartCaptions` live in
`components/display/` because more than one page uses them. Layout, top →
bottom:

1. `PeriodSelector` — one `FilterChip` naming the current period ("Month ▾")
   with the dates it covers beside it. Tapping the chip opens an `ActionMenu`
   of the six periods, the current one highlighted (`selected`). All time
   shows no dates: its range only frames the chart, and naming it would
   suggest the figures stop there. Picking a period writes
   `ReadingStatisticsController.period`; Custom instead opens the
   `DateRangeSheet` and switches only once a range is applied, so it stays
   pickable while selected — that is how the dates are changed.
2. Three `StatTile`s — books finished, reading time, average pages per hour,
   all for the period.
3. One muted card when `hasData` is false, otherwise the cards below. The
   period chip hides with them: with an empty library there is nothing to filter.
4. `PagesBarChart` — pages per bucket.
5. `BooksCurveChart` — books finished per bucket, hidden by the hour: over a
   single day it is a flat line with at most one bump. Each bucket owns an
   equal column and its point sits at the column's centre, so the curve stays
   in line with the captions the way the bars do. Segments are cubics whose
   two control points share the x halfway between the buckets, which eases
   through every point and never overshoots — a bucket with nothing finished
   stays on the baseline. A single bucket is drawn as a dot. Like
   `BookProgressChart`, the `Canvas` paints no text; the counts above the
   points are `Text` items. It thins out past `maxBarLabels` like the bars.
6. `ReadingSpeedCard` — slowest / average / fastest session in the period.
7. `BooksReadCard` — the per-book page draws one book's progress curve;
   across the library the question is which books the period moved and how
   far. One row per book read in it (see
   [controllers.md](controllers.md#progress-by-book)): the name, `+N` pages in
   primary — hidden at zero, where a "+0" would read as a slump — and
   `toPage / totalPages`. The `ProgressBar` gets `startProgress` at
   `fromPage`, so the part already behind before the period is drawn at
   `Styles.opacity.subdued` and what the period added in full colour; the
   gained part reaches back one radius under the subdued one, so the two meet
   with a rounded head rather than a seam. A row that gained nothing — a
   never-timed book in all time — passes no `startProgress` and shows its
   position as a plain bar, and `ProgressBar` hides its fill whenever there is
   nothing past `startProgress` to draw. A book of unknown length shows its
   page and an empty bar. A tap emits `bookClicked(isbn)` and the page calls
   `BookController.openBook`, which stacks the detail page on top — its back
   arrow returns here. An empty period keeps the card and says so, rather
   than dropping it from the page.

**Captions.** Both charts take one caption per bucket, built once by the page
from the bucket parts and the controller's `Granularity`: the hour or the day
of the month as a bare number, weekday names when a range is a week or less,
month names by the month — the one-letter `Locale.NarrowFormat` past six of
them, since a year of short names overruns the card, with January printing
its year when the series crosses one — and the year by the year. Bucket dates
arrive as parts and range ends as ISO text. The ISO helpers live in `Format`,
shared with `DateRangeSheet`: `isoDate(y, m, d)`, `dateOfIso(iso)` — a
local-midnight `Date`, since `new Date("2026-03-04")` would be read as UTC
midnight — and `dateRange(fromIso, toIso)`, the one "d – d" caption both
the page and the sheet print.

**`DateRangeSheet`** (`components/overlays/`) is a `Popup` like
`ConfirmDialog`, around a `MonthGrid` + `DayOfWeekRow` from
`QtQuick.Controls`, both following the locale's first weekday. The first tap
sets the start, the second the end (either order), a third starts over; a
single tapped day applies as a one-day range. The selection is held as
ISO `"yyyy-MM-dd"` text: it compares correctly as a plain string, carries no
time of day, and is what the controller takes, so nothing is converted until
display. The delegates read the grid's `day`/`month`/`year` roles rather than its `date`
for the same time-zone reason. `MonthGrid` sizes its cells from its own
height, so it is given six rows' worth explicitly — without that it collapses
to nothing. The page preselects the range on screen, except for all time.

### `ReadingProgressTimer.qml`

Stopwatch over the current reading session. State machine driven by the
[`ReadingPhase`](../../src/services/dto/ReadingPhase.hpp) Q_GADGET enum:
`Stopped` → idle (timer hidden, action button shown), `Running` → ticking,
`Paused` → frozen but visible.

Key behaviours:

- **Tick loop** — internal `Timer { interval: 1000; running: phase ===
  Running }` increments `seconds`.
- **Persistence** — on `Component.onCompleted` the timer captures
  `BookController.currentBookIsbn` into `_bookIsbnAtCreation` and pulls saved
  state via `BookController.takeReadingSession(_bookIsbnAtCreation)`. A
  second `Timer { interval: 5000 }` flushes `(seconds, phase)` to
  `ReadingSessionCache` while running, so a non-graceful shutdown loses at
  most 5s. `Component.onDestruction` does a final save (or clear when
  Stopped). See [database.md → ReadingSessionCache](database.md#readingsessioncache-qsettings).
  **`_bookIsbnAtCreation` is a `string`, not a number**: a 13-digit ISBN
  passed through a `qint64` QML invokable parameter silently arrives as `0`
  on the C++ side (reads out of a `qint64` Q_PROPERTY are fine — only the
  invokable-argument direction breaks), which previously made restore a
  no-op. Capture and pass the ISBN as a string; `BookController` parses it
  back to `qint64`.
- **Confirm form** — tapping "End session and save progress" opens an
  inline form (`Where did you stop?` + page-number `TextField` + Cancel
  / Save). Open auto-pauses if currently Running and remembers
  `_phaseBeforeConfirm`; Cancel restores it; Save emits
  `endSessionConfirmed(pageNumber, durationSeconds)` and resets to
  Stopped.
- **Wiring on save** — `ReadingProgressCard.onEndSessionConfirmed` calls
  `BookController.updateReadingProgress(pageNumber, durationSeconds)`
  which writes `books.pagesRead` and inserts a row in `reading_sessions`
  (see [controllers.md → Reading-timer flow](controllers.md#reading-timer-flow)).

The component knows nothing about specific bookIds at the API level — the
QML side captures one at creation and uses it consistently. Even if
`BookController.currentBookId` shifts mid-life (future feature: jump
between books from within the detail page), the timer keeps writing under
its original id.

## Components

| Component | Notes |
|-----------|-------|
| `AppSearchField` | `text` is read/write; emits `textEdited` and `accepted`. `accepted` fires on Enter, on the IME's Search key (`EnterKey.type`) and on a tap of the magnifier glyph; `submit()` drops focus first so a pending Android pre-edit is committed and the keyboard closes. `busy: bool` swaps the magnifier for a `LoadingSpinner` |
| `BookListRow` | Cover + name/author + "type · year"; uses `coverSource: model.coverUrl ?? ""` |
| `ReadingBookCard` | Cover spans the card width; rounded top corners via `MultiEffect` mask |
| `BottomNavBar` | 5 items; clicking sets `NavigationController.currentPage` |
| `IconGlyph` | Image when `source` is set, else `glyph` text in `Segoe UI Emoji`. Collapses to 0×0 implicit size when both empty. |
| `ProgressBar` | Linear; `progress` 0…1; `trackColor` / `progressColor`. Default height `Styles.progressBar.sm`; callers may override (`md` in `ReadingBookCard`, `lg` in `ReadingProgressCard`). |
| `ProgressRing` | Canvas-based circular progress; configurable `strokeWidth` |
| `LoadingSpinner` | Indeterminate spinner — a `ProgressRing` arc under a `RotationAnimator`. `running` also drives `visible`; size via `diameter` |
| `CategoryRow` | Card row with rounded icon box, title, subtitle, chevron |
| `SectionHeader` | Title with optional trailing accent text (count badge) |
| `StarRating` | `value: real` rounded to int via `Math.round`; `total: int`. Renders ★/☆ in `Theme.starColor` / `Theme.starColorEmpty`. |
| `RatingTile` | `label`, `value`, `total`, `decimals: 0`, `showStars: false`. Empty `label` hides the label row; `value <= 0` shows "Not rated". |
| `TagPill` | Pill with `label`; `Theme.primarySoft` background |
| `FieldLabel` | A `Text` preset for form captions — the shared look of every label in `AddBookPage` |
| `FormField` | `FieldLabel` + a filled, rounded input box. One-way by design: the host form reads `value` on submit rather than binding both ways, so there is no write-back loop. `setValue(text)` is the escape hatch for a field the form fills in for the user (a PDF's page count overwriting what was typed). `multiline` swaps the `TextField` for a scrollable `TextArea` and grows the box to `Geometry.size.formTextAreaHeight`; `numeric` installs an `IntValidator` plus `Qt.ImhDigitsOnly`. An empty `label` hides the caption row |
| `DashedOutline` | Dashed rounded outline on a `Canvas` — `Rectangle.border` can only draw a solid line. `strokeColor` / `strokeWidth` / `radius` / `dashLength` / `dashGap`, each repainting on change the way `ProgressRing` does |
| `ActionMenu` | Styled `Popup` holding a column of tappable rows, one per entry in `actions: [{ id, label, glyph, separatorBefore, selected }]`; emits `triggered(actionId)` and closes itself; `selected` highlights a row as the current choice. The caller builds the list from state, so an action that does not apply is **absent rather than disabled**; `separatorBefore` draws a divider to group the destructive ones off (the palettes have no danger colour to use instead) |
| `CharacterRow` | `PressableSurface`; reserves `avatarSource: url` for future avatars (currently the IconGlyph 👥 placeholder shows when source is empty) |

## Theme and tokens

`Theme` (singleton): forwards palette colors (`background`, `surface`,
`primary`, `primarySoft`, `textPrimary`, `textSecondary`, `textMuted`,
`divider`, `shadow`, `searchBackground`, `ringTrack`, …). Two non-palette
tokens: `starColor` (#F59E0B amber) and `starColorEmpty` (35% alpha amber)
— same across every palette. `inkOnDark` is a fixed white for a mark that sits
on a coloured fill whatever the theme (the switch knob).

`availableThemes` maps `SettingsController.themes` to `{ id, label, palette }`:
the controller owns which ids exist, their order and the default, and rejects
anything else, so there is one source of truth. Five light and five dark
themes, each light hue paired with a dark theme of the same family (Pink ↔
Velvet, Yellow ↔ Black's amber, Green ↔ Forest, Blue ↔ Navy, Purple ↔ Plum).
`setTheme(id)` writes through and returns whether it took. `isDark` follows
the palette's `dark` flag; `Main.qml` binds `Application.styleHints.colorScheme`
to it (native title bar / system bars) and sets `palette.window`,
`palette.highlight` and `palette.highlightedText` from the theme so Controls
pages and text selection follow it. The dark palettes are where a colour
inlined instead of a token shows up.

`genreColor(genre)` maps a genre name (English presets or common Russian stems)
to one of the fixed `genre*` tokens, falling back to `primary`.

`Geometry` (singleton, named-component sub-specs):

- `WindowSpec`, `SpacingSpec`, `RadiusSpec`, `SizeSpec`.
- New `SizeSpec` tokens: `iconHuge: 36`, `bookDetailCoverWidth: 100`,
  `bookDetailCoverHeight: 140`, `actionButtonHeight: 56`,
  `pillButtonHeight: 52`, `characterRowHeight: 64`,
  `dialogPrimaryWidth: 160`, `spinner: 28`, `spinnerStroke: 3`.

Wrapping nested QtObjects in named components keeps qmlls' type info accurate
(it lets the language server resolve `Geometry.size.foo` as `int` rather
than untyped `QtObject`).

`Styles` (singleton): `fontSize`, `fontWeight`, `elevation`, `opacity`,
`duration`, `progressBar`. `duration` carries `fast/normal/slow` plus `spin`
(one `LoadingSpinner` revolution). The `elevation` spec now exposes
`subtleOffset/Blur`, `cardOffset/Blur`, `heroOffset/Blur` (used by
`SurfaceCard` callers to pick a shadow level). `progressBar` exposes
`sm: 4`, `md: 5`, `lg: 6`.

## Conventions

- Every reusable component has explicit `signal`s rather than reaching into
  parent state.
- Every meaningful element gets an `id`, even when not externally referenced
  — they serve as documentation labels (so future maintainers see what each
  block IS at a glance).
- Two-way bindings to controller properties: explicit `text: ...` plus
  `onTextEdited: ...`. QML doesn't do automatic two-way binding.
- Layouts use `RowLayout`/`ColumnLayout` from `QtQuick.Layouts`. `Layout.*`
  attached properties (`fillWidth`, `alignment`, `*Margin`) propagate sizing
  through the tree.
- `pragma ComponentBehavior: Bound` on files that reference outer ids from
  inline components (Repeater delegates etc.).
- QML signal parameter types are limited to the basic QML types — use `int`
  (or `var` for 64-bit precision), **not** `qint64`. Past mistake noted in
  the project's auto-memory.

## File map

| File | Purpose |
|------|---------|
| [qml/Main.qml](../../qml/Main.qml) | Window + page Loader + footer Loader + language-driven `active` toggle |
| [qml/pages/mainPage/MainPage.qml](../../qml/pages/mainPage/MainPage.qml) | Home page |
| [qml/pages/categoryListPage/CategoryListPage.qml](../../qml/pages/categoryListPage/CategoryListPage.qml) | Per-category list |
| [qml/pages/profilePage/ProfilePage.qml](../../qml/pages/profilePage/ProfilePage.qml) | Whole-library figures bound to `ProfileController`, plus the section list |
| [qml/pages/goalsPage/GoalsPage.qml](../../qml/pages/goalsPage/GoalsPage.qml) | Goals list + new-goal form bound to `GoalsController` |
| [qml/pages/readingStatisticsPage/ReadingStatisticsPage.qml](../../qml/pages/readingStatisticsPage/ReadingStatisticsPage.qml) | Whole-library statistics bound to `ReadingStatisticsController` |
| [qml/pages/settingsPage/SettingsPage.qml](../../qml/pages/settingsPage/SettingsPage.qml) | Theme, reading and language preferences bound to `SettingsController` |
| [qml/pages/bookDetailPage/BookDetailPage.qml](../../qml/pages/bookDetailPage/BookDetailPage.qml) | Book detail page |
| [qml/pages/bookDetailPage/ReadingProgressTimer.qml](../../qml/pages/bookDetailPage/ReadingProgressTimer.qml) | Stopwatch + end-session form, persists via `BookController` |
| [qml/pages/bookDetailPage/ReadingHistorySection.qml](../../qml/pages/bookDetailPage/ReadingHistorySection.qml) | Finished-session journal for the current book |
| [qml/components/](../../qml/components/) | Reusable widgets in eight role folders: `base/` (`SurfaceCard`, `PressableSurface`, `PaddedCard`, `TouchTarget`, `IconGlyph`), `buttons/`, `input/`, `display/`, `feedback/`, `lists/`, `navigation/`, `overlays/` |
| [qml/theme/Theme.qml](../../qml/theme/Theme.qml) | Theme singleton |
| [qml/utils/Geometry.qml](../../qml/utils/Geometry.qml) | Spacing / radius / size tokens |
| [qml/utils/Styles.qml](../../qml/utils/Styles.qml) | Font / opacity / duration / progressBar / elevation tokens |
| [qml/utils/Format.qml](../../qml/utils/Format.qml) | `duration()` / `compact()` / `stamp()` display helpers |
