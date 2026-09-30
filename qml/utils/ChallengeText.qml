pragma Singleton

import QtQuick
import Library

QtObject {
    id: root

    readonly property var _romans: ["I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X"]

    function title(key: string, customTitle: string): string {
        switch (key) {
        case "bookworm":
            return qsTr("Bookworm");
        case "pages":
            return qsTr("Page by page");
        case "hours":
            return qsTr("Time well spent");
        case "collector":
            return qsTr("Collector");
        case "dreamer":
            return qsTr("Dreamer");
        case "streak":
            return qsTr("On fire");
        case "early_bird":
            return qsTr("Early bird");
        case "night_owl":
            return qsTr("Night owl");
        case "weekender":
            return qsTr("Weekend reader");
        case "all_week":
            return qsTr("Every day of the week");
        case "all_year":
            return qsTr("All year round");
        case "genre_tourist":
            return qsTr("Genre tourist");
        case "authors":
            return qsTr("Author explorer");
        case "fan":
            return qsTr("Loyal fan");
        case "polyglot":
            return qsTr("Polyglot");
        case "time_traveller":
            return qsTr("Time traveller");
        case "fresh_ink":
            return qsTr("Fresh ink");
        case "sprint":
            return qsTr("Sprint");
        case "marathon":
            return qsTr("Book marathon");
        case "book_year":
            return qsTr("Year of books");
        case "heavyweight":
            return qsTr("Heavyweight");
        case "brick":
            return qsTr("The brick");
        case "short_stories":
            return qsTr("Short and sweet");
        case "deep_dive":
            return qsTr("Deep dive");
        case "zen":
            return qsTr("Zen reader");
        case "big_day":
            return qsTr("Big day");
        case "one_sitting":
            return qsTr("In one sitting");
        case "critic":
            return qsTr("Critic");
        case "perfect_ten":
            return qsTr("Perfect ten");
        case "comeback":
            return qsTr("Welcome back");
        case "new_year":
            return qsTr("New Year's reader");
        case "midnight":
            return qsTr("Past midnight");
        default:
            return customTitle;
        }
    }

    function _within(days: int): string {
        switch (days) {
        case 7:
            return qsTr("a week");
        case 90:
            return qsTr("3 months");
        case 365:
            return qsTr("a year");
        default:
            return qsTr("%n day(s)", "", days);
        }
    }

    function description(metric: int, param: int, target: int, filter: string): string {
        switch (metric) {
        case ChallengesController.BooksFinished:
            return qsTr("Finish %n book(s)", "", target);
        case ChallengesController.PagesRead:
            return qsTr("Read %n page(s)", "", target);
        case ChallengesController.MinutesRead:
            return qsTr("Read for %1 in total").arg(root.amount(metric, target));
        case ChallengesController.DistinctGenres:
            return qsTr("Read books of %n different genre(s)", "", target);
        case ChallengesController.DistinctAuthors:
            return qsTr("Read books by %n different author(s)", "", target);
        case ChallengesController.ReadingStreak:
            return qsTr("Read %n day(s) in a row", "", target);
        case ChallengesController.Manual:
            return qsTr("Count it yourself: %n step(s)", "", target);
        case ChallengesController.GenreBooks:
            return qsTr("Finish %n book(s) in «%1»", "", target).arg(filter);
        case ChallengesController.AuthorBooks:
            return qsTr("Finish %n book(s) by %1", "", target).arg(filter);
        case ChallengesController.SameAuthorBooks:
            return qsTr("Finish %n book(s) by one author", "", target);
        case ChallengesController.Languages:
            return qsTr("Finish books in %n language(s)", "", target);
        case ChallengesController.MorningStreak:
            return qsTr("Read in the morning %n day(s) in a row", "", target);
        case ChallengesController.NightSessions:
            return qsTr("Read late at night %n time(s)", "", target);
        case ChallengesController.WeekendDays:
            return qsTr("Read on %n weekend day(s)", "", target);
        case ChallengesController.Weekdays:
            return qsTr("Read on each of the 7 days of the week");
        case ChallengesController.CalendarMonths:
            return qsTr("Read in each of the 12 months");
        case ChallengesController.BooksInWindow:
            return qsTr("Finish %n book(s) within %1", "", target).arg(root._within(param));
        case ChallengesController.LongBooks:
            return qsTr("Finish %n book(s) of %1+ pages", "", target).arg(param);
        case ChallengesController.ShortBooks:
            return qsTr("Finish %n book(s) under %1 pages", "", target).arg(param);
        case ChallengesController.PagesInSession:
            return qsTr("Read %n page(s) in one session", "", target);
        case ChallengesController.MinutesInSession:
            return qsTr("Read for %1 in one session").arg(root.amount(metric, target));
        case ChallengesController.PagesInDay:
            return qsTr("Read %n page(s) in a single day", "", target);
        case ChallengesController.ClassicBooks:
            return qsTr("Finish %n book(s) published before %1", "", target).arg(param);
        case ChallengesController.NewReleases:
            return qsTr("Finish %n book(s) published this year or last", "", target);
        case ChallengesController.RatedBooks:
            if (param >= 10)
                return qsTr("Give a book a perfect 10");
            return qsTr("Rate %n book(s)", "", target);
        case ChallengesController.LibrarySize:
            return qsTr("Add %n book(s) to your library", "", target);
        case ChallengesController.WishlistSize:
            return qsTr("Put %n book(s) on your wish list", "", target);
        case ChallengesController.Comeback:
            return qsTr("Come back to reading after a break of %n day(s)", "", param);
        case ChallengesController.OneDayFinish:
            return qsTr("Start and finish %n book(s) on the same day", "", target);
        case ChallengesController.NewYearReading:
            return qsTr("Read on New Year's Day");
        case ChallengesController.MidnightSession:
            return qsTr("Keep reading past midnight");
        default:
            return "";
        }
    }

    function hint(metric: int): string {
        switch (metric) {
        case ChallengesController.BooksFinished:
        case ChallengesController.GenreBooks:
        case ChallengesController.AuthorBooks:
        case ChallengesController.LongBooks:
        case ChallengesController.ShortBooks:
        case ChallengesController.ClassicBooks:
        case ChallengesController.NewReleases:
            return qsTr("A book counts once you mark it finished. Its date is the last reading session you logged for it.");
        case ChallengesController.DistinctGenres:
        case ChallengesController.DistinctAuthors:
        case ChallengesController.SameAuthorBooks:
        case ChallengesController.Languages:
            return qsTr("Only finished books count, each genre, author or language once.");
        case ChallengesController.BooksInWindow:
            return qsTr("Your busiest stretch counts — any run of days, not a calendar month or year.");
        case ChallengesController.ReadingStreak:
        case ChallengesController.MorningStreak:
            return qsTr("A day counts when you log at least one reading session on it. Your longest run counts, even if it is over.");
        case ChallengesController.NightSessions:
            return qsTr("Night is from 22:00 to 04:00, by the time a session starts.");
        case ChallengesController.MidnightSession:
            return qsTr("Counts a reading session that ends on a later day than it began.");
        case ChallengesController.PagesRead:
        case ChallengesController.MinutesRead:
        case ChallengesController.PagesInSession:
        case ChallengesController.MinutesInSession:
        case ChallengesController.PagesInDay:
            return qsTr("Measured from the reading sessions you log with the timer or by hand.");
        case ChallengesController.RatedBooks:
        case ChallengesController.LibrarySize:
        case ChallengesController.WishlistSize:
            return qsTr("Counts what is in your library right now.");
        case ChallengesController.Manual:
            return qsTr("Readary cannot see this one — tap + and − to count it yourself.");
        default:
            return qsTr("Measured from your reading sessions.");
        }
    }

    function categoryName(category: int): string {
        switch (category) {
        case ChallengesController.Milestones:
            return qsTr("Milestones");
        case ChallengesController.Habits:
            return qsTr("Habits");
        case ChallengesController.Explorer:
            return qsTr("Explorer");
        case ChallengesController.Feats:
            return qsTr("Feats");
        case ChallengesController.Secret:
            return qsTr("Secret");
        case ChallengesController.Custom:
            return qsTr("My challenges");
        default:
            return qsTr("All");
        }
    }

    function tierName(index: int): string {
        return index >= 0 && index < root._romans.length ? root._romans[index] : String(index + 1);
    }

    function rankName(level: int): string {
        if (level >= 20)
            return qsTr("Living legend");
        if (level >= 15)
            return qsTr("Sage");
        if (level >= 11)
            return qsTr("Scholar");
        if (level >= 8)
            return qsTr("Page master");
        if (level >= 5)
            return qsTr("Bookworm");
        if (level >= 3)
            return qsTr("Book lover");
        return qsTr("Novice reader");
    }

    function amount(metric: int, value: int): string {
        if (metric === ChallengesController.MinutesRead || metric === ChallengesController.MinutesInSession)
            return value > 0 ? Format.duration(value * 60) : qsTr("%1m").arg(0);
        return value < 10000 ? String(value) : Format.compact(value);
    }

    function medalColor(tierIndex: int, tierCount: int): color {
        if (tierCount <= 1)
            return Theme.medalGold;
        const palette = [Theme.medalBronze, Theme.medalSilver, Theme.medalGold, Theme.medalPlatinum, Theme.medalDiamond, Theme.medalDiamond];
        const offset = Math.max(0, 3 - tierCount);
        return palette[Math.max(0, Math.min(palette.length - 1, tierIndex + offset))];
    }
}
