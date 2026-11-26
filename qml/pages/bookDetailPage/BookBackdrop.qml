import QtQuick
import QtQuick.Effects
import Library

Item {
    id: root

    property int mode: SettingsController.readingBackground
    property url coverSource
    property string genre: ""

    readonly property bool _canBlur: GraphicsInfo.api !== GraphicsInfo.Software
    readonly property bool _cover: root.mode === SettingsController.CoverBlur && root._canBlur && cover.status === Image.Ready
    readonly property bool _genre: root.mode === SettingsController.Genre || (root.mode === SettingsController.CoverBlur && !root._canBlur)

    visible: root._cover || root._genre
    clip: true

    Image {
        id: cover
        anchors.fill: parent
        source: root.mode === SettingsController.CoverBlur && root._canBlur ? root.coverSource : ""
        fillMode: Image.PreserveAspectCrop
        visible: false
    }

    MultiEffect {
        id: blurredCover
        anchors.fill: parent
        source: cover
        visible: root._cover
        autoPaddingEnabled: false
        blurEnabled: true
        blur: 1.0
        blurMax: Styles.backdrop.blurMax
    }

    Rectangle {
        id: genreTint
        anchors.fill: parent
        visible: root._genre
        color: Theme.genreColor(root.genre)
        opacity: Styles.backdrop.genreTint
    }

    Rectangle {
        id: fade
        anchors.fill: parent
        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: Qt.rgba(Theme.background.r, Theme.background.g, Theme.background.b, root._cover ? Styles.backdrop.coverScrim : 0)
            }
            GradientStop {
                position: 1.0
                color: Theme.background
            }
        }
    }
}
