import QtQuick
import QtQuick.Layouts
import Library

PressableSurface {
    id: root

    property alias title: titleText.text
    property alias subtitle: subtitleText.text
    property alias value: valueText.text
    property bool showDivider: false
    property bool available: true
    property bool checkable: false
    property bool checked: false
    default property alias trailing: trailingSlot.data

    implicitHeight: Math.max(Geometry.size.settingsRowHeight, layout.implicitHeight + 2 * Geometry.spacing.md)
    radius: Geometry.radius.lg
    restColor: "transparent"
    pressedColor: Theme.surfaceVariant
    shadowOffset: 0
    shadowBlur: 0
    opacity: root.available ? 1.0 : Styles.opacity.disabled
    activeFocusOnTab: root.enabled
    border.width: root.activeFocus ? Geometry.size.themeSwatchRing : 0
    border.color: Theme.primary

    Accessible.role: root.checkable ? Accessible.RadioButton : Accessible.Button
    Accessible.name: root.value.length > 0 ? root.title + ", " + root.value : root.title
    Accessible.description: root.subtitle
    Accessible.checkable: root.checkable
    Accessible.checked: root.checked
    Accessible.onPressAction: root.clicked()

    Keys.onSpacePressed: root.clicked()
    Keys.onReturnPressed: root.clicked()

    RowLayout {
        id: layout
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.leftMargin: Geometry.spacing.lg
        anchors.rightMargin: Geometry.spacing.lg
        spacing: Geometry.spacing.md

        ColumnLayout {
            id: texts
            Layout.fillWidth: true
            spacing: Geometry.spacing.xxs

            Text {
                id: titleText
                Layout.fillWidth: true
                color: Theme.textPrimary
                font.pixelSize: Styles.fontSize.body
                font.weight: Styles.fontWeight.medium
                elide: Text.ElideRight
            }

            Text {
                id: subtitleText
                Layout.fillWidth: true
                visible: root.subtitle.length > 0
                color: Theme.textSecondary
                font.pixelSize: Styles.fontSize.small
                wrapMode: Text.WordWrap
            }
        }

        Text {
            id: valueText
            visible: root.value.length > 0
            color: Theme.textSecondary
            font.pixelSize: Styles.fontSize.bodySmall
        }

        Item {
            id: trailingSlot
            visible: trailingSlot.children.length > 0
            implicitWidth: trailingSlot.childrenRect.width
            implicitHeight: trailingSlot.childrenRect.height
        }
    }

    Rectangle {
        id: divider
        visible: root.showDivider
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: Geometry.spacing.lg
        anchors.rightMargin: Geometry.spacing.lg
        height: Geometry.size.borderWidth
        color: Theme.divider
    }
}
