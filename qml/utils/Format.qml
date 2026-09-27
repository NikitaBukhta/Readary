pragma Singleton

import QtQuick

QtObject {
    readonly property string blank: "—"

    function duration(totalSeconds) {
        const total = Math.max(0, Math.round(totalSeconds));
        const hours = Math.floor(total / 3600);
        const minutes = Math.floor((total % 3600) / 60);

        if (hours > 0 && minutes > 0)
            return qsTr("%1h %2m").arg(hours).arg(minutes);
        if (hours > 0)
            return qsTr("%1h").arg(hours);
        if (minutes > 0)
            return qsTr("%1m").arg(minutes);
        // Sessions can be seconds long — the timer logs whatever it measured.
        return qsTr("%1s").arg(total);
    }

    function compact(value) {
        const total = Math.max(0, Math.round(value));
        if (total < 1000)
            return total.toString();
        if (total < 1000000)
            return qsTr("%1K").arg(Format._oneDecimal(total / 1000));
        return qsTr("%1M").arg(Format._oneDecimal(total / 1000000));
    }

    function _oneDecimal(value) {
        return value < 10 ? value.toFixed(1) : Math.round(value).toString();
    }

    // The pattern stays out of the translation catalogue on purpose:
    // `bootstrap.py translate` machine translates what it scans and turns
    // "d MMM, HH:mm" into tokens Qt no longer recognises. The locale localizes
    // the month name anyway.
    function isoDate(year, month, day) {
        const pad = value => (value < 10 ? "0" : "") + value;
        return year + "-" + pad(month) + "-" + pad(day);
    }

    function dateOfIso(iso) {
        const parts = iso.split("-");
        return new Date(Number(parts[0]), Number(parts[1]) - 1, Number(parts[2]));
    }

    function dateRange(fromIso, toIso) {
        const format = iso => Format.dateOfIso(iso).toLocaleDateString(Qt.locale(), Locale.ShortFormat);
        if (toIso.length === 0 || fromIso === toIso)
            return format(fromIso);
        return qsTr("%1 – %2").arg(format(fromIso)).arg(format(toIso));
    }

    function shortDate(iso) {
        const date = Format.dateOfIso(iso);
        const pattern = date.getFullYear() === new Date().getFullYear() ? "d MMM" : "d MMM yyyy";
        return date.toLocaleDateString(Qt.locale(), pattern);
    }

    function compactRange(fromIso, toIso) {
        if (toIso.length === 0 || fromIso === toIso)
            return Format.shortDate(fromIso);
        const from = Format.dateOfIso(fromIso);
        const to = Format.dateOfIso(toIso);
        if (from.getFullYear() === to.getFullYear() && from.getMonth() === to.getMonth())
            return qsTr("%1–%2").arg(from.getDate()).arg(Format.shortDate(toIso));
        return qsTr("%1 – %2").arg(Format.shortDate(fromIso)).arg(Format.shortDate(toIso));
    }

    function goalTitle(metric, period, repeatEvery, customTitle) {
        if (metric === GoalsController.Custom)
            return customTitle;
        if (repeatEvery > 1 && period !== GoalsController.Custom)
            return qsTr("%1 · %2").arg(Format.goalMetricName(metric)).arg(Format.goalRecurrence(period, repeatEvery));
        switch (metric) {
        case GoalsController.Pages:
            switch (period) {
            case GoalsController.Day:
                return qsTr("Pages a day");
            case GoalsController.Week:
                return qsTr("Pages this week");
            case GoalsController.Month:
                return qsTr("Pages this month");
            case GoalsController.Year:
                return qsTr("Pages this year");
            default:
                return qsTr("Pages to read");
            }
        case GoalsController.Minutes:
            switch (period) {
            case GoalsController.Day:
                return qsTr("Reading time a day");
            case GoalsController.Week:
                return qsTr("Reading time this week");
            case GoalsController.Month:
                return qsTr("Reading time this month");
            case GoalsController.Year:
                return qsTr("Reading time this year");
            default:
                return qsTr("Reading time");
            }
        default:
            switch (period) {
            case GoalsController.Day:
                return qsTr("Books a day");
            case GoalsController.Week:
                return qsTr("Books this week");
            case GoalsController.Month:
                return qsTr("Books this month");
            case GoalsController.Year:
                return qsTr("Books this year");
            default:
                return qsTr("Books to finish");
            }
        }
    }

    function goalMetricName(metric) {
        switch (metric) {
        case GoalsController.Pages:
            return qsTr("Pages");
        case GoalsController.Minutes:
            return qsTr("Reading time");
        default:
            return qsTr("Books");
        }
    }

    function goalRecurrence(period, repeatEvery) {
        switch (period) {
        case GoalsController.Day:
            return repeatEvery > 1 ? qsTr("every %n day(s)", "", repeatEvery) : qsTr("every day");
        case GoalsController.Week:
            return repeatEvery > 1 ? qsTr("every %n week(s)", "", repeatEvery) : qsTr("every week");
        case GoalsController.Month:
            return repeatEvery > 1 ? qsTr("every %n month(s)", "", repeatEvery) : qsTr("every month");
        case GoalsController.Year:
            return repeatEvery > 1 ? qsTr("every %n year(s)", "", repeatEvery) : qsTr("every year");
        default:
            return qsTr("once");
        }
    }

    function capitalized(text) {
        return text.length > 0 ? text.charAt(0).toUpperCase() + text.slice(1) : text;
    }

    function goalPeriod(period, repeatEvery, fromIso, toIso) {
        if (fromIso.length === 0)
            return "";
        const from = Format.dateOfIso(fromIso);
        const now = new Date();
        if (repeatEvery <= 1) {
            switch (period) {
            case GoalsController.Day:
                if (fromIso === Format.isoDate(now.getFullYear(), now.getMonth() + 1, now.getDate()))
                    return qsTr("Today");
                break;
            case GoalsController.Month:
                return Format.capitalized(Qt.locale().standaloneMonthName(from.getMonth(), Locale.LongFormat)) + " " + from.getFullYear();
            case GoalsController.Year:
                return String(from.getFullYear());
            default:
                break;
            }
        }
        return Format.compactRange(fromIso, toIso);
    }

    function goalAmount(metric, value) {
        if (metric !== GoalsController.Minutes)
            return String(value);
        return value > 0 ? Format.duration(value * 60) : qsTr("%1m").arg(0);
    }

    function stamp(date) {
        if (!date || isNaN(date.getTime()))
            return "";
        return date.toLocaleString(Qt.locale(), "d MMM, HH:mm");
    }
}
