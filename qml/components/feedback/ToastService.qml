pragma Singleton

import QtQuick

QtObject {
    id: root

    signal requested(string message, string glyph)

    function show(message, glyph) {
        root.requested(message, glyph === undefined ? "" : glyph);
    }
}
