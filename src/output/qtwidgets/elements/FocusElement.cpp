// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "FocusElement.h"

#include <QFocusFrame>

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration focusRegistration{[] {
    TypeMapping::registerWidgetToElement<FocusElement, QFocusFrame>();
    TypeMapping::registerFallbackElement<FocusElement, QStyle::PrimitiveElement, QStyle::PE_FrameFocusRect>();
    TypeMapping::registerFallbackElement<FocusElement, QStyle::PixelMetric, QStyle::PM_FocusFrameVMargin, QStyle::PM_FocusFrameHMargin>();
}};

FocusElement::FocusElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
    if (widget) {
        auto effect = new UnionGraphicsEffect(widget);
        widget->setGraphicsEffect(effect);
    }
}

void FocusElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType({ElementNames::FocusFrame});

    const auto focusOption = qstyleoption_cast<const QStyleOptionFocusRect *>(option);
    if (focusOption) {
        m_backgroundColor = focusOption->backgroundColor;

        e->setHint(u"focus-at-border"_s, focusOption->state.testFlag(QStyle::State_FocusAtBorder));
    }
    e->setHint(u"graphicsItem"_s, (option && option->styleObject && option->styleObject->inherits("QGraphicsItem")));

    AbstractElement::update(option);
}

bool FocusElement::draw([[maybe_unused]] const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    if (std::holds_alternative<QStyle::PrimitiveElement>(what)) {
        switch (std::get<QStyle::PrimitiveElement>(what)) {
        case QStyle::PE_FrameFocusRect:
            drawBackground(painter);
            return true;
        default:
            break;
        }
    }
    return false;
}

std::optional<qreal> FocusElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_FocusFrameVMargin:
        return propertyWrapper().averageVPadding();
    case QStyle::PM_FocusFrameHMargin:
        return propertyWrapper().averageHPadding();
    default:
        break;
    }
    return std::nullopt;
}

void FocusElement::drawBackground(QPainter *painter, UnionPainter::Parts parts) const
{
    UnionPainter unionPainter(painter, properties());
    unionPainter.setRect(rect());
    if (m_backgroundColor.isValid()) {
        unionPainter.setOverrideBackgroundColor(m_backgroundColor);
    }
    unionPainter.setParts(parts);
    unionPainter.draw();
}
