import QtQuick
import QtQuick.Controls
import Library

AbstractButton {
    id: root

    checkable: false
    focusPolicy: Qt.StrongFocus
    padding: 0
    implicitWidth: Geometry.size.toggleWidth
    implicitHeight: Geometry.size.toggleHeight

    Accessible.role: Accessible.CheckBox
    Accessible.checkable: true
    Accessible.checked: root.checked

    background: Rectangle {
        id: track
        radius: height / 2
        color: root.checked ? Theme.primary : Theme.textMuted
        border.width: root.visualFocus ? Geometry.size.themeSwatchRing : 0
        border.color: Theme.textPrimary

        Behavior on color {
            ColorAnimation {
                duration: Styles.duration.fast
            }
        }
    }

    contentItem: Item {
        id: knobArea

        Rectangle {
            id: knob
            readonly property real _inset: (knobArea.height - height) / 2

            width: Geometry.size.toggleKnob
            height: Geometry.size.toggleKnob
            radius: width / 2
            anchors.verticalCenter: parent.verticalCenter
            x: root.checked ? knobArea.width - width - knob._inset : knob._inset
            color: Theme.inkOnDark

            Behavior on x {
                NumberAnimation {
                    duration: Styles.duration.fast
                    easing.type: Easing.OutCubic
                }
            }
        }
    }
}
