pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Library

ColumnLayout {
    id: root

    property var themes: []
    property string current: ""

    signal picked(string themeId)

    readonly property int _columns: 5

    spacing: Geometry.spacing.md

    component SwatchSection: GridLayout {
        id: section

        property bool dark: false

        Layout.fillWidth: true
        columns: root._columns
        columnSpacing: Geometry.spacing.xs
        rowSpacing: Geometry.spacing.md

        Repeater {
            id: repeater
            model: root.themes.filter(entry => entry.palette.dark === section.dark)

            delegate: AbstractButton {
                id: cell

                required property var modelData
                readonly property bool selected: cell.modelData.id === root.current

                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.minimumHeight: Geometry.size.touchTarget
                focusPolicy: Qt.StrongFocus
                padding: Geometry.spacing.xxs

                Accessible.role: Accessible.RadioButton
                Accessible.name: cell.modelData.label
                Accessible.checkable: true
                Accessible.checked: cell.selected

                onClicked: root.picked(cell.modelData.id)

                contentItem: ColumnLayout {
                    id: cellContent
                    spacing: Geometry.spacing.xs

                    Rectangle {
                        id: ring
                        Layout.alignment: Qt.AlignHCenter
                        implicitWidth: Geometry.size.themeSwatch + 2 * Geometry.size.themeSwatchRing
                        implicitHeight: implicitWidth
                        radius: width / 2
                        color: "transparent"
                        border.width: Geometry.size.themeSwatchRing
                        border.color: cell.selected || cell.visualFocus ? Theme.textPrimary : "transparent"

                        Rectangle {
                            id: circle
                            anchors.centerIn: parent
                            width: Geometry.size.themeSwatch - Geometry.size.themeSwatchRing
                            height: width
                            radius: width / 2
                            color: cell.modelData.palette.primary
                            border.width: Geometry.size.themeSwatchBand
                            border.color: cell.modelData.palette.background

                            IconGlyph {
                                id: check
                                anchors.centerIn: parent
                                visible: cell.selected
                                glyph: "✓"
                                color: cell.modelData.palette.primaryContent
                                size: Geometry.size.iconSm
                            }
                        }

                        Rectangle {
                            id: outline
                            anchors.centerIn: parent
                            width: circle.width
                            height: width
                            radius: width / 2
                            color: "transparent"
                            border.width: Geometry.size.borderWidth
                            border.color: Theme.divider
                        }
                    }

                    Text {
                        id: label
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        text: cell.modelData.label
                        color: cell.selected ? Theme.textPrimary : Theme.textSecondary
                        font.pixelSize: Styles.fontSize.caption
                        font.weight: cell.selected ? Styles.fontWeight.semibold : Styles.fontWeight.regular
                        fontSizeMode: Text.HorizontalFit
                        minimumPixelSize: Styles.fontSize.micro
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }

    SwatchSection {
        id: lightSection
        dark: false
    }

    SwatchSection {
        id: darkSection
        dark: true
    }
}
