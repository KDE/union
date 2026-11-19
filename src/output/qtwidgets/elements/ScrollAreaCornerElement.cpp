// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "ScrollAreaCornerElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

ScrollAreaCornerElement::ScrollAreaCornerElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void ScrollAreaCornerElement::update(const QStyleOption *option)
{
    AbstractElement::update(option);
    layout();
}

void ScrollAreaCornerElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    if (!m_isValid) {
        return;
    }
    switch (enums.PrimitiveElement) {
    case QStyle::PE_PanelScrollAreaCorner:
        drawBackground(painter);
        break;
    }
}

void ScrollAreaCornerElement::layout()
{
    m_elementList = prepareElements(option, widget(), {ElementString::ScrollAreaCorner});
    if (!m_elementList.isEmpty()) {
        m_elementProperties = queryProperties(m_elementList);
        m_isValid = true;
    } else {
        m_isValid = false;
    }
}

QString ScrollAreaCornerElement::fallbackElementName([[maybe_unused]] const QStyleOption *opt) const
{
    return ElementString::ScrollAreaCorner;
}
