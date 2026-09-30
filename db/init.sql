-- Foreign keys are enabled by DatabaseManager::open() instead: SQLite ignores the
-- pragma inside a transaction, and the script runner wraps every statement in one.

CREATE TABLE IF NOT EXISTS genres (
  id   INTEGER PRIMARY KEY AUTOINCREMENT,
  name TEXT    NOT NULL UNIQUE
);

-- status: 0 = NONE, 1 = WantToRead, 2 = InProgress, 3 = Finished
-- pdfSource: 0 = none, 1 = supplied by a catalog (locked), 2 = attached by the user
CREATE TABLE IF NOT EXISTS books (
  isbn         INTEGER PRIMARY KEY,
  name         TEXT    NOT NULL,
  author       TEXT    NOT NULL,
  year         INTEGER DEFAULT NULL,
  publisher    TEXT    DEFAULT NULL,
  description  TEXT    DEFAULT NULL,
  coverUrl     TEXT    DEFAULT NULL,
  isHardcover  INTEGER NOT NULL DEFAULT 0 CHECK (isHardcover IN (0, 1)),
  type         TEXT    DEFAULT NULL,
  totalPages   INTEGER DEFAULT NULL CHECK (totalPages IS NULL OR totalPages > 0),
  pagesRead    INTEGER NOT NULL DEFAULT 0 CHECK (pagesRead >= 0),
  globalRating REAL    DEFAULT NULL CHECK (globalRating IS NULL OR (globalRating >= 0 AND globalRating <= 10)),
  localRating  REAL    DEFAULT NULL CHECK (localRating  IS NULL OR (localRating  >= 0 AND localRating  <= 10)),
  userRating   INTEGER DEFAULT NULL CHECK (userRating   IS NULL OR (userRating   >= 0 AND userRating   <= 10)),
  status       INTEGER NOT NULL DEFAULT 0 CHECK (status IN (0, 1, 2, 3)),
  inWishList   INTEGER NOT NULL DEFAULT 0 CHECK (inWishList IN (0, 1)),
  language     TEXT    DEFAULT NULL,
  isCustom     INTEGER NOT NULL DEFAULT 0 CHECK (isCustom IN (0, 1)),
  pdfPath      TEXT    DEFAULT NULL,
  pdfSource    INTEGER NOT NULL DEFAULT 0 CHECK (pdfSource IN (0, 1, 2))
);

-- Databases created before these columns existed skip the CREATE above, so they
-- are added separately for them, carrying the same CHECK constraints so the
-- enforced schema does not depend on how old the install is. There is no
-- ADD COLUMN IF NOT EXISTS in SQLite: once a column is in place its statement
-- fails harmlessly, and every launch logs one "duplicate column name" warning
-- per column under readary.core.db. Expected.
ALTER TABLE books ADD COLUMN isCustom INTEGER NOT NULL DEFAULT 0 CHECK (isCustom IN (0, 1));
ALTER TABLE books ADD COLUMN pdfPath TEXT DEFAULT NULL;
ALTER TABLE books ADD COLUMN pdfSource INTEGER NOT NULL DEFAULT 0 CHECK (pdfSource IN (0, 1, 2));

CREATE TABLE IF NOT EXISTS book_genres (
  book_isbn INTEGER NOT NULL REFERENCES books(isbn) ON UPDATE CASCADE ON DELETE CASCADE,
  genre_id  INTEGER NOT NULL REFERENCES genres(id)  ON UPDATE CASCADE ON DELETE CASCADE,
  PRIMARY KEY (book_isbn, genre_id)
);

CREATE TABLE IF NOT EXISTS book_characters (
  id        INTEGER PRIMARY KEY AUTOINCREMENT,
  book_isbn INTEGER NOT NULL REFERENCES books(isbn) ON UPDATE CASCADE ON DELETE CASCADE,
  name      TEXT    NOT NULL,
  role      TEXT    DEFAULT NULL
);

