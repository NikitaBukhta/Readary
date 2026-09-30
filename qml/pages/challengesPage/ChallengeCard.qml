pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Library

PaddedCard {
    id: root

    property string key: ""
    property var customId: 0
    property int metric: ChallengesController.BooksFinished
    property int param: 0
    property string filter: ""
    property string customTitle: ""
    property string customDescription: ""
    property string icon: ""
    property bool hidden: false
    property int tierCount: 1
    property int tiersAchieved: 0
    property int current: 0
    property int target: 0
    property real ratio: 0
    property string achievedOn: ""
    property int daysLeft: -1
    property int section: ChallengesController.Active
    property bool pinned: false
    property bool isNew: false
    property bool custom: false

    signal opened(string key)
    signal stepRequested(var customId, int delta)

    readonly property bool _completed: root.section === ChallengesController.Completed
    readonly property bool _expired: root.section === ChallengesController.Expired
    readonly property bool _manual: root.metric === ChallengesController.Manual
    readonly property bool _multiTier: root.tierCount > 1

    function _title(): string {
        if (root.hidden)
            return qsTr("Secret challenge");
        return ChallengeText.title(root.key, root.customTitle);
    }

    function _description(): string {
        if (root.hidden)
            return qsTr("Keep reading to reveal it");
        if (root.customDescription.length > 0)
            return root.customDescription;
        return ChallengeText.description(root.metric, root.param, root.target, root.filter);
    }

    function _footnote(): string {
        if (root._completed)
            return root.achievedOn.length > 0 ? qsTr("Completed %1").arg(Format.shortDate(root.achievedOn)) : qsTr("Completed");
        if (root._expired)
            return qsTr("Time is up");
        if (root.daysLeft === 1)
            return qsTr("Last day");
        if (root.daysLeft > 1)
            return qsTr("%n day(s) left", "", root.daysLeft);
        return "";
    }

    contentPadding: Geometry.spacing.lg
    opacity: root._expired ? Styles.opacity.pressed : 1.0

    Item {
        id: body
        implicitWidth: layout.implicitWidth
        implicitHeight: layout.implicitHeight
        anchors.fill: parent

        MouseArea {
            id: openArea
            anchors.fill: parent
            anchors.margins: -root.contentPadding
            cursorShape: Qt.PointingHandCursor
            onClicked: root.opened(root.key)
        }

        RowLayout {
            id: layout
            anchors.fill: parent
            spacing: Geometry.spacing.lg

            Rectangle {
                id: iconTile
                Layout.alignment: Qt.AlignTop
                implicitWidth: Geometry.size.challengeIconTile
                implicitHeight: Geometry.size.challengeIconTile
                radius: Geometry.radius.md
                color: root.hidden ? Theme.surfaceVariant : Theme.primarySoft

                IconGlyph {
                    id: iconGlyph
                    anchors.centerIn: parent
                    glyph: root.hidden ? "🔒" : (root.icon.length > 0 ? root.icon : "⭐")
                    size: Geometry.size.iconXl
                    opacity: root.hidden ? Styles.opacity.disabled : 1.0
                }

                Rectangle {
                    id: doneBadge
                    visible: root._completed
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.margins: -Geometry.spacing.xxs
                    width: Geometry.size.iconMd
                    height: Geometry.size.iconMd
                    radius: width / 2
                    color: Theme.positive
                    border.width: Geometry.size.borderWidth * 2
                    border.color: Theme.surface

                    Text {
                        id: doneMark
                        anchors.centerIn: parent
                        text: "✓"
                        color: Theme.primaryContent
                        font.pixelSize: Styles.fontSize.caption
                        font.weight: Styles.fontWeight.black
                    }
                }
            }

            ColumnLayout {
                id: texts
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                spacing: Geometry.spacing.xs

                RowLayout {
                    id: heading
                    Layout.fillWidth: true
                    spacing: Geometry.spacing.xs

                    Text {
                        id: titleText
                        Layout.fillWidth: true
                        text: root._title()
                        color: Theme.textPrimary
                        font.pixelSize: Styles.fontSize.bodyLarge
                        font.weight: Styles.fontWeight.semibold
                        elide: Text.ElideRight
                    }

                    IconGlyph {
                        id: pinGlyph
                        visible: root.pinned
                        glyph: "📌"
                        size: Geometry.size.iconSm
                    }

                    Rectangle {
                        id: newBadge
                        visible: root.isNew
                        implicitWidth: newText.implicitWidth + 2 * Geometry.spacing.sm
                        implicitHeight: newText.implicitHeight + Geometry.spacing.xs
                        radius: Geometry.radius.pill
                        color: Theme.primary

                        Text {
                            id: newText
                            anchors.centerIn: parent
                            text: qsTr("NEW")
                            color: Theme.primaryContent
                            font.pixelSize: Styles.fontSize.caption
                            font.weight: Styles.fontWeight.bold
                            font.letterSpacing: Styles.captionLetterSpacing
                        }
                    }

                    Rectangle {
                        id: tierBadge
                        visible: root._multiTier && root.tiersAchieved > 0
                        implicitWidth: tierText.implicitWidth + 2 * Geometry.spacing.sm
                        implicitHeight: tierText.implicitHeight + Geometry.spacing.xs
                        radius: Geometry.radius.pill
                        color: ChallengeText.medalColor(root.tiersAchieved - 1, root.tierCount)

                        Text {
                            id: tierText
                            anchors.centerIn: parent
                            text: ChallengeText.tierName(root.tiersAchieved - 1)
                            color: Theme.primaryContent
                            font.pixelSize: Styles.fontSize.caption
                            font.weight: Styles.fontWeight.bold
                        }
                    }
                }

                Text {
                    id: descriptionText
                    Layout.fillWidth: true
                    text: root._description()
                    color: Theme.textSecondary
                    font.pixelSize: Styles.fontSize.bodySmall
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }

                RowLayout {
                    id: progressRow
                    Layout.fillWidth: true
                    Layout.topMargin: Geometry.spacing.xs
                    visible: !root.hidden
                    spacing: Geometry.spacing.md

                    ProgressBar {
                        id: bar
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignVCenter
                        implicitHeight: Styles.progressBar.xl
                        progress: root.ratio
                        trackColor: Theme.searchBackground
                        progressColor: root._completed ? Theme.positive : Theme.primary
                    }

                    Text {
                        id: countText
                        Layout.alignment: Qt.AlignVCenter
                        text: qsTr("%1/%2").arg(ChallengeText.amount(root.metric, Math.min(root.current, root.target))).arg(ChallengeText.amount(root.metric, root.target))
                        color: Theme.textPrimary
                        font.pixelSize: Styles.fontSize.body
                        font.weight: Styles.fontWeight.bold
                    }
                }

                RowLayout {
                    id: footer
                    Layout.fillWidth: true
                    visible: footnoteText.text.length > 0 || stepButtons.visible
                    spacing: Geometry.spacing.sm

                    Text {
                        id: footnoteText
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignVCenter
                        text: root._footnote()
                        color: root._completed ? Theme.positive : (root._expired || root.daysLeft === 1 ? Theme.caution : Theme.textMuted)
                        font.pixelSize: Styles.fontSize.small
                        font.weight: Styles.fontWeight.medium
                        elide: Text.ElideRight
                    }

                    // Only hand-counted challenges have them; built on demand so
                    // every other card does not carry two shadowed buttons.
                    Loader {
                        id: stepButtons
                        Layout.alignment: Qt.AlignVCenter
                        active: root._manual && root.daysLeft !== 0
                        visible: stepButtons.active
                        sourceComponent: stepRow
                    }
                }
            }
        }
    }

    Component {
        id: stepRow

        Row {
            id: steps
            spacing: Geometry.spacing.sm

            IconButton {
                id: minusButton
                enabled: root.current > 0
                opacity: minusButton.enabled ? (minusButton.pressed ? Styles.opacity.pressed : 1.0) : Styles.opacity.disabled
                diameter: Geometry.size.stepButton
                restColor: Theme.primarySoft
                iconGlyph: "−"
                iconColor: Theme.primary
                onClicked: root.stepRequested(root.customId, -1)
            }

            IconButton {
                id: plusButton
                visible: !root._completed
                diameter: Geometry.size.stepButton
                iconGlyph: "+"
                onClicked: root.stepRequested(root.customId, 1)
            }
        }
    }
}
