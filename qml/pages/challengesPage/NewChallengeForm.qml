pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Library

PaddedCard {
    id: root

    signal submitted(string title, string description, string icon, int metric, int target, string filter, string endIso)

    readonly property int _noDeadline: 0
    readonly property int _week: 1
    readonly property int _month: 2
    readonly property int _quarter: 3
    readonly property int _onDate: 4

    readonly property var _icons: ["⭐", "🐉", "📚", "🔥", "🚀", "🧙", "🌍", "💎", "🏔️", "🎨", "🧩", "☕"]

    property string _icon: root._icons[0]
    property int _metric: ChallengesController.BooksFinished
    property int _deadline: root._noDeadline
    property string _dateIso: ""

    readonly property int _target: Number(targetField.value) || 0
    readonly property bool _needsFilter: root._metric === ChallengesController.GenreBooks || root._metric === ChallengesController.AuthorBooks
    readonly property string _filter: filterField.value.trim()
    readonly property string _endIso: root._endIsoFor(root._deadline)
    readonly property bool _valid: titleField.value.trim().length > 0 && root._target > 0 && (!root._needsFilter || root._filter.length > 0) && (root._deadline !== root._onDate || root._dateIso.length > 0)

    function reset(): void {
        root._icon = root._icons[0];
        root._metric = ChallengesController.BooksFinished;
        root._deadline = root._noDeadline;
        root._dateIso = "";
        titleField.setValue("");
        descriptionField.setValue("");
        filterField.setValue("");
        targetField.setValue("");
    }

    function prefill(title: string, icon: string, metric: int, target: int, filter: string, deadline: int): void {
        root.reset();
        root._icon = icon;
        root._metric = metric;
        root._deadline = deadline;
        titleField.setValue(title);
        targetField.setValue(String(target));
        filterField.setValue(filter);
    }

    function _todayIso(): string {
        const now = new Date();
        return Format.isoDate(now.getFullYear(), now.getMonth() + 1, now.getDate());
    }

    // The day before the same date `months` later, clamped so Jan 31 + 1 month
    // ends on Feb 27/28 rather than spilling into March.
    function _monthsAhead(now: var, months: int): var {
        const lastDay = new Date(now.getFullYear(), now.getMonth() + months + 1, 0).getDate();
        return new Date(now.getFullYear(), now.getMonth() + months, Math.min(now.getDate(), lastDay) - 1);
    }

    function _endIsoFor(deadline: int): string {
        const now = new Date();
        let end;
        switch (deadline) {
        case root._week:
            end = new Date(now.getFullYear(), now.getMonth(), now.getDate() + 6);
            break;
        case root._month:
            end = root._monthsAhead(now, 1);
            break;
        case root._quarter:
            end = root._monthsAhead(now, 3);
            break;
        case root._onDate:
            return root._dateIso;
        default:
            return "";
        }
        return Format.isoDate(end.getFullYear(), end.getMonth() + 1, end.getDate());
    }

    function _targetPlaceholder(): string {
        switch (root._metric) {
        case ChallengesController.PagesRead:
            return qsTr("How many pages...");
        case ChallengesController.MinutesRead:
            return qsTr("How many minutes...");
        case ChallengesController.ReadingStreak:
            return qsTr("How many days in a row...");
        case ChallengesController.DistinctGenres:
            return qsTr("How many genres...");
        case ChallengesController.DistinctAuthors:
            return qsTr("How many authors...");
        case ChallengesController.Manual:
            return qsTr("How many steps...");
        default:
            return qsTr("How many books...");
        }
    }

    function _preview(): string {
        if (root._target <= 0)
            return "";
        const parts = [ChallengeText.description(root._metric, 0, root._target, root._filter || "…")];
        if (root._endIso.length > 0)
            parts.push(qsTr("by %1").arg(Format.shortDate(root._endIso)));
        else
            parts.push(qsTr("no deadline"));
        return parts.join(" · ");
    }

    function _countingNote(): string {
        switch (root._metric) {
        case ChallengesController.Manual:
            return qsTr("You count this one yourself with + and −.");
        case ChallengesController.BooksFinished:
        case ChallengesController.GenreBooks:
        case ChallengesController.AuthorBooks:
        case ChallengesController.DistinctGenres:
        case ChallengesController.DistinctAuthors:
            return qsTr("Counts from today on. A finished book is dated by its last logged reading session, so log at least one with the timer or by hand.");
        default:
            return qsTr("Counts your reading from today on.");
        }
    }

    function _pickDeadline(value: int): void {
        root._deadline = value;
        if (value === root._onDate && root._dateIso.length === 0)
            dateSheet.open();
    }

    function _submit(): void {
        if (root._valid)
            root.submitted(titleField.value.trim(), descriptionField.value.trim(), root._icon, root._metric, root._target, root._needsFilter ? root._filter : "", root._endIso);
    }

    ColumnLayout {
        id: layout
        anchors.fill: parent
        spacing: Geometry.spacing.md

        Text {
            id: heading
            Layout.fillWidth: true
            text: qsTr("New challenge")
            color: Theme.textPrimary
            font.pixelSize: Styles.fontSize.bodyLarge
            font.weight: Styles.fontWeight.semibold
        }

        Flow {
            id: iconFlow
            Layout.fillWidth: true
            spacing: Geometry.spacing.sm

            Repeater {
                id: iconRepeater
                model: root._icons

                delegate: Rectangle {
                    id: iconChoice

                    required property string modelData

                    implicitWidth: Geometry.size.emojiChoice
                    implicitHeight: Geometry.size.emojiChoice
                    radius: Geometry.radius.md
                    color: iconChoice.modelData === root._icon ? Theme.primarySoft : Theme.surfaceVariant
                    border.width: iconChoice.modelData === root._icon ? Geometry.size.borderWidth * 2 : 0
                    border.color: Theme.primary

                    IconGlyph {
                        id: iconChoiceGlyph
                        anchors.centerIn: parent
                        glyph: iconChoice.modelData
                        size: Geometry.size.iconLg
                    }

                    MouseArea {
                        id: iconPress
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root._icon = iconChoice.modelData
                    }
                }
            }
        }

        FormField {
            id: titleField
            Layout.fillWidth: true
            placeholder: qsTr("Name it, e.g. Summer of fantasy")
        }

        FieldLabel {
            id: kindLabel
            Layout.fillWidth: true
            Layout.topMargin: Geometry.spacing.xs
            text: qsTr("What counts")
        }

        Flow {
            id: kindFlow
            Layout.fillWidth: true
            spacing: Geometry.spacing.sm

            Repeater {
                id: kindRepeater
                model: [
                    {
                        value: ChallengesController.BooksFinished,
                        label: qsTr("Books")
                    },
                    {
                        value: ChallengesController.PagesRead,
                        label: qsTr("Pages")
                    },
                    {
                        value: ChallengesController.MinutesRead,
                        label: qsTr("Time")
                    },
                    {
                        value: ChallengesController.GenreBooks,
                        label: qsTr("A genre")
                    },
                    {
                        value: ChallengesController.AuthorBooks,
                        label: qsTr("An author")
                    },
                    {
                        value: ChallengesController.DistinctGenres,
                        label: qsTr("Genre variety")
                    },
                    {
                        value: ChallengesController.DistinctAuthors,
                        label: qsTr("Author variety")
                    },
                    {
                        value: ChallengesController.ReadingStreak,
                        label: qsTr("Streak")
                    },
                    {
                        value: ChallengesController.Manual,
                        label: qsTr("By hand")
                    }
                ]

                delegate: FilterChip {
                    id: kindChip

                    required property var modelData

                    label: kindChip.modelData.label
                    selected: kindChip.modelData.value === root._metric
                    onClicked: root._metric = kindChip.modelData.value
                }
            }
        }

        FormField {
            id: filterField
            Layout.fillWidth: true
            visible: root._needsFilter
            placeholder: root._metric === ChallengesController.GenreBooks ? qsTr("Which genre?") : qsTr("Which author?")
        }

        Flow {
            id: suggestionFlow
            Layout.fillWidth: true
            visible: root._needsFilter && suggestionRepeater.count > 0
            spacing: Geometry.spacing.xs

            Repeater {
                id: suggestionRepeater
                model: root._metric === ChallengesController.GenreBooks ? ChallengesController.genreSuggestions : (root._metric === ChallengesController.AuthorBooks ? ChallengesController.authorSuggestions : [])

                delegate: FilterChip {
                    id: suggestionChip

                    required property string modelData

                    label: suggestionChip.modelData
                    selected: suggestionChip.modelData.toLowerCase() === root._filter.toLowerCase()
                    onClicked: filterField.setValue(suggestionChip.modelData)
                }
            }
        }

        FormField {
            id: targetField
            Layout.fillWidth: true
            numeric: true
            placeholder: root._targetPlaceholder()
        }

        FieldLabel {
            id: deadlineLabel
            Layout.fillWidth: true
            Layout.topMargin: Geometry.spacing.xs
            text: qsTr("Deadline")
        }

        Flow {
            id: deadlineFlow
            Layout.fillWidth: true
            spacing: Geometry.spacing.sm

            Repeater {
                id: deadlineRepeater
                model: [
                    {
                        value: root._noDeadline,
                        label: qsTr("None")
                    },
                    {
                        value: root._week,
                        label: qsTr("A week")
                    },
                    {
                        value: root._month,
                        label: qsTr("A month")
                    },
                    {
                        value: root._quarter,
                        label: qsTr("3 months")
                    },
                    {
                        value: root._onDate,
                        label: root._dateIso.length > 0 ? Format.shortDate(root._dateIso) : qsTr("Pick a date")
                    }
                ]

                delegate: FilterChip {
                    id: deadlineChip

                    required property var modelData

                    label: deadlineChip.modelData.label
                    selected: deadlineChip.modelData.value === root._deadline
                    onClicked: deadlineChip.modelData.value === root._onDate ? dateSheet.open() : root._pickDeadline(deadlineChip.modelData.value)
                }
            }
        }

        FormField {
            id: descriptionField
            Layout.fillWidth: true
            Layout.topMargin: Geometry.spacing.xs
            placeholder: qsTr("A note for yourself (optional)")
        }

        Text {
            id: previewText
            Layout.fillWidth: true
            visible: previewText.text.length > 0
            text: root._preview()
            color: Theme.textSecondary
            font.pixelSize: Styles.fontSize.small
            wrapMode: Text.WordWrap
        }

        Text {
            id: countingText
            Layout.fillWidth: true
            text: root._countingNote()
            color: Theme.textMuted
            font.pixelSize: Styles.fontSize.small
            wrapMode: Text.WordWrap
        }

        PrimaryButton {
            id: createButton
            Layout.fillWidth: true
            label: qsTr("Create challenge")
            enabled: root._valid
            opacity: root._valid ? 1.0 : Styles.opacity.disabled
            onClicked: root._submit()
        }
    }

    DateRangeSheet {
        id: dateSheet
        title: qsTr("Deadline")
        startIso: root._dateIso
        onApplied: (fromIso, toIso) => {
            const picked = toIso > fromIso ? toIso : fromIso;
            if (picked >= root._todayIso()) {
                root._dateIso = picked;
                root._deadline = root._onDate;
            } else {
                ToastService.show(qsTr("Pick a day from today on"));
            }
        }
    }
}
