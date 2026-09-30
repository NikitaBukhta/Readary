import QtQuick
import QtQuick.Layouts
import Library

PaddedCard {
    id: root

    property int level: 1
    property int xp: 0
    property int floorXp: 0
    property int nextXp: 1
    property int unlockedTiers: 0
    property int totalTiers: 0
    property int completedCount: 0
    property int streak: 0

    readonly property real _levelRatio: root.nextXp > root.floorXp ? (root.xp - root.floorXp) / (root.nextXp - root.floorXp) : 0

    contentPadding: Geometry.spacing.xl
    shadowOffset: Styles.elevation.heroOffset
    shadowBlur: Styles.elevation.heroBlur

    ColumnLayout {
        id: layout
        anchors.fill: parent
        spacing: Geometry.spacing.lg

        RowLayout {
            id: levelRow
            Layout.fillWidth: true
            spacing: Geometry.spacing.lg

            ProgressRing {
                id: ring
                Layout.alignment: Qt.AlignVCenter
                implicitWidth: Geometry.size.levelRing
                implicitHeight: Geometry.size.levelRing
                strokeWidth: Geometry.size.levelRingStroke
                progress: root._levelRatio

                ColumnLayout {
                    id: ringLabel
                    anchors.centerIn: parent
                    spacing: 0

                    Text {
                        id: levelNumber
                        Layout.alignment: Qt.AlignHCenter
                        text: root.level
                        color: Theme.primary
                        font.pixelSize: Styles.fontSize.titleLarge
                        font.weight: Styles.fontWeight.black
                    }

                    Text {
                        id: levelCaption
                        Layout.alignment: Qt.AlignHCenter
                        text: qsTr("LEVEL")
                        color: Theme.textMuted
                        font.pixelSize: Styles.fontSize.caption
                        font.weight: Styles.fontWeight.semibold
                        font.letterSpacing: Styles.captionLetterSpacing
                    }
                }
            }

            ColumnLayout {
                id: rankColumn
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                spacing: Geometry.spacing.xs

                Text {
                    id: rankText
                    Layout.fillWidth: true
                    text: ChallengeText.rankName(root.level)
                    color: Theme.textPrimary
                    font.pixelSize: Styles.fontSize.title
                    font.weight: Styles.fontWeight.bold
                    elide: Text.ElideRight
                }

                Text {
                    id: xpText
                    Layout.fillWidth: true
                    text: qsTr("%1 XP · %2 to level %3").arg(root.xp).arg(Math.max(0, root.nextXp - root.xp)).arg(root.level + 1)
                    color: Theme.textSecondary
                    font.pixelSize: Styles.fontSize.bodySmall
                    elide: Text.ElideRight
                }

                ProgressBar {
                    id: xpBar
                    Layout.fillWidth: true
                    Layout.topMargin: Geometry.spacing.xs
                    implicitHeight: Styles.progressBar.lg
                    progress: root._levelRatio
                    trackColor: Theme.searchBackground
                }
            }
        }

        Rectangle {
            id: divider
            Layout.fillWidth: true
            implicitHeight: Geometry.size.borderWidth
            color: Theme.divider
        }

        RowLayout {
            id: stats
            Layout.fillWidth: true
            spacing: Geometry.spacing.md

            StatColumn {
                id: tiersStat
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                value: qsTr("%1/%2").arg(root.unlockedTiers).arg(root.totalTiers)
                label: qsTr("Tiers")
                alignment: Text.AlignHCenter
            }

            StatColumn {
                id: completedStat
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                value: String(root.completedCount)
                label: qsTr("Completed")
                alignment: Text.AlignHCenter
            }

            StatColumn {
                id: streakStat
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                value: String(root.streak)
                valueColor: root.streak > 0 ? Theme.caution : Theme.textPrimary
                label: qsTr("Day streak")
                alignment: Text.AlignHCenter
            }
        }
    }
}
