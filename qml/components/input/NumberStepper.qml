import QtQuick
import QtQuick.Layouts
import Library

RowLayout {
    id: root

    property int value: 1
    property int from: 1
    property int to: 99

    spacing: Geometry.spacing.sm

    IconButton {
        id: minusButton
        Layout.alignment: Qt.AlignVCenter
        enabled: root.value > root.from
        opacity: minusButton.enabled ? (minusButton.pressed ? Styles.opacity.pressed : 1.0) : Styles.opacity.disabled
        diameter: Geometry.size.stepButton
        restColor: Theme.primarySoft
        iconGlyph: "−"
        iconColor: Theme.primary
        onClicked: root.value = Math.max(root.from, root.value - 1)
    }

    Text {
        id: valueText
        Layout.alignment: Qt.AlignVCenter
        Layout.minimumWidth: Geometry.size.stepButton
        horizontalAlignment: Text.AlignHCenter
        text: String(root.value)
        color: Theme.textPrimary
        font.pixelSize: Styles.fontSize.bodyLarge
        font.weight: Styles.fontWeight.bold
    }

    IconButton {
        id: plusButton
        Layout.alignment: Qt.AlignVCenter
        enabled: root.value < root.to
        opacity: plusButton.enabled ? (plusButton.pressed ? Styles.opacity.pressed : 1.0) : Styles.opacity.disabled
        diameter: Geometry.size.stepButton
        iconGlyph: "+"
        onClicked: root.value = Math.min(root.to, root.value + 1)
    }
}
