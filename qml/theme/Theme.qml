pragma Singleton

import QtQuick
import Library

QtObject {
    id: root

    readonly property PaletteBase _pink: PinkPalette {}
    readonly property PaletteBase _yellow: YellowPalette {}
    readonly property PaletteBase _green: GreenPalette {}
    readonly property PaletteBase _blue: BluePalette {}
    readonly property PaletteBase _purple: PurplePalette {}
    readonly property PaletteBase _black: BlackPalette {}
    readonly property PaletteBase _navy: NavyPalette {}
    readonly property PaletteBase _velvet: VelvetPalette {}
    readonly property PaletteBase _forest: ForestPalette {}
    readonly property PaletteBase _plum: PlumPalette {}

    readonly property var _palettes: ({
            "pink": root._pink,
            "yellow": root._yellow,
            "green": root._green,
            "blue": root._blue,
            "purple": root._purple,
            "black": root._black,
            "navy": root._navy,
            "velvet": root._velvet,
            "forest": root._forest,
            "plum": root._plum
        })

    readonly property var _labels: ({
            "pink": qsTr("Pink"),
            "yellow": qsTr("Yellow"),
            "green": qsTr("Green"),
            "blue": qsTr("Blue"),
            "purple": qsTr("Purple"),
            "black": qsTr("Black"),
            "navy": qsTr("Navy"),
            "velvet": qsTr("Velvet"),
            "forest": qsTr("Forest"),
            "plum": qsTr("Plum")
        })

    readonly property var availableThemes: SettingsController.themes.map(id => ({
                "id": id,
                "label": root._labels[id],
                "palette": root._palettes[id]
            }))

    readonly property string currentTheme: SettingsController.theme

    function setTheme(themeId: string): bool {
        SettingsController.theme = themeId;
        return SettingsController.theme === themeId;
    }

    readonly property PaletteBase palette: root._palettes[root.currentTheme] ?? root._pink
    readonly property bool isDark: root.palette.dark

    readonly property color background: root.palette.background
    readonly property color surface: root.palette.surface
    readonly property color surfaceVariant: root.palette.surfaceVariant
    readonly property color searchBackground: root.palette.searchBackground

    readonly property color textPrimary: root.palette.textPrimary
    readonly property color textSecondary: root.palette.textSecondary
    readonly property color textMuted: root.palette.textMuted

    readonly property color primary: root.palette.primary
    readonly property color primarySoft: root.palette.primarySoft
    readonly property color primaryContent: root.palette.primaryContent

    readonly property color divider: root.palette.divider
    readonly property color shadow: root.palette.shadow
    readonly property color ringTrack: root.palette.ringTrack

    readonly property color inkOnDark: "#FFFFFF"

    readonly property color starColor: "#F59E0B"
    readonly property color starColorEmpty: "#5AF59E0B" // 35% alpha

    readonly property color positive: "#16A34A"
    readonly property color caution: "#D97706"

    readonly property color genreFantasy: "#8B5CF6"
    readonly property color genreDetective: "#475569"
    readonly property color genreRomance: "#EC4899"
    readonly property color genreSciFi: "#06B6D4"
    readonly property color genreProse: "#D97706"

    function genreColor(genre: string): color {
        const key = genre.toLowerCase();
        if (key.includes("fantasy") || key.includes("фэнтез") || key.includes("фентез"))
            return root.genreFantasy;
        if (key.includes("detective") || key.includes("mystery") || key.includes("crime") || key.includes("детектив"))
            return root.genreDetective;
        if (key.includes("romance") || key.includes("love") || key.includes("любов"))
            return root.genreRomance;
        if (key.includes("sci") || key.includes("science fiction") || key.includes("фантаст"))
            return root.genreSciFi;
        if (key.includes("prose") || key.includes("fiction") || key.includes("проза"))
            return root.genreProse;
        return root.primary;
    }

    readonly property color medalBronze: "#C47A3A"
    readonly property color medalSilver: "#94A3B8"
    readonly property color medalGold: "#EAB308"
    readonly property color medalPlatinum: "#14B8A6"
    readonly property color medalDiamond: "#8B5CF6"

    readonly property string fontFamily: SettingsController.fontModel.currentFamily
}
