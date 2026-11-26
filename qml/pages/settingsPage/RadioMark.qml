import QtQuick
import Library

Rectangle {
    id: root

    property bool checked: false

    implicitWidth: Geometry.size.radioMark
    implicitHeight: Geometry.size.radioMark
    radius: width / 2
    color: "transparent"
    border.width: root.checked ? Geometry.size.themeSwatchRing : Geometry.size.borderWidth
    border.color: root.checked ? Theme.primary : Theme.textMuted

    Rectangle {
        id: dot
        anchors.centerIn: parent
        visible: root.checked
        width: Geometry.size.radioDot
        height: Geometry.size.radioDot
        radius: width / 2
        color: Theme.primary
    }
}
