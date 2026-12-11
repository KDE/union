// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "ScrollAreaCornerElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration scrollAreaCornerRegistration{[] {
    TypeMapping::registerFallbackElement<ScrollAreaCornerElement, QStyle::PrimitiveElement, QStyle::PE_PanelScrollAreaCorner>();
}};

ScrollAreaCornerElement::ScrollAreaCornerElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void ScrollAreaCornerElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementString::ScrollAreaCorner);
    AbstractElement::update(option);
}

bool ScrollAreaCornerElement::draw([[maybe_unused]] const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    bool handled = false;
    std::visit(overloaded{[](std::nullopt_t) { },
                          [](QStyle::ControlElement) { },
                          [](QStyle::ComplexControl) { },
                          [&](QStyle::PrimitiveElement primitive) {
                              switch (primitive) {
                              case QStyle::PE_PanelScrollAreaCorner:
                                  drawBackground(painter);
                                  handled = true;
                                  break;
                              default:
                                  break;
                              }
                          }},
               what);
    return handled;
}

