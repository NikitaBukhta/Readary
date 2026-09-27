import QtQuick
import QtQuick.Layouts
import Library

PressableSurface {
    id: root

    property alias label: labelText.text
    property alias valueText: valueLabel.text
    property real progress: 0
    property bool empty: false

    implicitHeight: layout.implicitHeight + 2 * Geometry.spacing.lg
    pressedColor: Theme.surface
    opacity: root.pressed ? Styles.opacity.pressed : 1.0

    RowLayout {
        id: layout
        anchors {
            left: parent.left
            right: parent.right
            leftMargin: Geometry.spacing.xl
            rightMargin: Geometry.spacing.xl
            verticalCenter: parent.verticalCenter
        }

        spacing: Geometry.spacing.lg

        ColumnLayout {
            id: texts
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            spacing: Geometry.spacing.xs

            Text {
                id: labelText
                Layout.fillWidth: true
                font.capitalization: Font.AllUppercase
                color: Theme.textSecondary
                font.pixelSize: Styles.fontSize.caption
                font.weight: Styles.fontWeight.semibold
                font.letterSpacing: Styles.captionLetterSpacing
                elide: Text.ElideRight
            }

            Text {
                id: valueLabel
                Layout.fillWidth: true
                color: root.empty ? Theme.primary : Theme.textPrimary
                font.pixelSize: root.empty ? Styles.fontSize.bodyLarge : Styles.fontSize.titleMedium
                font.weight: Styles.fontWeight.bold
                wrapMode: Text.WordWrap
            }
        }

        Item {
            id: ringBox
            Layout.preferredWidth: Geometry.size.goalRing
            Layout.preferredHeight: Geometry.size.goalRing
            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter

            IconGlyph {
                id: emptyGlyph
                anchors.centerIn: parent
                visible: root.empty
                glyph: "🎯"
                size: Geometry.size.iconHuge
            }

            Rectangle {
                id: outerRing
                anchors.fill: parent
                visible: !root.empty
                radius: width / 2
                color: "transparent"
                border.width: Geometry.size.goalRingStroke
                border.color: Theme.primary

                ProgressRing {
                    id: ring
                    anchors.fill: parent
                    anchors.margins: Geometry.spacing.sm
                    strokeWidth: Geometry.size.goalRingStroke
                    progress: root.progress
                }

                Text {
                    id: percentText
                    anchors.fill: parent
                    text: qsTr("%1%").arg(Math.round(root.progress * 100))
                    color: Theme.primary
                    font.pixelSize: Styles.fontSize.bodySmall
                    font.weight: Styles.fontWeight.bold
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }
}
