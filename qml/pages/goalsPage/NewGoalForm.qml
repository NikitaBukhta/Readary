pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Library

PaddedCard {
    id: root

    signal submitted(int metric, int period, int repeatEvery, int target, string title, string startIso, string endIso, int occurrences)

    readonly property int _endsNever: 0
    readonly property int _endsOnDate: 1
    readonly property int _endsAfter: 2

    property int _metric: GoalsController.Books
    property int _period: GoalsController.Month
    property string _startIso: root._todayIso()
    property int _endsMode: root._endsNever
    property string _endIso: ""
    property string _spanFromIso: ""
    property string _spanToIso: ""
    property string _sheetFor: ""

    readonly property int _target: Number(amountField.value) || 0
    readonly property bool _recurring: root._period !== GoalsController.Custom
    readonly property bool _needsTitle: root._metric === GoalsController.Custom
    readonly property bool _titleOk: !root._needsTitle || titleField.value.trim().length > 0
    readonly property bool _datesOk: root._recurring ? (root._endsMode !== root._endsOnDate || (root._endIso.length > 0 && root._endIso >= root._startIso)) : root._spanFromIso.length > 0
    readonly property bool _valid: root._target > 0 && root._titleOk && root._datesOk

    function reset(): void {
        root._metric = GoalsController.Books;
        root._period = GoalsController.Month;
        root._startIso = root._todayIso();
        root._endsMode = root._endsNever;
        root._endIso = "";
        root._spanFromIso = "";
        root._spanToIso = "";
        everyStepper.value = 1;
        timesStepper.value = 1;
        titleField.setValue("");
        amountField.setValue("");
    }

    function _todayIso(): string {
        const now = new Date();
        return Format.isoDate(now.getFullYear(), now.getMonth() + 1, now.getDate());
    }

    function _daysPerOccurrence(): int {
        const every = everyStepper.value;
        switch (root._period) {
        case GoalsController.Day:
            return every;
        case GoalsController.Week:
            return 7 * every;
        case GoalsController.Month:
            {
                const start = Format.dateOfIso(root._startIso);
                const first = new Date(start.getFullYear(), start.getMonth(), 1);
                const next = new Date(start.getFullYear(), start.getMonth() + every, 1);
                return Math.round((next - first) / 86400000);
            }
        case GoalsController.Year:
            return 365 * every;
        default:
            if (root._spanFromIso.length === 0)
                return 0;
            return Math.round((Format.dateOfIso(root._spanToIso || root._spanFromIso) - Format.dateOfIso(root._spanFromIso)) / 86400000) + 1;
        }
    }

    function _paceHint(): string {
        const days = root._daysPerOccurrence();
        if (root._target <= 0 || days <= 1)
            return "";
        const perDay = root._target / days;
        switch (root._metric) {
        case GoalsController.Pages:
            return qsTr("About %n page(s) a day", "", Math.ceil(perDay));
        case GoalsController.Minutes:
            return qsTr("About %1 a day").arg(Format.goalAmount(root._metric, Math.ceil(perDay)));
        case GoalsController.Books:
            if (perDay >= 1)
                return qsTr("About %n book(s) a day", "", Math.ceil(perDay));
            return qsTr("About one book every %n day(s)", "", Math.floor(days / root._target));
        default:
            return "";
        }
    }

    function _summary(): string {
        if (!root._recurring)
            return "";
        const parts = [Format.capitalized(Format.goalRecurrence(root._period, everyStepper.value)), qsTr("from %1").arg(Format.shortDate(root._startIso))];
        if (root._endsMode === root._endsOnDate && root._endIso.length > 0)
            parts.push(qsTr("until %1").arg(Format.shortDate(root._endIso)));
        else if (root._endsMode === root._endsAfter)
            parts.push(qsTr("%n time(s)", "", timesStepper.value));
        return parts.join(" · ");
    }

    function _amountPlaceholder(): string {
        switch (root._metric) {
        case GoalsController.Pages:
            return qsTr("How many pages...");
        case GoalsController.Minutes:
            return qsTr("How many minutes...");
        case GoalsController.Books:
            return qsTr("How many books...");
        default:
            return qsTr("Amount...");
        }
    }

    function _openSheet(target: string): void {
        root._sheetFor = target;
        switch (target) {
        case "start":
            rangeSheet.title = qsTr("Start date");
            rangeSheet.startIso = root._startIso;
            rangeSheet.endIso = "";
            break;
        case "end":
            rangeSheet.title = qsTr("End date");
            rangeSheet.startIso = root._endIso;
            rangeSheet.endIso = "";
            break;
        default:
            rangeSheet.title = qsTr("Goal dates");
            rangeSheet.startIso = root._spanFromIso;
            rangeSheet.endIso = root._spanToIso;
            break;
        }
        rangeSheet.open();
    }

    function _applySheet(fromIso: string, toIso: string): void {
        switch (root._sheetFor) {
        case "start":
            root._startIso = fromIso;
            break;
        case "end":
            root._endIso = fromIso;
            break;
        default:
            root._spanFromIso = fromIso;
            root._spanToIso = toIso;
            break;
        }
    }

    function _pickPeriod(period: int): void {
        root._period = period;
        if (period === GoalsController.Custom && root._spanFromIso.length === 0)
            root._openSheet("span");
    }

    function _pickEnds(mode: int): void {
        root._endsMode = mode;
        if (mode === root._endsOnDate && root._endIso.length === 0)
            root._openSheet("end");
    }

    function _submit(): void {
        if (!root._valid)
            return;
        const title = titleField.value.trim();
        if (!root._recurring) {
            root.submitted(root._metric, root._period, 1, root._target, title, root._spanFromIso, root._spanToIso || root._spanFromIso, 0);
            return;
        }
        const endIso = root._endsMode === root._endsOnDate ? root._endIso : "";
        const occurrences = root._endsMode === root._endsAfter ? timesStepper.value : 0;
        root.submitted(root._metric, root._period, everyStepper.value, root._target, title, root._startIso, endIso, occurrences);
    }

    ColumnLayout {
        id: layout
        anchors.fill: parent
        spacing: Geometry.spacing.md

        Text {
            id: heading
            Layout.fillWidth: true
            text: qsTr("New goal")
            color: Theme.textPrimary
            font.pixelSize: Styles.fontSize.bodyLarge
            font.weight: Styles.fontWeight.semibold
        }

        ChoiceRow {
            id: metricRow
            Layout.fillWidth: true
            current: root._metric
            options: [
                {
                    value: GoalsController.Books,
                    label: qsTr("Books")
                },
                {
                    value: GoalsController.Pages,
                    label: qsTr("Pages")
                },
                {
                    value: GoalsController.Minutes,
                    label: qsTr("Time")
                },
                {
                    value: GoalsController.Custom,
                    label: qsTr("Custom")
                }
            ]
            onPicked: value => root._metric = value
        }

        FormField {
            id: titleField
            Layout.fillWidth: true
            visible: root._needsTitle
            placeholder: qsTr("What are you counting? E.g. poems")
        }

        FieldLabel {
            id: repeatLabel
            Layout.fillWidth: true
            Layout.topMargin: Geometry.spacing.xs
            text: qsTr("Repeat")
        }

        ChoiceRow {
            id: periodRow
            Layout.fillWidth: true
            current: root._period
            options: [
                {
                    value: GoalsController.Day,
                    label: qsTr("Day")
                },
                {
                    value: GoalsController.Week,
                    label: qsTr("Week")
                },
                {
                    value: GoalsController.Month,
                    label: qsTr("Month")
                },
                {
                    value: GoalsController.Year,
                    label: qsTr("Year")
                },
                {
                    value: GoalsController.Custom,
                    label: qsTr("Once")
                }
            ]
            onPicked: value => root._pickPeriod(value)
        }

        ColumnLayout {
            id: recurrence
            Layout.fillWidth: true
            visible: root._recurring
            spacing: Geometry.spacing.md

            RowLayout {
                id: everyRow
                Layout.fillWidth: true
                spacing: Geometry.spacing.md

                Text {
                    id: everyText
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    text: Format.capitalized(Format.goalRecurrence(root._period, everyStepper.value))
                    color: Theme.textPrimary
                    font.pixelSize: Styles.fontSize.body
                    elide: Text.ElideRight
                }

                NumberStepper {
                    id: everyStepper
                    Layout.alignment: Qt.AlignVCenter
                    from: 1
                    to: 99
                }
            }

            TouchTarget {
                id: startTarget
                padding: 0
                onClicked: root._openSheet("start")

                Text {
                    id: startText
                    text: qsTr("Starts %1 · change").arg(Format.shortDate(root._startIso))
                    color: Theme.primary
                    font.pixelSize: Styles.fontSize.bodySmall
                    font.weight: Styles.fontWeight.semibold
                }
            }

            FieldLabel {
                id: endsLabel
                Layout.fillWidth: true
                Layout.topMargin: Geometry.spacing.xs
                text: qsTr("Ends")
            }

            ChoiceRow {
                id: endsRow
                Layout.fillWidth: true
                current: root._endsMode
                options: [
                    {
                        value: root._endsNever,
                        label: qsTr("Never")
                    },
                    {
                        value: root._endsOnDate,
                        label: qsTr("On a date")
                    },
                    {
                        value: root._endsAfter,
                        label: qsTr("After…")
                    }
                ]
                onPicked: value => root._pickEnds(value)
            }

            TouchTarget {
                id: endTarget
                visible: root._endsMode === root._endsOnDate
                padding: 0
                onClicked: root._openSheet("end")

                Text {
                    id: endText
                    text: root._endIso.length > 0 ? qsTr("Until %1 · change").arg(Format.shortDate(root._endIso)) : qsTr("Pick the end date")
                    color: root._endIso.length > 0 && root._endIso < root._startIso ? Theme.caution : Theme.primary
                    font.pixelSize: Styles.fontSize.bodySmall
                    font.weight: Styles.fontWeight.semibold
                }
            }

            RowLayout {
                id: timesRow
                Layout.fillWidth: true
                visible: root._endsMode === root._endsAfter
                spacing: Geometry.spacing.md

                Text {
                    id: timesText
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    text: qsTr("After %n time(s)", "", timesStepper.value)
                    color: Theme.textPrimary
                    font.pixelSize: Styles.fontSize.body
                    elide: Text.ElideRight
                }

                NumberStepper {
                    id: timesStepper
                    Layout.alignment: Qt.AlignVCenter
                    from: 1
                    to: 99
                }
            }
        }

        TouchTarget {
            id: spanTarget
            visible: !root._recurring
            padding: 0
            onClicked: root._openSheet("span")

            Text {
                id: spanText
                text: root._spanFromIso.length > 0 ? qsTr("%1 · change").arg(Format.compactRange(root._spanFromIso, root._spanToIso)) : qsTr("Pick the dates")
                color: Theme.primary
                font.pixelSize: Styles.fontSize.bodySmall
                font.weight: Styles.fontWeight.semibold
            }
        }

        FormField {
            id: amountField
            Layout.fillWidth: true
            Layout.topMargin: Geometry.spacing.xs
            numeric: true
            placeholder: root._amountPlaceholder()
        }

        Text {
            id: summaryText
            Layout.fillWidth: true
            visible: summaryText.text.length > 0
            text: root._summary()
            color: Theme.textSecondary
            font.pixelSize: Styles.fontSize.small
            wrapMode: Text.WordWrap
        }

        Text {
            id: hintText
            Layout.fillWidth: true
            visible: hintText.text.length > 0
            text: root._paceHint()
            color: Theme.textSecondary
            font.pixelSize: Styles.fontSize.small
        }

        PrimaryButton {
            id: createButton
            Layout.fillWidth: true
            label: qsTr("Create goal")
            enabled: root._valid
            opacity: root._valid ? 1.0 : Styles.opacity.disabled
            onClicked: root._submit()
        }
    }

    DateRangeSheet {
        id: rangeSheet
        onApplied: (fromIso, toIso) => root._applySheet(fromIso, toIso)
    }
}
