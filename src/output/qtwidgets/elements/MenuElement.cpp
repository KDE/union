// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "MenuElement.h"

#include <QMenu>

#include "MenuItemElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration menuRegistration{[] {
    TypeMapping::registerWidgetToElement<MenuElement, QMenu>();
    TypeMapping::registerFallbackElement<MenuElement, QStyle::PrimitiveElement, QStyle::PE_PanelMenu, QStyle::PE_FrameMenu>();
    TypeMapping::registerFallbackElement<MenuElement,
                                         QStyle::PixelMetric,
                                         QStyle::PM_MenuVMargin,
                                         QStyle::PM_MenuHMargin,
                                         QStyle::PM_MenuPanelWidth,
                                         QStyle::PM_MenuDesktopFrameWidth>();
    TypeMapping::registerFallbackElement<MenuElement, QStyle::ContentsType, QStyle::CT_Menu>();
}};

MenuElement::MenuElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void MenuElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementNames::Menu);
    if (auto menuOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
        auto subElement = m_items.value(menuOption->text, nullptr);
        if (!subElement) {
            subElement = emplaceChildElement<MenuItemElement>(style(), widget(), menuOption->menuHasCheckableItems);
            m_items.insert(menuOption->text, subElement);
        }
        subElement->update(option);
        return;
    }
    if (properties() && widget() && !m_shadowRenderer) {
        m_shadowRenderer = std::make_unique<ShadowRenderer>(properties());
    }
    AbstractElement::update(option);
}

bool MenuElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    /* clang-format off */
    bool handled = false;
    std::visit(overloaded {
        [](std::nullopt_t) { },
        [&](QStyle::ControlElement control) {
            switch (control) {
            case QStyle::CE_MenuItem:
                if (auto menuOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
                    auto subElement = m_items.value(menuOption->text);
                    if (subElement) {
                        subElement->draw(option, painter, what);
                        handled = true;
                    }
                }
                break;
            case QStyle::CE_MenuEmptyArea:
                drawBackground(painter);
                handled = true;
                break;
            default:
                break;
            }
        },
        [](QStyle::ComplexControl) { },
        [&](QStyle::PrimitiveElement primitive) {
            switch (primitive) {
            case QStyle::PE_PanelMenu:
                if (m_shadowRenderer) {
                    m_shadowRenderer->drawShadow(widget());
                }
                drawBackground(painter);
                handled = true;
                break;
            case QStyle::PE_FrameMenu:
                drawBackground(painter, UnionPainter::Parts::FrameOnly);
                handled = true;
                break;
            default:
                break;
            }
        }
    }, what);
    return handled;
    /* clang-format on */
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
    std::optional<qreal> result;
    if (auto menuOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
        auto subElement = m_items.value(menuOption->text, nullptr);
        if (subElement) {
            result = subElement->pixelMetric(option, pixelMetric);
        }
    } else if (auto item = firstChildOfType<MenuItemElement>()) {
        result = item->pixelMetric(option, pixelMetric);
    }

    if (result) {
        return result;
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
    case QStyle::PM_SubMenuOverlap:
        return 0;
    default:
        break;
    }
    return std::nullopt;
}

std::optional<int> MenuElement::styleHint([[maybe_unused]] const QStyleOption *option, QStyle::StyleHint styleHint) const
{
    switch (styleHint) {
    case QStyle::SH_Menu_AllowActiveAndDisabled:
    case QStyle::SH_Menu_FadeOutOnHide:
    case QStyle::SH_Menu_FlashTriggeredItem:
        return false;
    case QStyle::SH_Menu_SupportsSections:
        return true;
    case QStyle::SH_Menu_Mask:
        return 0;
    default:
        break;
    }

    return std::nullopt;
}