-- Reading session log. Per-book activity entries:
--   started_at / ended_at — ISO8601 timestamps; ended_at IS NULL while a session is in progress.
--   pages_from / pages_to — page numbers at session start / end.
-- Source of truth:
--   books.pagesRead is THE current reading position (updated by the application).
--   reading_sessions is a journal — overlapping ranges (re-reading) are allowed,
--   so SUM(pages_to - pages_from) is "total pages read incl. re-reads", not the position.
--   To find the current position from the log only: MAX(pages_to) WHERE book_isbn = ?.
-- Derived metrics (do NOT denormalize):
--   pages read in session     = pages_to - pages_from
--   duration of session       = julianday(ended_at) - julianday(started_at)  (in days; * 86400 for seconds)
--   when book first started   = MIN(started_at) WHERE book_isbn = ?
--   when book finished        = MAX(ended_at)   WHERE book_isbn = ? AND books.status = 3
CREATE TABLE IF NOT EXISTS reading_sessions (
  id         INTEGER PRIMARY KEY AUTOINCREMENT,
  book_isbn  INTEGER NOT NULL REFERENCES books(isbn) ON UPDATE CASCADE ON DELETE CASCADE,
  started_at TEXT    NOT NULL,
  ended_at   TEXT    DEFAULT NULL,
  pages_from INTEGER NOT NULL CHECK (pages_from >= 0),
  pages_to   INTEGER DEFAULT NULL,
  CHECK (pages_to IS NULL OR pages_to >= pages_from),
  CHECK (ended_at IS NULL OR ended_at >= started_at)
);

-- Reading goals.
--   metric: 0 = Books (finished), 1 = Pages (read per the journal), 2 = Minutes (timed reading),
--           3 = Custom (user-named, progress counted by hand in `progress`)
--   period: 4 = Day, 0 = Week, 1 = Month, 2 = Year — recurring every `repeat_every` of that unit.
--           The first occurrence is the one holding starts_on; ends_on, when set, is the last day.
--           3 = Custom — a one-off starts_on..ends_on span (both inclusive). Dates are ISO text.
--   Day is 4 rather than 0 because the first cut of this table (below) had no Day.
CREATE TABLE IF NOT EXISTS goals (
  id           INTEGER PRIMARY KEY AUTOINCREMENT,
  metric       INTEGER NOT NULL CHECK (metric IN (0, 1, 2, 3)),
  period       INTEGER NOT NULL CHECK (period IN (0, 1, 2, 3, 4)),
  repeat_every INTEGER NOT NULL DEFAULT 1 CHECK (repeat_every BETWEEN 1 AND 999),
  target       INTEGER NOT NULL CHECK (target > 0),
  title        TEXT    DEFAULT NULL,
  starts_on    TEXT    NOT NULL,
  ends_on      TEXT    DEFAULT NULL,
  progress     INTEGER NOT NULL DEFAULT 0 CHECK (progress >= 0),
  created_at   TEXT    NOT NULL,
  CHECK (ends_on IS NULL OR ends_on >= starts_on),
  CHECK (period <> 3 OR ends_on IS NOT NULL),
  CHECK (metric <> 3 OR (title IS NOT NULL AND length(trim(title)) > 0))
);

-- The first cut of goals lived in reading_goals, with no recurrence and a CHECK
-- on `period` that SQLite cannot alter, so its rows move here once and the table
-- goes. The stub CREATE makes the copy a harmless no-op where it never existed,
-- which keeps the three statements silent on every launch. A recurring row had
-- no starts_on; the day it was created anchors it.
CREATE TABLE IF NOT EXISTS reading_goals (id INTEGER PRIMARY KEY, metric INTEGER, period INTEGER, target INTEGER, title TEXT, starts_on TEXT, ends_on TEXT, progress INTEGER, created_at TEXT);
INSERT OR IGNORE INTO goals (id, metric, period, repeat_every, target, title, starts_on, ends_on, progress, created_at)
  SELECT id, metric, period, 1, target, title, COALESCE(starts_on, substr(created_at, 1, 10)), ends_on, progress, created_at
