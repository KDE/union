// SPDX-License-Identifier: LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// SPDX-FileCopyrightText: 2017 The Qt Company Ltd.
// SPDX-FileCopyrightText: 2024 Arjen Hiemstra <ahiemstra@heimr.nl>

import QtQuick
import QtQuick.Templates as T

import org.kde.union.impl as Union

T.ToolTip {
    id: control

    // Do not use this property. This is here to make it possible to use Union
    // as a drop-in replacement for Plasma's PlasmaComponents3 without a whole
    // bunch of things breaking. It does nothing.
    property int textFormat

    Union.Element.type: "ToolTip"
    Union.Element.states {
        activeFocus: control.activeFocus
        enabled: control.enabled
    }

    x: parent ? (parent.width - implicitWidth) / 2 : 0
    // Make sure the tooltip doesn't overlap with the cursor, otherwise we end
    // up in a loop with tooltips that show on hovered.
    y: -implicitHeight

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            Math.min(implicitContentWidth, contentItem.maximumWidth) + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)

    leftPadding: Union.Style.properties.layout.padding.left
    rightPadding: Union.Style.properties.layout.padding.right
    topPadding: Union.Style.properties.layout.padding.top
    bottomPadding: Union.Style.properties.layout.padding.bottom

    leftInset: Union.Style.properties.layout.inset.left
    rightInset: Union.Style.properties.layout.inset.right
    topInset: Union.Style.properties.layout.inset.top
    bottomInset: Union.Style.properties.layout.inset.bottom

    leftMargin: Union.Style.properties.layout.margins.left
    rightMargin: Union.Style.properties.layout.margins.right
    topMargin: Union.Style.properties.layout.margins.top
    bottomMargin: Union.Style.properties.layout.margins.bottom


    font: Union.Style.properties.text.font.qFont

    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutsideParent | T.Popup.CloseOnReleaseOutsideParent
    delay: 700
    // Never time out while being hovered; it's annoying
    timeout: -1

    // TODO Change this to Window when upstream has more fixes for it
    // See also: https://invent.kde.org/plasma/union/-/issues/93
    popupType: T.Popup.Item

    contentItem: Text {
        Union.Element.subElement: "Text"

        // A maximum width for the contents of the tooltip. This is calculated to
        // fit 70 characters which is usually considered a good line length.
        //
        // TODO: Add max-width and em support so this can be expressed in CSS.
        readonly property real maximumWidth: metrics.averageCharacterWidth * 70

        text: control.text
        font: control.font
        wrapMode: Text.Wrap
        color: Union.Style.properties.display.color ?? control.palette.text

        horizontalAlignment: Union.Style.properties.text.horizontalAlignment ?? Qt.AlignLeft
        verticalAlignment: Union.Style.properties.text.verticalAlignment ?? Qt.AlignVCenter

        FontMetrics {
            id: metrics
            font: control.font
        }
    }

    background: Union.StyledRectangle {}

}
