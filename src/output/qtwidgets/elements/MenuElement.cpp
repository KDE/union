// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "MenuElement.h"
#include <QMenu>

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static OptionToElementRegistration<MenuElement, QStyleOption::SO_Default> menuOptionRegistration;
static WidgetToElementRegistration<MenuElement, QMenu> menuWidgetRegistration;

MenuElement::MenuElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
    if (widget) {
        widget->setGraphicsEffect(new UnionGraphicsEffect(widget));
    }
}

void MenuElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementString::Menu);
    AbstractElement::update(option);
}

void MenuElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    std::visit(overloaded{//
                          [](std::nullopt_t) { },
                          [](QStyle::ControlElement) { },
                          [](QStyle::ComplexControl) { },
                          [this, painter](QStyle::PrimitiveElement primitive) {
                              switch (primitive) {
                              case QStyle::PE_PanelMenu:
                                  drawBackground(painter);
                                  break;
                              case QStyle::PE_FrameMenu:
                                  drawBackground(painter, UnionPainter::Parts::FrameOnly);
                                  break;
                              default:
                                  break;
                              }
                          }},
               what);
}

std::optional<QSizeF>
MenuElement::contentsSize([[maybe_unused]] const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    return contentsSizeFromStyle;
}

std::optional<qreal> MenuElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_MenuVMargin:
        return propertyWrapper().averageVPadding();
    case QStyle::PM_MenuHMargin:
        return propertyWrapper().averageHPadding();
    case QStyle::PM_MenuPanelWidth: // This is actually border width according docs
        return propertyWrapper().averageBorderSize();
    case QStyle::PM_MenuDesktopFrameWidth:
        return 0; // Fusion also returns 0, likely unused
    default:
        break;
    }
    return std::nullopt;
}
