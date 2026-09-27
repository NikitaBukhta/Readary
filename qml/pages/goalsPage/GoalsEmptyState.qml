pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Library

PaddedCard {
    id: root

    signal presetPicked(int metric, int period, int target)
    signal customRequested

    readonly property var _presets: [
        {
            metric: GoalsController.Books,
            period: GoalsController.Month,
            target: 4,
            label: qsTr("%n book(s) a month", "", 4)
        },
        {
            metric: GoalsController.Pages,
            period: GoalsController.Day,
            target: 20,
            label: qsTr("%n page(s) a day", "", 20)
        },
        {
            metric: GoalsController.Pages,
            period: GoalsController.Week,
            target: 200,
            label: qsTr("%n page(s) a week", "", 200)
        },
        {
            metric: GoalsController.Books,
            period: GoalsController.Year,
            target: 24,
            label: qsTr("%n book(s) a year", "", 24)
        }
    ]

    ColumnLayout {
        id: layout
        anchors.fill: parent
        spacing: Geometry.spacing.md

        IconGlyph {
            id: icon
            Layout.alignment: Qt.AlignHCenter
            glyph: "🎯"
            size: Geometry.size.iconHuge
        }

        Text {
            id: titleText
            Layout.fillWidth: true
            text: qsTr("No goals yet")
            color: Theme.textPrimary
            font.pixelSize: Styles.fontSize.title
            font.weight: Styles.fontWeight.bold
            horizontalAlignment: Text.AlignHCenter
        }

        Text {
            id: messageText
            Layout.fillWidth: true
            text: qsTr("Set a target and Readary tracks it from your reading sessions and finished books. Start with one of these:")
            color: Theme.textSecondary
            font.pixelSize: Styles.fontSize.body
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
        }

        Flow {
            id: presets
            Layout.fillWidth: true
            Layout.topMargin: Geometry.spacing.xs
            spacing: Geometry.spacing.sm

            Repeater {
                id: presetRepeater
                model: root._presets

                delegate: FilterChip {
                    id: presetChip

                    required property var modelData

                    label: presetChip.modelData.label
                    selected: true
                    onClicked: root.presetPicked(presetChip.modelData.metric, presetChip.modelData.period, presetChip.modelData.target)
                }
            }
        }

        SecondaryButton {
            id: customButton
            Layout.fillWidth: true
            Layout.topMargin: Geometry.spacing.xs
            label: qsTr("Create your own")
            onClicked: root.customRequested()
        }
    }
}
