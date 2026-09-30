pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Library

Popup {
    id: root

    property string key: ""

    signal deleteRequested(var customId)

    property var _d: ({})
    readonly property bool _valid: root._d.valid === true
    readonly property bool _hidden: root._valid && root._d.hidden
    readonly property bool _manual: root._valid && root._d.metric === ChallengesController.Manual
    readonly property var _tiers: root._valid ? root._d.tiers : []

    Connections {
        target: ChallengesController.challenges
        enabled: root.opened
        function onDataChanged(): void {
            root._reload();
        }
        function onRowsInserted(): void {
            root._reload();
        }
        function onRowsRemoved(): void {
            root._reload();
        }
    }

    function show(key: string): void {
        root.key = key;
        root._reload();
        root.open();
        if (root._valid && root._d.isNew)
            ChallengesController.markSeen(key);
    }

    function _reload(): void {
        root._d = ChallengesController.details(root.key);
    }

    function _title(): string {
        if (!root._valid)
            return "";
        return root._hidden ? qsTr("Secret challenge") : ChallengeText.title(root._d.key, root._d.title);
    }

    function _description(): string {
        if (!root._valid)
            return "";
        if (root._hidden)
            return qsTr("This one stays a surprise until you earn it. Keep reading — you will know it when it happens.");
        if (root._d.description.length > 0)
            return root._d.description;
        return ChallengeText.description(root._d.metric, root._d.param, root._d.target, root._d.filter);
    }

    function _deadline(): string {
        if (!root._valid || !root._d.custom)
            return "";
        const since = qsTr("Counting since %1").arg(Format.shortDate(root._d.startsOn));
        if (root._d.endsOn.length === 0)
            return since + " · " + qsTr("no deadline");
        if (root._d.expired)
            return since + " · " + qsTr("ended %1").arg(Format.shortDate(root._d.endsOn));
        return since + " · " + qsTr("until %1").arg(Format.shortDate(root._d.endsOn));
    }

    function _step(delta: int): void {
        ChallengesController.adjustProgress(root._d.customId, delta);
        root._reload();
    }

    function _togglePin(): void {
        ChallengesController.setPinned(root.key, !root._d.pinned);
        root._reload();
    }

    modal: true
    dim: true
    focus: true
    anchors.centerIn: Overlay.overlay
    padding: Geometry.spacing.xl
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    width: Math.min((parent ? parent.width : Geometry.window.defaultWidth) - 2 * Geometry.spacing.xxl, Geometry.window.contentMaxWidth)
    height: Math.min(implicitHeight, (parent ? parent.height : Geometry.window.defaultHeight) - 2 * Geometry.spacing.huge)

    background: SurfaceCard {
        shadowOffset: Styles.elevation.heroOffset
        shadowBlur: Styles.elevation.heroBlur
    }

    Overlay.modal: Rectangle {
        color: Qt.rgba(0, 0, 0, 0.45)
    }

    contentItem: Flickable {
        id: scroll
        implicitHeight: content.implicitHeight
        contentWidth: width
        contentHeight: content.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: content
            width: scroll.width
            spacing: Geometry.spacing.md

            Rectangle {
                id: heroTile
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: Geometry.size.challengeHeroIcon
                implicitHeight: Geometry.size.challengeHeroIcon
                radius: Geometry.radius.xl
                color: root._hidden ? Theme.surfaceVariant : Theme.primarySoft

                IconGlyph {
                    id: heroIcon
                    anchors.centerIn: parent
                    glyph: root._hidden ? "🔒" : (root._valid && root._d.icon.length > 0 ? root._d.icon : "⭐")
                    size: Geometry.size.iconHuge + Geometry.spacing.lg
                }
            }

            Text {
                id: titleText
                Layout.fillWidth: true
                text: root._title()
                color: Theme.textPrimary
                font.pixelSize: Styles.fontSize.titleMedium
                font.weight: Styles.fontWeight.bold
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }

            TagPill {
                id: categoryPill
                Layout.alignment: Qt.AlignHCenter
                visible: root._valid
                label: root._valid ? ChallengeText.categoryName(root._d.category) : ""
            }

            Text {
                id: descriptionText
                Layout.fillWidth: true
                text: root._description()
                color: Theme.textSecondary
                font.pixelSize: Styles.fontSize.body
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }

            RowLayout {
                id: progressRow
                Layout.fillWidth: true
                Layout.topMargin: Geometry.spacing.sm
                visible: root._valid && !root._hidden
                spacing: Geometry.spacing.md

                ProgressBar {
                    id: bar
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    implicitHeight: Styles.progressBar.xl
                    progress: root._valid ? root._d.ratio : 0
                    trackColor: Theme.searchBackground
                    progressColor: root._valid && root._d.completed ? Theme.positive : Theme.primary
                }

                Text {
                    id: countText
                    Layout.alignment: Qt.AlignVCenter
                    text: root._valid ? qsTr("%1/%2").arg(ChallengeText.amount(root._d.metric, Math.min(root._d.current, root._d.target))).arg(ChallengeText.amount(root._d.metric, root._d.target)) : ""
                    color: Theme.textPrimary
                    font.pixelSize: Styles.fontSize.bodyLarge
                    font.weight: Styles.fontWeight.bold
                }
            }

            RowLayout {
                id: manualRow
                Layout.alignment: Qt.AlignHCenter
                visible: root._manual && root._d.daysLeft !== 0
                spacing: Geometry.spacing.lg

                IconButton {
                    id: minusButton
                    enabled: root._valid && root._d.current > 0
                    opacity: minusButton.enabled ? (minusButton.pressed ? Styles.opacity.pressed : 1.0) : Styles.opacity.disabled
                    diameter: Geometry.size.avatarSm
                    restColor: Theme.primarySoft
                    iconGlyph: "−"
                    iconColor: Theme.primary
                    onClicked: root._step(-1)
                }

                Text {
                    id: manualCount
                    text: root._valid ? String(root._d.current) : ""
                    color: Theme.textPrimary
                    font.pixelSize: Styles.fontSize.titleMedium
                    font.weight: Styles.fontWeight.bold
                }

                IconButton {
                    id: plusButton
                    enabled: root._valid && !root._d.completed
                    opacity: plusButton.enabled ? (plusButton.pressed ? Styles.opacity.pressed : 1.0) : Styles.opacity.disabled
                    diameter: Geometry.size.avatarSm
                    iconGlyph: "+"
                    onClicked: root._step(1)
                }
            }

            Text {
                id: deadlineText
                Layout.fillWidth: true
                visible: deadlineText.text.length > 0
                text: root._deadline()
                color: root._valid && root._d.expired ? Theme.caution : Theme.textMuted
                font.pixelSize: Styles.fontSize.small
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }

            Text {
                id: tiersCaption
                Layout.fillWidth: true
                Layout.topMargin: Geometry.spacing.sm
                visible: !root._hidden
                text: (root._tiers.length > 1 ? qsTr("Tiers") : qsTr("Reward")).toUpperCase()
                color: Theme.textSecondary
                font.pixelSize: Styles.fontSize.small
                font.weight: Styles.fontWeight.semibold
                font.letterSpacing: Styles.captionLetterSpacing
            }

            Repeater {
                id: tierRepeater
                model: root._hidden ? [] : root._tiers

                delegate: RowLayout {
                    id: tierRow

                    required property int index
                    required property var modelData

                    readonly property bool _reached: tierRow.index < root._d.tiersAchieved
                    readonly property bool _next: tierRow.index === root._d.tiersAchieved
                    readonly property string _date: tierRow._reached && tierRow.index < root._d.tierDates.length ? root._d.tierDates[tierRow.index] : ""

                    Layout.fillWidth: true
                    spacing: Geometry.spacing.md
                    opacity: tierRow._reached || tierRow._next ? 1.0 : Styles.opacity.pressed

                    Rectangle {
                        id: medal
                        Layout.alignment: Qt.AlignVCenter
                        implicitWidth: Geometry.size.iconLg
                        implicitHeight: Geometry.size.iconLg
                        radius: width / 2
                        color: tierRow._reached ? ChallengeText.medalColor(tierRow.index, root._tiers.length) : Theme.surfaceVariant
                        border.width: tierRow._next ? Geometry.size.borderWidth * 2 : 0
                        border.color: Theme.primary

                        Text {
                            id: medalText
                            anchors.centerIn: parent
                            text: tierRow._reached ? "✓" : ChallengeText.tierName(tierRow.index)
                            color: tierRow._reached ? Theme.primaryContent : Theme.textMuted
                            font.pixelSize: Styles.fontSize.caption
                            font.weight: Styles.fontWeight.bold
                        }
                    }

                    ColumnLayout {
                        id: tierTexts
                        Layout.fillWidth: true
                        spacing: 0

                        Text {
                            id: tierGoal
                            Layout.fillWidth: true
                            text: root._d.custom && root._d.description.length > 0 ? root._d.description : ChallengeText.description(root._d.metric, root._d.param, tierRow.modelData, root._d.filter)
                            color: Theme.textPrimary
                            font.pixelSize: Styles.fontSize.bodySmall
                            font.weight: tierRow._next ? Styles.fontWeight.semibold : Styles.fontWeight.regular
                            wrapMode: Text.WordWrap
                        }

                        Text {
                            id: tierState
                            Layout.fillWidth: true
                            visible: tierState.text.length > 0
                            text: tierRow._reached ? (tierRow._date.length > 0 ? qsTr("Reached %1").arg(Format.shortDate(tierRow._date)) : qsTr("Reached")) : (tierRow._next ? qsTr("Next up · %1 to go").arg(ChallengeText.amount(root._d.metric, Math.max(0, tierRow.modelData - root._d.current))) : "")
                            color: tierRow._reached ? Theme.positive : Theme.textMuted
                            font.pixelSize: Styles.fontSize.small
                        }
                    }

                    Text {
                        id: tierXp
                        Layout.alignment: Qt.AlignVCenter
                        text: qsTr("+%1 XP").arg(root._d.basePoints * (tierRow.index + 1))
                        color: tierRow._reached ? Theme.primary : Theme.textMuted
                        font.pixelSize: Styles.fontSize.small
                        font.weight: Styles.fontWeight.bold
                    }
                }
            }

            Text {
                id: hintText
                Layout.fillWidth: true
                Layout.topMargin: Geometry.spacing.sm
                visible: root._valid && !root._hidden
                text: root._valid ? ChallengeText.hint(root._d.metric) : ""
                color: Theme.textMuted
                font.pixelSize: Styles.fontSize.small
                wrapMode: Text.WordWrap
            }

            RowLayout {
                id: actions
                Layout.fillWidth: true
                Layout.topMargin: Geometry.spacing.md
                spacing: Geometry.spacing.md

                SecondaryButton {
                    id: pinButton
                    Layout.fillWidth: true
                    visible: root._valid && !root._hidden && (!root._d.completed || root._d.pinned)
                    label: root._valid && root._d.pinned ? qsTr("Unpin") : qsTr("Pin to top")
                    onClicked: root._togglePin()
                }

                PrimaryButton {
                    id: closeButton
                    Layout.fillWidth: true
                    label: qsTr("Close")
                    onClicked: root.close()
                }
            }

            TextButton {
                id: deleteButton
                Layout.alignment: Qt.AlignHCenter
                visible: root._valid && root._d.custom
                label: qsTr("Delete challenge")
                labelColor: Theme.caution
                onClicked: {
                    root.close();
                    root.deleteRequested(root._d.customId);
                }
            }
        }
    }
}
