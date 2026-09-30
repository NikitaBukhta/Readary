pragma ComponentBehavior: Bound
import QtQuick
import Library

Flickable {
    id: root

    property var options: []
    property int current: -1

    signal picked(int value)

    implicitHeight: row.implicitHeight
    contentWidth: row.implicitWidth
    contentHeight: row.implicitHeight
    flickableDirection: Flickable.HorizontalFlick
    boundsBehavior: Flickable.StopAtBounds
    clip: true

    Row {
        id: row
        spacing: Geometry.spacing.sm

        Repeater {
            id: repeater
            model: root.options

            delegate: Rectangle {
                id: tab

                required property var modelData

                readonly property bool _selected: tab.modelData.value === root.current

                implicitWidth: tabLabel.implicitWidth + 2 * Geometry.spacing.lg
                implicitHeight: Geometry.size.choiceChipHeight
                radius: Geometry.radius.pill
                color: tab._selected ? Theme.primary : Theme.surfaceVariant
                opacity: tabPress.pressed ? Styles.opacity.pressed : 1.0

                Behavior on color {
                    ColorAnimation {
                        duration: Styles.duration.fast
                    }
                }

                Text {
                    id: tabLabel
                    anchors.centerIn: parent
                    text: tab.modelData.label
                    color: tab._selected ? Theme.primaryContent : Theme.textSecondary
                    font.pixelSize: Styles.fontSize.bodySmall
                    font.weight: tab._selected ? Styles.fontWeight.bold : Styles.fontWeight.medium
                }

                MouseArea {
                    id: tabPress
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.picked(tab.modelData.value)
                }
            }
        }
    }
}
