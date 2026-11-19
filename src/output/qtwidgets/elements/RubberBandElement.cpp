// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "RubberBandElement.h"

#include <QRubberBand>
#include <QStyleOptionRubberBand>

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration rubberbandRegistration{[] {
    TypeMapping::registerWidgetToElement<RubberBandElement, QRubberBand>();
    TypeMapping::registerFallbackElement<RubberBandElement, QStyle::ControlElement, QStyle::CE_RubberBand>();
}};

RubberBandElement::RubberBandElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void RubberBandElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementString::RubberBand);
    AbstractElement::update(option);
}

bool RubberBandElement::draw([[maybe_unused]] const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    bool handled = false;
    std::visit(overloaded{[](std::nullopt_t) { },
                          [&](QStyle::ControlElement element) {
                              switch (element) {
                              case QStyle::CE_RubberBand:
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