FROM reading_goals;
DROP TABLE reading_goals;

-- User-made challenges. The built-in ones live in code (ChallengeCatalog) and
-- are measured from the journal, so they have no rows here.
--   metric: 0 = BooksFinished, 1 = PagesRead, 2 = MinutesRead, 3 = DistinctGenres,
--           4 = DistinctAuthors, 5 = ReadingStreak, 6 = Manual (counted by hand in `progress`),
--           7 = GenreBooks / 8 = AuthorBooks (finished books whose genre / author is `filter`)
--   Progress counts from starts_on through ends_on (both inclusive); no ends_on means no deadline.
CREATE TABLE IF NOT EXISTS challenges (
  id          INTEGER PRIMARY KEY AUTOINCREMENT,
  title       TEXT    NOT NULL CHECK (length(trim(title)) > 0),
  description TEXT    DEFAULT NULL,
  icon        TEXT    DEFAULT NULL,
  metric      INTEGER NOT NULL CHECK (metric BETWEEN 0 AND 8),
  target      INTEGER NOT NULL CHECK (target > 0),
  filter      TEXT    DEFAULT NULL,
  starts_on   TEXT    NOT NULL,
  ends_on     TEXT    DEFAULT NULL,
  progress    INTEGER NOT NULL DEFAULT 0 CHECK (progress >= 0),
  created_at  TEXT    NOT NULL,
  CHECK (ends_on IS NULL OR ends_on >= starts_on),
  CHECK (metric NOT IN (7, 8) OR (filter IS NOT NULL AND length(trim(filter)) > 0))
);

-- Per-challenge reader state, keyed by the catalog key ("streak") or
-- "custom:<id>" for a user-made one. seen_tiers is how many tiers the reader
-- has already been shown as unlocked; more achieved than that reads as new.
CREATE TABLE IF NOT EXISTS challenge_state (
  key        TEXT    PRIMARY KEY,
  pinned     INTEGER NOT NULL DEFAULT 0 CHECK (pinned IN (0, 1)),
  seen_tiers INTEGER NOT NULL DEFAULT 0 CHECK (seen_tiers >= 0)
);

-- Repair for databases written while the foreign_keys pragma was still a no-op:
-- deleting a book left its child rows behind, and a local key handed out again
-- by BookTable::nextLocalKey() would inherit them. Enforcement is not
-- retroactive, so the sweep has to be explicit. It runs on every launch (there
-- is no schema-version table to gate it on); three indexed anti-joins over small
-- tables, and a no-op once the orphans are gone.
DELETE FROM book_genres WHERE book_isbn NOT IN (SELECT isbn FROM books);
DELETE FROM book_characters WHERE book_isbn NOT IN (SELECT isbn FROM books);
DELETE FROM reading_sessions WHERE book_isbn NOT IN (SELECT isbn FROM books);

CREATE INDEX IF NOT EXISTS ix_books_name              ON books(name);
CREATE INDEX IF NOT EXISTS ix_books_author            ON books(author);
CREATE INDEX IF NOT EXISTS ix_books_publisher         ON books(publisher);
CREATE INDEX IF NOT EXISTS ix_books_type              ON books(type);
CREATE INDEX IF NOT EXISTS ix_books_status            ON books(status);
CREATE INDEX IF NOT EXISTS ix_book_genres_book_isbn      ON book_genres(book_isbn);
CREATE INDEX IF NOT EXISTS ix_book_genres_genre_id       ON book_genres(genre_id);
CREATE INDEX IF NOT EXISTS ix_book_characters_book_isbn  ON book_characters(book_isbn);
CREATE INDEX IF NOT EXISTS ix_reading_sessions_book_isbn ON reading_sessions(book_isbn);
CREATE INDEX IF NOT EXISTS ix_reading_sessions_started   ON reading_sessions(started_at);
