import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Library

Page {
    id: root

    property alias appTitle: welcome.appTitle
    property alias userName: welcome.userName

    readonly property int _sidePadding: Geometry.spacing.xxl
    readonly property var _goal: GoalsController.featuredGoal
    readonly property bool _hasGoal: GoalsController.hasFeaturedGoal

    readonly property bool _allReached: !root._hasGoal && GoalsController.goals.activeCount > 0

    Component.onCompleted: {
        GoalsController.refresh();
        GoalsController.shuffleFeaturedGoal();
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Flickable {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: width
            contentHeight: content.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AlwaysOff
            }

            ColumnLayout {
                id: content
                width: scroll.width
                spacing: Geometry.spacing.xl

                WelcomeHeader {
                    id: welcome
                    Layout.fillWidth: true
                    Layout.leftMargin: root._sidePadding
                    Layout.rightMargin: root._sidePadding
                    Layout.topMargin: root._sidePadding
                    appTitle: "DariszBooks"
                }

                AppSearchField {
                    Layout.fillWidth: true
                    Layout.leftMargin: root._sidePadding
                    Layout.rightMargin: root._sidePadding
                    placeholderText: qsTr("Search books...")
                    text: BookController.searchModel.searchQuery
                    onTextEdited: text => BookController.searchModel.searchQuery = text
                    onAccepted: text => BookController.searchModel.searchQuery = text
                }

                GoalCard {
                    id: goalCard
                    Layout.fillWidth: true
                    Layout.leftMargin: root._sidePadding
                    Layout.rightMargin: root._sidePadding
                    empty: !root._hasGoal
                    label: root._hasGoal ? Format.goalTitle(root._goal.metric, root._goal.period, root._goal.repeatEvery, root._goal.title) : qsTr("Reading goal")
                    valueText: root._hasGoal ? qsTr("%1/%2").arg(Format.goalAmount(root._goal.metric, root._goal.current)).arg(Format.goalAmount(root._goal.metric, root._goal.target)) : (root._allReached ? qsTr("No goal in progress right now — set a new one") : qsTr("Set a goal to track your pace"))
                    progress: root._hasGoal ? root._goal.ratio : 0
                    onClicked: NavigationController.currentPage = NavigationController.GoalsPage
                }

                CurrentlyReadingSection {
                    Layout.fillWidth: true
                    sidePadding: root._sidePadding
                    title: qsTr("Currently reading")
                    model: BookController.getSortFilterProxyForKind(BookController.InProgress)
                    onBookOpened: isbn => BookController.openBook(isbn)
                }

                CategoriesSection {
                    Layout.fillWidth: true
                    Layout.leftMargin: root._sidePadding
                    Layout.rightMargin: root._sidePadding
                    onCategoryOpened: categoryId => {
                        BookController.activeKind = categoryId;
                        NavigationController.currentPage = NavigationController.CategoryListPage;
                    }
                }

                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: root._sidePadding
                }
            }
        }
    }
}
