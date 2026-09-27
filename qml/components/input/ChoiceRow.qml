pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Library

RowLayout {
    id: root

    property var options: []
    property int current: -1

    signal picked(int value)

    spacing: Geometry.spacing.sm

    Repeater {
        id: repeater
        model: root.options

        delegate: FilterChip {
            id: chip

            required property var modelData

            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.preferredHeight: Geometry.size.choiceChipHeight
            label: chip.modelData.label
            selected: chip.modelData.value === root.current
            onClicked: root.picked(chip.modelData.value)
        }
    }
}
