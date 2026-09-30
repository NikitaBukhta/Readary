pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Library

PaddedCard {
    id: root

    // deadline: 0 none, 1 a week, 2 a month, 3 three months — NewChallengeForm's coding.
    signal templatePicked(string title, string icon, int metric, int target, string filter, int deadline)
    signal customRequested

    readonly property string _topGenre: ChallengesController.genreSuggestions.length > 0 ? ChallengesController.genreSuggestions[0] : ""

    readonly property var _templates: {
        const templates = [
            {
                title: qsTr("Finish a series"),
                icon: "🐉",
                metric: ChallengesController.Manual,
                target: 3,
                filter: "",
                deadline: 0
            },
            {
                title: qsTr("A thousand pages"),
                icon: "🚀",
                metric: ChallengesController.PagesRead,
                target: 1000,
                filter: "",
                deadline: 2
            },
            {
                title: qsTr("A week without a break"),
                icon: "🔥",
                metric: ChallengesController.ReadingStreak,
                target: 7,
                filter: "",
                deadline: 2
            },
            {
                title: qsTr("New voices"),
                icon: "🌍",
                metric: ChallengesController.DistinctAuthors,
                target: 5,
                filter: "",
                deadline: 3
            }
        ];
        if (root._topGenre.length > 0)
            templates.splice(1, 0, {
                title: qsTr("A season of %1").arg(root._topGenre),
                icon: "📚",
                metric: ChallengesController.GenreBooks,
                target: 3,
                filter: root._topGenre,
                deadline: 3
            });
        return templates;
    }

    ColumnLayout {
        id: layout
        anchors.fill: parent
        spacing: Geometry.spacing.md

        IconGlyph {
            id: icon
            Layout.alignment: Qt.AlignHCenter
            glyph: "🏆"
            size: Geometry.size.iconHuge
        }

        Text {
            id: titleText
            Layout.fillWidth: true
            text: qsTr("Your own challenges")
            color: Theme.textPrimary
            font.pixelSize: Styles.fontSize.title
            font.weight: Styles.fontWeight.bold
            horizontalAlignment: Text.AlignHCenter
        }

        Text {
            id: messageText
            Layout.fillWidth: true
            text: qsTr("Set yourself a quest — a genre, an author, a streak or anything you count by hand. Each one completed is worth %1 XP. Start from one of these:").arg(ChallengesController.customPoints)
            color: Theme.textSecondary
            font.pixelSize: Styles.fontSize.body
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
        }

        Flow {
            id: templates
            Layout.fillWidth: true
            Layout.topMargin: Geometry.spacing.xs
            spacing: Geometry.spacing.sm

            Repeater {
                id: templateRepeater
                model: root._templates

                delegate: FilterChip {
                    id: templateChip

                    required property var modelData

                    label: templateChip.modelData.title
                    selected: true
                    onClicked: root.templatePicked(templateChip.modelData.title, templateChip.modelData.icon, templateChip.modelData.metric, templateChip.modelData.target, templateChip.modelData.filter, templateChip.modelData.deadline)
                }
            }
        }

        SecondaryButton {
            id: customButton
            Layout.fillWidth: true
            Layout.topMargin: Geometry.spacing.xs
            label: qsTr("Create from scratch")
            onClicked: root.customRequested()
        }
    }
}
