// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "SizeGripElement.h"

#include "SharedNames.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration sizegripRegistration{[] {
    TypeMapping::registerFallbackElement<SizeGripElement, QStyle::ControlElement, QStyle::CE_SizeGrip>();
    TypeMapping::registerFallbackElement<SizeGripElement, QStyle::PixelMetric, QStyle::PM_SizeGripSize>();
    TypeMapping::registerFallbackElement<SizeGripElement, QStyle::ContentsType, QStyle::CT_SizeGrip>();
}};

SizeGripElement::SizeGripElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void SizeGripElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementString::SizeGrip);
    AbstractElement::update(option);
}

bool SizeGripElement::draw([[maybe_unused]] const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    bool handled = false;
    std::visit(overloaded{[](std::nullopt_t) { },
                          [&](QStyle::ControlElement element) {
                              switch (element) {
                              case QStyle::CE_SizeGrip:
                                  drawBackground(painter);
                                  handled = true;
                                  break;
                              default:
                                  break;
                              }
                          },
                          [](QStyle::ComplexControl) { },
                          [](QStyle::PrimitiveElement) { }},
               what);
    return handled;
}

std::optional<qreal> SizeGripElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_SizeGripSize:
        return propertyWrapper().width();
    default:
        break;
    }
    return std::nullopt;
}

