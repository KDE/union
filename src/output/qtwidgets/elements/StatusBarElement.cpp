// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "StatusBarElement.h"

#include <QStatusBar>

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration statusbarRegistration{[] {
    TypeMapping::registerWidgetToElement<StatusBarElement, QStatusBar>();
    TypeMapping::registerFallbackElement<StatusBarElement, QStyle::PrimitiveElement, QStyle::PE_PanelStatusBar, QStyle::PE_FrameStatusBarItem>();
}};
StatusBarElement::StatusBarElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void StatusBarElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementNames::StatusBar);

    if (!m_item) {
        m_item = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::Item);
    }

    AbstractElement::update(option);
}

bool StatusBarElement::draw([[maybe_unused]] const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    bool handled = false;
    std::visit(overloaded{[](std::nullopt_t) { },
                          [](QStyle::ControlElement) { },
                          [](QStyle::ComplexControl) { },
                          [&](QStyle::PrimitiveElement primitive) {
                              switch (primitive) {
                              case QStyle::PE_PanelStatusBar:
                                  drawBackground(painter);
                                  handled = true;
                                  break;
                              case QStyle::PE_FrameStatusBarItem:
                                  if (m_item) {
                                      m_item->draw(option, painter, what);
                                      handled = true;
                                  }
                                  break;
                              default:
                                  break;
                              }
                          }},
               what);
    return handled;
}
