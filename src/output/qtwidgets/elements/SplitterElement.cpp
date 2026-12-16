// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "SplitterElement.h"

#include <QSplitter>

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration splitterRegistration{[] {
    TypeMapping::registerWidgetToElement<SplitterElement, QSplitter>();
    TypeMapping::registerFallbackElement<SplitterElement, QStyle::ControlElement, QStyle::CE_Splitter>();
    TypeMapping::registerFallbackElement<SplitterElement, QStyle::PrimitiveElement, QStyle::PE_IndicatorDockWidgetResizeHandle>();
    TypeMapping::registerFallbackElement<SplitterElement, QStyle::PixelMetric, QStyle::PM_DockWidgetSeparatorExtent>();
    TypeMapping::registerFallbackElement<SplitterElement, QStyle::ContentsType, QStyle::CT_Splitter>();
}};

SplitterElement::SplitterElement(const UnionStyle *style, QWidget *widget)
    : FrameElement(style, widget)
{
}

void SplitterElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementNames::Splitter);

    AbstractElement::update(option);
}

bool SplitterElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    /* clang-format off */
    bool handled = false;
    std::visit(overloaded {
        [](std::nullopt_t) { },
        [](QStyle::ComplexControl) { },
        [&](QStyle::ControlElement controlElement) {
            if (controlElement == QStyle::CE_Splitter) {
                drawBackground(painter);
                handled = true;
            }
        },
        [&](QStyle::PrimitiveElement primitive) {
            if (primitive == QStyle::PE_IndicatorDockWidgetResizeHandle) {
                drawBackground(painter);
                handled = true;
            }
        }
    }, what);
    /* clang-format on */
    if (handled) {
        return true;
    }
    return FrameElement::draw(option, painter, what);
}

std::optional<qreal> SplitterElement::pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_SplitterWidth:
    case QStyle::PM_DockWidgetSeparatorExtent:
        return propertyWrapper().width();
    default:
        break;
    }
    return FrameElement::pixelMetric(option, pixelMetric);
}
