// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "MenuElement.h"
#include "MenuItemElement.h"
#include <QMenu>

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static OptionToElementRegistration<MenuElement, QStyleOption::SO_Default> menuOptionRegistration;
static WidgetToElementRegistration<MenuElement, QMenu> menuWidgetRegistration;

MenuElement::MenuElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
    if (widget) {
        // widget->setGraphicsEffect(new UnionGraphicsEffect(widget));
    }
}

void MenuElement::update(const QStyleOption *option)
{
    if (auto menuOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
        auto subElement = m_items.value(menuOption->text, nullptr);
        if (!subElement) {
            subElement = emplaceChildElement<MenuItemElement>(style(), widget());
            m_items.insert(menuOption->text, subElement);
        }
        subElement->update(option);
        return;
    }
    auto e = ensureElement();
    e->setType(ElementString::Menu);
    if (option) {
        // Ensure we have room to draw the border frame
        auto opt = *option;
        auto borders = propertyWrapper().borderSize();
        opt.rect = opt.rect.adjusted(borders.left(), borders.top(), -borders.right(), -borders.bottom());
        AbstractElement::update(&opt);
    } else {
        AbstractElement::update(option);
    }
}

void MenuElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    std::visit(overloaded{//
                          [](std::nullopt_t) { },
                          [&](QStyle::ControlElement control) {
                              switch (control) {
                              case QStyle::CE_MenuItem:
                                  if (auto menuOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
                                      auto subElement = m_items.value(menuOption->text);
                                      if (subElement) {
                                          subElement->draw(option, painter, what);
                                      }
                                  }
                                  break;
                              default:
                                  break;
                              }
                          },
                          [](QStyle::ComplexControl) { },
                          [&](QStyle::PrimitiveElement primitive) {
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

std::optional<QSizeF> MenuElement::contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    if (contentsType == QStyle::CT_MenuItem) {
        auto menuOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
        auto subElement = menuOption ? m_items.value(menuOption->text, nullptr) : nullptr;
        if (subElement) {
            return subElement->contentsSize(option, contentsSizeFromStyle, contentsType);
        }
    }

    return contentsSizeFromStyle;
}

std::optional<qreal> MenuElement::pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    if (pixelMetric == QStyle::PM_MenuButtonIndicator) {
        auto menuOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
        auto subElement = menuOption ? m_items.value(menuOption->text, nullptr) : nullptr;
        if (subElement) {
            return subElement->pixelMetric(option, pixelMetric);
        }
    }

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
