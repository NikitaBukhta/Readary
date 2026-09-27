pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Library

PaddedCard {
    id: root

    property var goalId: 0
    property int metric: GoalsController.Books
    property int period: GoalsController.Month
    property int repeatEvery: 1
    property string title: ""
    property int target: 0
    property int current: 0
    property real ratio: 0
    property int pace: GoalsController.OnTrack
    property int daysLeft: 0
    property int perDayNeeded: 0
    property string periodStart: ""
    property string periodEnd: ""
    property bool archived: false
    property bool manual: false

    signal deleteRequested(var goalId)
    signal stepRequested(var goalId, int delta)

    readonly property bool _done: root.pace === GoalsController.Done
    readonly property bool _running: root.pace === GoalsController.Behind || root.pace === GoalsController.OnTrack || root.pace === GoalsController.Ahead
    readonly property int _remaining: Math.max(0, root.target - root.current)

    function _toGo(): string {
        switch (root.metric) {
        case GoalsController.Pages:
            return qsTr("%n page(s) a day", "", root.perDayNeeded);
        case GoalsController.Minutes:
            return qsTr("%1 a day").arg(Format.goalAmount(root.metric, root.perDayNeeded));
        case GoalsController.Books:
            return qsTr("%n book(s) to go", "", root._remaining);
        default:
            return qsTr("%n to go", "", root._remaining);
        }
    }

    function _status(): string {
        switch (root.pace) {
        case GoalsController.Done:
            return qsTr("Goal reached!");
        case GoalsController.Missed:
            return qsTr("Not reached");
        case GoalsController.Upcoming:
            return qsTr("Starts %1").arg(Format.shortDate(root.periodStart));
        case GoalsController.Behind:
            return qsTr("Behind pace · %1").arg(root._toGo());
        case GoalsController.Ahead:
            return qsTr("Ahead of pace · %1").arg(root._toGo());
        default:
            return qsTr("On track · %1").arg(root._toGo());
        }
    }

    function _statusColor(): color {
        switch (root.pace) {
        case GoalsController.Done:
        case GoalsController.Ahead:
        case GoalsController.OnTrack:
            return Theme.positive;
        case GoalsController.Behind:
            return Theme.caution;
        default:
            return Theme.textMuted;
        }
    }

    contentPadding: Geometry.spacing.lg
    opacity: root.archived ? Styles.opacity.pressed : 1.0

    ColumnLayout {
        id: layout
        anchors.fill: parent
        spacing: Geometry.spacing.md

        RowLayout {
            id: heading
            Layout.fillWidth: true
            spacing: Geometry.spacing.sm

            IconGlyph {
                id: goalIcon
                glyph: root._done ? "✅" : "🎯"
                size: Geometry.size.iconMd
            }

            Text {
                id: titleText
                Layout.fillWidth: true
                text: Format.goalTitle(root.metric, root.period, root.repeatEvery, root.title)
                color: Theme.textPrimary
                font.pixelSize: Styles.fontSize.bodyLarge
                font.weight: Styles.fontWeight.semibold
                elide: Text.ElideRight
            }

            Text {
                id: periodText
                text: Format.goalPeriod(root.period, root.repeatEvery, root.periodStart, root.periodEnd)
                color: Theme.textSecondary
                font.pixelSize: Styles.fontSize.bodySmall
            }

            TouchTarget {
                id: menuTarget
                padding: Geometry.spacing.xs
                onClicked: goalMenu.open()

                Text {
                    id: menuGlyph
                    text: "⋮"
                    color: Theme.textMuted
                    font.pixelSize: Styles.fontSize.title
                    font.weight: Styles.fontWeight.bold
                }

                ActionMenu {
                    id: goalMenu
                    x: menuTarget.width - goalMenu.width
                    y: menuTarget.height + Geometry.spacing.xs
                    actions: [
                        {
                            id: "delete",
                            glyph: "🗑️",
                            label: qsTr("Delete goal")
                        }
                    ]
                    onTriggered: root.deleteRequested(root.goalId)
                }
            }
        }

        RowLayout {
            id: progressRow
            Layout.fillWidth: true
            spacing: Geometry.spacing.md

            ProgressBar {
                id: bar
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                implicitHeight: Styles.progressBar.xl
                progress: root.ratio
                trackColor: Theme.searchBackground
                progressColor: root._done ? Theme.positive : Theme.primary
            }

            Text {
                id: countText
                Layout.alignment: Qt.AlignVCenter
                text: qsTr("%1/%2").arg(Format.goalAmount(root.metric, root.current)).arg(Format.goalAmount(root.metric, root.target))
                color: Theme.textPrimary
                font.pixelSize: Styles.fontSize.bodyLarge
                font.weight: Styles.fontWeight.bold
            }
        }

        RowLayout {
            id: footer
            Layout.fillWidth: true
            spacing: Geometry.spacing.sm

            Text {
                id: statusText
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                text: root._status()
                color: root._statusColor()
                font.pixelSize: Styles.fontSize.small
                font.weight: Styles.fontWeight.medium
                wrapMode: Text.WordWrap
            }

            Text {
                id: daysLeftText
                Layout.alignment: Qt.AlignVCenter
                visible: root._running && !root.manual
                text: root.daysLeft > 1 ? qsTr("%n day(s) left", "", root.daysLeft) : qsTr("Last day")
                color: Theme.textMuted
                font.pixelSize: Styles.fontSize.small
            }

            IconButton {
                id: minusButton
                Layout.alignment: Qt.AlignVCenter
                visible: root.manual && !root.archived
                enabled: root.current > 0
                opacity: minusButton.enabled ? (minusButton.pressed ? Styles.opacity.pressed : 1.0) : Styles.opacity.disabled
                diameter: Geometry.size.stepButton
                restColor: Theme.primarySoft
                iconGlyph: "−"
                iconColor: Theme.primary
                onClicked: root.stepRequested(root.goalId, -1)
            }

            IconButton {
                id: plusButton
                Layout.alignment: Qt.AlignVCenter
                visible: root.manual && !root.archived
                diameter: Geometry.size.stepButton
                iconGlyph: "+"
                onClicked: root.stepRequested(root.goalId, 1)
            }
        }
    }
}
