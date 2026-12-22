// SPDX-License-Identifier: LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// SPDX-FileCopyrightText: 2017 The Qt Company Ltd.
// SPDX-FileCopyrightText: 2024 Noah Davis <noahadvs@gmail.com>

import QtQuick
import QtQuick.Templates as T

import org.kde.union.impl as Union
import org.kde.union.private as P

T.TextField {
    id: control

    Union.Element.type: "TextField"
    Union.Element.states {
        hovered: control.hovered
        activeFocus: control.activeFocus
        visualFocus: control.activeFocus
                     && (control.focusReason === Qt.TabFocusReason
                         || control.focusReason === Qt.BacktabFocusReason
                         || control.focusReason === Qt.ShortcutFocusReason)
        enabled: control.enabled
    }
    Union.Element.hints: [
        Union.ElementHint { name: "changed"; when: false },
        Union.ElementHint { name: "positive"; when: false },
        Union.ElementHint { name: "negative"; when: false }
    ]

    implicitWidth: implicitBackgroundWidth + leftInset + rightInset
                   || Math.max(contentWidth, placeholder.implicitWidth) + leftPadding + rightPadding
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             Math.max(contentHeight, placeholder.implicitHeight,
                                      Math.ceil(passwordMetrics.height)) + topPadding + bottomPadding)

    hoverEnabled: Application.styleHints.useHoverEffects

    leftPadding: Union.Style.properties.layout.padding.left
    rightPadding: Union.Style.properties.layout.padding.right
    topPadding: Union.Style.properties.layout.padding.top
    bottomPadding: Union.Style.properties.layout.padding.bottom

    leftInset: Union.Style.properties.layout.inset.left
    rightInset: Union.Style.properties.layout.inset.right
    topInset: Union.Style.properties.layout.inset.top
    bottomInset: Union.Style.properties.layout.inset.bottom

    font: Union.Style.properties.text.font.qFont ?? Application.font
    color: Union.Style.properties.text.color ?? palette.text

    selectionColor: control.palette.highlight
    selectedTextColor: control.palette.highlightedText

    horizontalAlignment: Union.Style.properties.text.horizontalAlignment ?? Qt.AlignLeft
    verticalAlignment: Union.Style.properties.text.verticalAlignment ?? Qt.AlignVCenter

    // Reserve room for the password mask and the tall full-block glyph even when neither is visible.
    // See https://qt-project.atlassian.net/browse/QTBUG-152845
    TextMetrics {
        id: passwordMetrics
        font: control.font
        text: control.passwordCharacter + "\u2588"
    }

    P.PlaceholderText {
        id: placeholder
        control: control
    }

    background: Union.StyledRectangle {}

    T.ContextMenu.menu: P.TextFieldContextMenu {
        target: control
    }

}
