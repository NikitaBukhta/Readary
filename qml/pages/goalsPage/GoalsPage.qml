pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Library

Page {
    id: root

    readonly property int _sidePadding: Geometry.spacing.xxl
    readonly property var _goals: GoalsController.goals

    property bool _formOpen: false
    property var _pendingDeleteId: 0

    Component.onCompleted: GoalsController.refresh()

    function _toggleForm(): void {
        root._formOpen = !root._formOpen;
        if (root._formOpen)
            scroll.contentY = 0;
    }

    function _create(metric: int, period: int, repeatEvery: int, target: int, title: string, startIso: string, endIso: string, occurrences: int): void {
        if (GoalsController.createGoal(metric, period, repeatEvery, target, title, startIso, endIso, occurrences)) {
            root._formOpen = false;
            ToastService.show(qsTr("Goal created"));
        } else {
            ToastService.show(qsTr("Could not create the goal"));
        }
    }

    function _askDelete(goalId: var): void {
        root._pendingDeleteId = goalId;
        deleteLoader.active = true;
        (deleteLoader.item as ConfirmDialog).open();
    }

    component SectionCaption: Text {
        Layout.fillWidth: true
        Layout.topMargin: Geometry.spacing.sm
        color: Theme.textSecondary
        font.pixelSize: Styles.fontSize.small
        font.weight: Styles.fontWeight.semibold
        font.letterSpacing: Styles.captionLetterSpacing
    }

    component GoalDelegate: GoalProgressCard {
        id: card

        required property var model
        property bool showArchived: false

        Layout.fillWidth: true
        visible: card.archived === card.showArchived
        archived: card.model.archived
        goalId: card.model.goalId
        metric: card.model.metric
        period: card.model.period
        repeatEvery: card.model.repeatEvery
        title: card.model.title
        target: card.model.target
        current: card.model.current
        ratio: card.model.ratio
        pace: card.model.pace
        daysLeft: card.model.daysLeft
        perDayNeeded: card.model.perDayNeeded
        periodStart: card.model.periodStart
        periodEnd: card.model.periodEnd
        manual: card.model.manual
        onDeleteRequested: goalId => root._askDelete(goalId)
        onStepRequested: (goalId, delta) => GoalsController.adjustProgress(goalId, delta)
    }

    ColumnLayout {
        id: page
        anchors.fill: parent
        spacing: 0

        RowLayout {
            id: header
            Layout.fillWidth: true
            Layout.leftMargin: root._sidePadding
            Layout.rightMargin: root._sidePadding
            Layout.topMargin: root._sidePadding
            spacing: Geometry.spacing.md

            Text {
                id: titleText
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                text: qsTr("Goals")
                color: Theme.textPrimary
                font.pixelSize: Styles.fontSize.titleLarge
                font.weight: Styles.fontWeight.bold
                elide: Text.ElideRight
            }

            IconButton {
                id: addButton
                Layout.alignment: Qt.AlignVCenter
                diameter: Geometry.size.avatarMd
                iconGlyph: "+"
                rotation: root._formOpen ? 45 : 0
                onClicked: root._toggleForm()

                Behavior on rotation {
                    NumberAnimation {
                        duration: Styles.duration.normal
                        easing.type: Easing.OutCubic
                    }
                }
            }
        }

        Flickable {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: Geometry.spacing.lg
            contentWidth: width
            contentHeight: content.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                id: scrollBar
                policy: ScrollBar.AlwaysOff
            }

            ColumnLayout {
                id: content
                x: root._sidePadding
                width: scroll.width - (2 * root._sidePadding)
                spacing: Geometry.spacing.md

                // The form (with its calendar sheet) and the empty state are
                // built only while shown; a fresh form each time also means it
                // opens blank without a reset.
                Loader {
                    id: formLoader
                    Layout.fillWidth: true
                    Layout.topMargin: Geometry.spacing.xs
                    active: root._formOpen
                    visible: formLoader.active

                    sourceComponent: NewGoalForm {
                        onSubmitted: (metric, period, repeatEvery, target, title, startIso, endIso, occurrences) => root._create(metric, period, repeatEvery, target, title, startIso, endIso, occurrences)
                    }
                }

                Loader {
                    id: emptyLoader
                    Layout.fillWidth: true
                    Layout.topMargin: Geometry.spacing.xs
                    active: !root._formOpen && root._goals.activeCount === 0
                    visible: emptyLoader.active

                    sourceComponent: GoalsEmptyState {
                        onPresetPicked: (metric, period, target) => root._create(metric, period, 1, target, "", "", "", 0)
                        onCustomRequested: root._toggleForm()
                    }
                }

                SectionCaption {
                    id: activeCaption
                    visible: root._goals.activeCount > 0
                    text: qsTr("Current goals").toUpperCase()
                }

                Repeater {
                    id: activeRepeater
                    model: root._goals

                    delegate: GoalDelegate {
                        showArchived: false
                    }
                }

                SectionCaption {
                    id: archivedCaption
                    visible: root._goals.archivedCount > 0
                    text: qsTr("Past goals").toUpperCase()
                }

                Repeater {
                    id: archivedRepeater
                    model: root._goals

                    delegate: GoalDelegate {
                        showArchived: true
                    }
                }

                Item {
                    id: bottomSpacer
                    Layout.fillWidth: true
                    Layout.preferredHeight: Geometry.spacing.xl
                }
            }
        }
    }

    Loader {
        id: deleteLoader
        anchors.fill: parent
        active: false

        sourceComponent: ConfirmDialog {
            title: qsTr("Delete this goal?")
            message: qsTr("Its progress is not lost — books and reading sessions stay in your library.")
            confirmLabel: qsTr("Delete")
            onConfirmed: GoalsController.deleteGoal(root._pendingDeleteId)
        }
    }
}
