import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Library

ApplicationWindow {
    id: root

    width: Geometry.window.defaultWidth
    height: Geometry.window.defaultHeight
    minimumWidth: Geometry.window.minimumWidth
    minimumHeight: Geometry.window.minimumHeight
    visible: true
    title: "Readary"
    color: Theme.background
    palette.window: Theme.background
    palette.highlight: Theme.primary
    palette.highlightedText: Theme.primaryContent

    Binding {
        target: Application.styleHints
        property: "colorScheme"
        value: Theme.isDark ? Qt.ColorScheme.Dark : Qt.ColorScheme.Light
    }

    readonly property var _retranslatableLoaders: [pageLoader, bottomNavBarLoader]

    property var _unlocked: []

    function _announceUnlocks(): void {
        const names = root._unlocked;
        root._unlocked = [];
        if (names.length === 1)
            ToastService.show(qsTr("Achievement unlocked: %1").arg(names[0]), "🏆");
        else if (names.length > 1)
            ToastService.show(qsTr("Achievement unlocked: %1 and %n more", "", names.length - 1).arg(names[0]), "🏆");
    }

    Loader {
        id: pageLoader
        anchors.fill: parent
        source: NavigationController.currentPagePath
    }

    Toast {
        id: toast
        anchors {
            top: parent.top
            topMargin: Geometry.spacing.lg
            horizontalCenter: parent.horizontalCenter
        }
        width: Math.min(parent.width - 2 * Geometry.spacing.lg, Geometry.window.contentMaxWidth)
        z: 1000
    }

    Component {
        id: bottomNavBarComponent
        BottomNavBar {
            Layout.fillWidth: true
        }
    }

    footer: Loader {
        id: bottomNavBarLoader
        Layout.fillWidth: true
        sourceComponent: bottomNavBarComponent
    }

    Connections {
        target: ToastService
        function onRequested(message, glyph) {
            toast.show(message, glyph);
        }
    }

    Timer {
        id: unlockBatch
        interval: Styles.duration.normal
        onTriggered: root._announceUnlocks()
    }

    Connections {
        target: ChallengesController
        function onChallengeUnlocked(key: string, tier: int, title: string, icon: string): void {
            const details = ChallengesController.details(key);
            const name = ChallengeText.title(key, title);
            root._unlocked.push(details.tiers.length > 1 ? qsTr("%1 %2").arg(name).arg(ChallengeText.tierName(tier - 1)) : name);
            unlockBatch.restart();
        }
    }

    Connections {
        target: SettingsController.languageModel
        function onCurrentChanged() {
            // reload current view;
            for (let i = 0; i < root._retranslatableLoaders.length; ++i) {
                root._retranslatableLoaders[i].active = false;
                root._retranslatableLoaders[i].active = true;
            }
        }
    }
}
