// SPDX-License-Identifier: LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

import QtQml
import QtQuick.Templates as T

import org.kde.union.impl as Union

QtObject {
    required property T.Control control
    onControlChanged: {
        if (control) {
            control.icon.width = Qt.binding(() => Union.Style.properties.layout.width ?? 0)
            control.icon.height = Qt.binding(() => Union.Style.properties.layout.width ?? 0)
            // QTBUG-151707: updating icon.width/height can freeze the inherited color.
            // Read the Action color directly until we require a Qt version with the fix
            control.icon.color = Qt.binding(() => control.action?.icon.color.a > 0 ? control.action.icon.color : Union.Style.properties.display.color ?? "transparent")
        }
    }

    Union.Element.subElement: "Icon"
}
