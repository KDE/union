// SPDX-License-Identifier: LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only
// SPDX-FileCopyrightText: 2017 The Qt Company Ltd.
// SPDX-FileCopyrightText: 2025 Akseli Lahtinen <akselmo@akselmo.dev>

// Cannot use `pragma ComponentBehavior: Bound` here because QQuickPageIndicator
// injects the `pressed` context property onto each delegate's QQmlContext, which
// fails on internal bound contexts.
// Workaround for QTBUG-138212

import QtQuick
import QtQuick.Templates as T

import org.kde.union.impl as Union

T.PageIndicator {
    id: control

    Union.Element.type: "PageIndicator"
    Union.Element.states {
        hovered: control.hovered
        activeFocus: control.activeFocus
        visualFocus: control.visualFocus
        enabled: control.enabled
    }

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)

    leftPadding: Union.Style.properties.layout.padding.left
    rightPadding: Union.Style.properties.layout.padding.right
    topPadding: Union.Style.properties.layout.padding.top
    bottomPadding: Union.Style.properties.layout.padding.bottom

    leftInset: Union.Style.properties.layout.inset.left
    rightInset: Union.Style.properties.layout.inset.right
    topInset: Union.Style.properties.layout.inset.top
    bottomInset: Union.Style.properties.layout.inset.bottom

    spacing: Union.Style.properties.layout.spacing

    delegate: Union.StyledRectangle {
        id: delegate
        required property int index
        Union.Element.subElement: "Delegate"
        Union.Element.states {
            // qmllint disable unqualified
            highlighted: delegate.index === control.currentIndex
            // qmllint enable unqualified
        }
    }

    contentItem: Row {
        spacing: control.spacing

        Repeater {
            model: control.count
            delegate: control.delegate
        }
    }
}
