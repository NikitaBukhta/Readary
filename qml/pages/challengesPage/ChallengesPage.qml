pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Library

Page {
    id: root

    readonly property int _sidePadding: Geometry.spacing.xxl
    readonly property var _list: ChallengesController.challenges

    property bool _formOpen: false
    property var _pendingDeleteId: 0
    // A template picked on the empty state, applied by the form once it loads.
    property var _template: null

    Component.onCompleted: ChallengesController.refresh()

    function _toTop(): void {
        list.contentY = list.originY;
    }

    function _toggleForm(): void {
        root._formOpen = !root._formOpen;
        if (root._formOpen)
            root._toTop();
    }

    function _openTemplate(title: string, icon: string, metric: int, target: int, filter: string, deadline: int): void {
        root._template = {
            title: title,
            icon: icon,
            metric: metric,
            target: target,
            filter: filter,
            deadline: deadline
        };
        root._formOpen = true;
        root._toTop();
    }

    function _create(title: string, description: string, icon: string, metric: int, target: int, filter: string, endIso: string): void {
        if (ChallengesController.createChallenge(title, description, icon, metric, target, filter, endIso)) {
            root._formOpen = false;
            ChallengesController.source = ChallengesController.Mine;
            ToastService.show(qsTr("Challenge accepted!"), "🏁");
        } else {
            ToastService.show(qsTr("Could not create the challenge"));
        }
    }

    function _openDetails(key: string): void {
        detailLoader.active = true;
        (detailLoader.item as ChallengeDetailSheet).show(key);
    }

    function _askDelete(customId: var): void {
        root._pendingDeleteId = customId;
        deleteLoader.active = true;
        (deleteLoader.item as ConfirmDialog).open();
    }

    function _sectionCaption(section: int): string {
        switch (section) {
        case ChallengesController.Completed:
            return qsTr("Completed · %1").arg(root._list.completedCount);
        case ChallengesController.Expired:
            return qsTr("Time is up · %1").arg(root._list.expiredCount);
        default:
            return qsTr("In progress · %1").arg(root._list.activeCount);
        }
    }

    component HeaderContent: ColumnLayout {
        id: headerContent

        spacing: Geometry.spacing.md

        Loader {
            id: formLoader
            Layout.fillWidth: true
            Layout.topMargin: Geometry.spacing.xs
            active: root._formOpen
            visible: formLoader.active

            sourceComponent: NewChallengeForm {
                id: form

                Component.onCompleted: {
                    const template = root._template;
                    root._template = null;
                    if (template)
                        form.prefill(template.title, template.icon, template.metric, template.target, template.filter, template.deadline);
                }
                onSubmitted: (title, description, icon, metric, target, filter, endIso) => root._create(title, description, icon, metric, target, filter, endIso)
            }
        }

        ChallengeLevelCard {
            id: levelCard
            Layout.fillWidth: true
            Layout.topMargin: Geometry.spacing.xs
            level: ChallengesController.level
            xp: ChallengesController.xp
            floorXp: ChallengesController.levelFloorXp
            nextXp: ChallengesController.nextLevelXp
            unlockedTiers: ChallengesController.unlockedTiers
            totalTiers: ChallengesController.totalTiers
            completedCount: ChallengesController.completedCount
            streak: ChallengesController.currentStreak
        }

        PaddedCard {
            id: newBanner
            Layout.fillWidth: true
            visible: ChallengesController.newCount > 0
            contentPadding: Geometry.spacing.lg
            color: Theme.primarySoft

            RowLayout {
                id: bannerRow
                anchors.fill: parent
                spacing: Geometry.spacing.md

                IconGlyph {
                    id: bannerIcon
                    Layout.alignment: Qt.AlignVCenter
                    glyph: "🎉"
                    size: Geometry.size.iconXl
                }

                Text {
                    id: bannerText
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    text: qsTr("%n new achievement(s) unlocked!", "", ChallengesController.newCount)
                    color: Theme.primary
                    font.pixelSize: Styles.fontSize.body
                    font.weight: Styles.fontWeight.semibold
                    wrapMode: Text.WordWrap
                }

                TextButton {
                    id: seenButton
                    Layout.alignment: Qt.AlignVCenter
                    label: qsTr("Got it")
                    labelColor: Theme.primary
                    onClicked: ChallengesController.markAllSeen()
                }
            }
        }

        SegmentTabs {
            id: sourceTabs
            Layout.fillWidth: true
            Layout.topMargin: Geometry.spacing.xs
            current: ChallengesController.source
            options: [
                {
                    value: ChallengesController.All,
                    label: qsTr("All")
                },
                {
                    value: ChallengesController.BuiltIn,
                    label: qsTr("Built-in")
                },
                {
                    value: ChallengesController.Mine,
                    label: ChallengesController.customCount > 0 ? qsTr("Mine · %1").arg(ChallengesController.customCount) : qsTr("Mine")
                }
            ]
            onPicked: value => ChallengesController.source = value
        }

        Flickable {
            id: categoryStrip
            Layout.fillWidth: true
            implicitHeight: categoryRow.implicitHeight
            visible: ChallengesController.source !== ChallengesController.Mine
            contentWidth: categoryRow.implicitWidth
            flickableDirection: Flickable.HorizontalFlick
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            Row {
                id: categoryRow
                spacing: Geometry.spacing.xs

                Repeater {
                    id: categoryRepeater
                    model: [ChallengesController.AnyCategory, ChallengesController.Milestones, ChallengesController.Habits, ChallengesController.Explorer, ChallengesController.Feats, ChallengesController.Secret]

                    delegate: FilterChip {
                        id: categoryChip

                        required property int modelData

                        label: ChallengeText.categoryName(categoryChip.modelData)
                        selected: categoryChip.modelData === ChallengesController.category
                        onClicked: ChallengesController.category = categoryChip.modelData
                    }
                }
            }
        }

        Loader {
            id: emptyLoader
            Layout.fillWidth: true
            Layout.topMargin: Geometry.spacing.xs
            active: !root._formOpen && ChallengesController.source === ChallengesController.Mine && ChallengesController.customCount === 0
            visible: emptyLoader.active

            sourceComponent: ChallengesEmptyState {
                onTemplatePicked: (title, icon, metric, target, filter, deadline) => root._openTemplate(title, icon, metric, target, filter, deadline)
                onCustomRequested: root._toggleForm()
            }
        }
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

            Text {
                id: titleText
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                text: qsTr("Challenges")
                color: Theme.textPrimary
                font.pixelSize: Styles.fontSize.titleLarge
                font.weight: Styles.fontWeight.bold
                elide: Text.ElideRight
            }

            IconButton {
                id: addButton
                Layout.alignment: Qt.AlignVCenter
                diameter: Geometry.size.avatarMd
                iconGlyph: "+"
                rotation: root._formOpen ? 45 : 0
                onClicked: root._toggleForm()

                Behavior on rotation {
                    NumberAnimation {
                        duration: Styles.duration.normal
                        easing.type: Easing.OutCubic
                    }
                }
            }
        }

        // A ListView rather than Repeaters in a Flickable: it builds only the
        // cards on screen. Three Repeaters over the whole catalog built ~100
        // shadowed cards per visit, which is what made the page slow to open.
        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: Geometry.spacing.lg
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: root._list

            header: Item {
                id: headerWrapper

                width: list.width
                implicitHeight: headerBody.implicitHeight + Geometry.spacing.md

                HeaderContent {
                    id: headerBody
                    x: root._sidePadding
                    width: headerWrapper.width - (2 * root._sidePadding)
                }
            }

            section.property: "section"
            section.delegate: Item {
                id: sectionItem

                required property string section

                width: list.width
                implicitHeight: sectionText.implicitHeight + Geometry.spacing.md + Geometry.spacing.sm

                Text {
                    id: sectionText
                    x: root._sidePadding
                    y: Geometry.spacing.sm
                    width: sectionItem.width - (2 * root._sidePadding)
                    text: root._sectionCaption(Number(sectionItem.section)).toUpperCase()
                    color: Theme.textSecondary
                    font.pixelSize: Styles.fontSize.small
                    font.weight: Styles.fontWeight.semibold
                    font.letterSpacing: Styles.captionLetterSpacing
                }
            }

            delegate: Item {
                id: row

                required property var model

                width: list.width
                implicitHeight: card.implicitHeight + Geometry.spacing.md

                ChallengeCard {
                    id: card
                    x: root._sidePadding
                    width: row.width - (2 * root._sidePadding)
                    key: row.model.key
                    customId: row.model.customId
                    metric: row.model.metric
                    param: row.model.param
                    filter: row.model.filter
                    customTitle: row.model.title
                    customDescription: row.model.description
                    icon: row.model.icon
                    hidden: row.model.hidden
                    tierCount: row.model.tierCount
                    tiersAchieved: row.model.tiersAchieved
                    current: row.model.current
                    target: row.model.target
                    ratio: row.model.ratio
                    achievedOn: row.model.achievedOn
                    daysLeft: row.model.daysLeft
                    section: row.model.section
                    pinned: row.model.pinned
                    isNew: row.model.isNew
                    custom: row.model.custom
                    onOpened: key => root._openDetails(key)
                    onStepRequested: (customId, delta) => ChallengesController.adjustProgress(customId, delta)
                }
            }

            footer: Item {
                width: list.width
                implicitHeight: Geometry.spacing.xl
            }
        }
    }

    // Built on first use: most visits never open a card or delete anything.
    Loader {
        id: detailLoader
        anchors.fill: parent
        active: false

        sourceComponent: ChallengeDetailSheet {
            onDeleteRequested: customId => root._askDelete(customId)
        }
    }

    Loader {
        id: deleteLoader
        anchors.fill: parent
        active: false

        sourceComponent: ConfirmDialog {
            title: qsTr("Delete this challenge?")
            message: qsTr("Its progress goes with it. Your books and reading sessions stay in the library.")
            confirmLabel: qsTr("Delete")
            onConfirmed: ChallengesController.deleteChallenge(root._pendingDeleteId)
        }
    }
}
