pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Library

Page {
    id: root

    readonly property int _sidePadding: Geometry.spacing.xxl

    readonly property var _backgrounds: [
        {
            value: SettingsController.Genre,
            title: qsTr("By genre"),
            subtitle: qsTr("The background is picked automatically")
        },
        {
            value: SettingsController.CoverBlur,
            title: qsTr("Blurred cover"),
            subtitle: qsTr("A blurred cover as the background")
        },
        {
            value: SettingsController.Plain,
            title: qsTr("No background"),
            subtitle: qsTr("Only the theme's own background")
        }
    ]

    readonly property var _languageActions: SettingsController.languageModel.available.map(code => ({
                "id": String(code),
                "label": SettingsController.languageModel.label(code),
                "selected": code === SettingsController.languageModel.current
            }))

    component SectionCaption: Text {
        Layout.fillWidth: true
        Layout.topMargin: Geometry.spacing.xl
        Layout.bottomMargin: Geometry.spacing.sm
        color: Theme.textSecondary
        font.pixelSize: Styles.fontSize.small
        font.weight: Styles.fontWeight.semibold
        font.letterSpacing: Styles.captionLetterSpacing
        font.capitalization: Font.AllUppercase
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

            TouchTarget {
                id: backTarget
                Layout.alignment: Qt.AlignVCenter
                onClicked: NavigationController.goBack()

                IconGlyph {
                    id: backIcon
                    glyph: "←"
                    color: Theme.primary
                    size: Geometry.size.iconLg
                }
            }

            Text {
                id: titleText
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                text: qsTr("Settings")
                color: Theme.textPrimary
                font.pixelSize: Styles.fontSize.titleMedium
                font.weight: Styles.fontWeight.bold
                elide: Text.ElideRight
            }
        }

        Flickable {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: width
            contentHeight: content.implicitHeight + root._sidePadding
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AlwaysOff
            }

            ColumnLayout {
                id: content
                x: root._sidePadding
                width: scroll.width - 2 * root._sidePadding
                spacing: 0

                SectionCaption {
                    id: themeCaption
                    text: qsTr("App theme")
                }

                PaddedCard {
                    id: themeCard
                    Layout.fillWidth: true
                    contentPadding: Geometry.spacing.lg

                    ThemeSwatchGrid {
                        id: themeGrid
                        width: parent.width
                        themes: Theme.availableThemes
                        current: Theme.currentTheme
                        onPicked: themeId => Theme.setTheme(themeId)
                    }
                }

                SectionCaption {
                    id: backgroundCaption
                    text: qsTr("Reading background")
                }

                PaddedCard {
                    id: backgroundCard
                    Layout.fillWidth: true
                    contentPadding: 0

                    ColumnLayout {
                        id: backgroundList
                        width: parent.width
                        spacing: 0

                        Repeater {
                            id: backgroundRepeater
                            model: root._backgrounds

                            delegate: SettingsRow {
                                id: backgroundRow

                                required property var modelData
                                required property int index

                                Layout.fillWidth: true
                                title: backgroundRow.modelData.title
                                subtitle: backgroundRow.modelData.subtitle
                                showDivider: backgroundRow.index < root._backgrounds.length - 1
                                checkable: true
                                checked: SettingsController.readingBackground === backgroundRow.modelData.value
                                onClicked: SettingsController.readingBackground = backgroundRow.modelData.value

                                RadioMark {
                                    id: radio
                                    checked: backgroundRow.checked
                                }
                            }
                        }
                    }
                }

                SectionCaption {
                    id: readingCaption
                    text: qsTr("Reading")
                }

                PaddedCard {
                    id: readingCard
                    Layout.fillWidth: true
                    contentPadding: 0

                    SettingsRow {
                        id: autoOpenRow
                        width: parent.width
                        title: qsTr("Auto-open the e-book")
                        subtitle: qsTr("When you continue reading, the book opens automatically with the timer running")
                        onClicked: SettingsController.autoOpenBook = !SettingsController.autoOpenBook

                        ToggleSwitch {
                            id: autoOpenSwitch
                            checked: SettingsController.autoOpenBook
                            Accessible.name: autoOpenRow.title
                            onClicked: SettingsController.autoOpenBook = !SettingsController.autoOpenBook
                        }
                    }
                }

                SectionCaption {
                    id: generalCaption
                    text: qsTr("General")
                }

                PaddedCard {
                    id: generalCard
                    Layout.fillWidth: true
                    contentPadding: 0

                    ColumnLayout {
                        id: generalList
                        width: parent.width
                        spacing: 0

                        SettingsRow {
                            id: languageRow
                            Layout.fillWidth: true
                            title: qsTr("Language")
                            value: SettingsController.languageModel.label(SettingsController.languageModel.current)
                            showDivider: true
                            onClicked: languageMenu.open()

                            IconGlyph {
                                id: languageChevron
                                glyph: "›"
                                rotation: 90
                                color: Theme.textSecondary
                                size: Geometry.size.iconSm
                            }
                        }

                        SettingsRow {
                            id: syncRow
                            Layout.fillWidth: true
                            title: qsTr("Sync")
                            value: qsTr("Soon")
                            showDivider: true
                            available: false
                            enabled: false
                        }

                        SettingsRow {
                            id: privacyRow
                            Layout.fillWidth: true
                            title: qsTr("Privacy")
                            showDivider: true
                            available: false
                            enabled: false
                        }

                        SettingsRow {
                            id: aboutRow
                            Layout.fillWidth: true
                            title: qsTr("About")
                            value: SettingsController.appVersion.length > 0 ? qsTr("v%1").arg(SettingsController.appVersion) : ""
                            enabled: false
                        }
                    }
                }
            }
        }
    }

    ActionMenu {
        id: languageMenu
        parent: languageRow
        x: languageRow.width - width
        y: languageRow.height
        actions: root._languageActions
        onTriggered: actionId => SettingsController.languageModel.current = Number(actionId)
    }
}
