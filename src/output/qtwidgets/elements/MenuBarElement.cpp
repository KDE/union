// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "MenuBarElement.h"

#include <QLayout>
#include <QMainWindow>
#include <QMenuBar>

#include "MenuBarItemElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration menuBarRegistration{[] {
    TypeMapping::registerWidgetToElement<MenuBarElement, QMenuBar>();
    TypeMapping::registerFallbackElement<MenuBarElement, QStyle::ControlElement, QStyle::CE_MenuBarItem, QStyle::CE_MenuBarEmptyArea>();
    TypeMapping::registerFallbackElement<MenuBarElement, QStyle::PrimitiveElement, QStyle::PE_PanelMenuBar>();
    TypeMapping::registerFallbackElement<MenuBarElement,
                                         QStyle::PixelMetric,
                                         QStyle::PM_MenuBarVMargin,
                                         QStyle::PM_MenuBarHMargin,
                                         QStyle::PM_MenuBarPanelWidth,
                                         QStyle::PM_MenuBarItemSpacing>();
    TypeMapping::registerFallbackElement<MenuBarElement, QStyle::ContentsType, QStyle::CT_MenuBar>();
}};

MenuBarElement::MenuBarElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void MenuBarElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementString::MenuBar);
    AbstractElement::update(option);

    if (auto menuOption = qstyleoption_cast<const QStyleOptionMenuItemV2 *>(option)) {
        auto subElement = m_items.value(menuOption->text, nullptr);
        if (!subElement) {
            subElement = emplaceChildElement<MenuBarItemElement>(style(), widget());
            m_items.insert(menuOption->text, subElement);
        }
        subElement->update(option);
        return;
    }
}

bool MenuBarElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    /* clang-format off */
    bool handled = false;
    std::visit(overloaded {//
        [](std::nullopt_t) { },
        [](QStyle::ComplexControl) { },
        [&](QStyle::ControlElement controlElement) {
            switch (controlElement) {
            case QStyle::CE_MenuBarItem: {
                // We need to also draw the MenuBar background underneath the menu item as otherwise
                // we can end up with missing background since QMenuBar does not treat the menu bar
                // as a single rectangle.
                UnionPainter unionPainter(painter, properties());
                unionPainter.setRect(option->rect);
                unionPainter.draw();

                if (auto menuOption = qstyleoption_cast<const QStyleOptionMenuItemV2 *>(option)) {
                    auto subElement = m_items.value(menuOption->text);
                    if (subElement) {
                        subElement->draw(option, painter, what);
                    }
                }
                handled = true;
                break;
            }
            case QStyle::CE_MenuBarEmptyArea:
                drawBackground(painter);
                handled = true;
                break;
            default:
                break;
            }
        },
        [&](QStyle::PrimitiveElement primitive) {
            if (primitive == QStyle::PE_PanelMenuBar && !widget()) {
                drawBackground(painter);
                handled = true;
            }
        }
    }, what);
    return handled;
    /* clang-format on */
}

std::optional<QSizeF> MenuBarElement::contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    if (contentsType == QStyle::CT_MenuBarItem) {
        auto menuOption = qstyleoption_cast<const QStyleOptionMenuItemV2 *>(option);
        auto subElement = menuOption ? m_items.value(menuOption->text, nullptr) : nullptr;
        if (subElement) {
            return subElement->contentsSize(option, contentsSizeFromStyle, contentsType);
        }
    } else if (contentsType == QStyle::CT_MenuBar) {
        return AbstractElement::contentsSize(option, contentsSizeFromStyle, contentsType);
    }
    return std::nullopt;
}

std::optional<int> Union::Widgets::MenuBarElement::styleHint([[maybe_unused]] const QStyleOption *option, QStyle::StyleHint styleHint) const
{
    switch (styleHint) {
    case QStyle::SH_MenuBar_AltKeyNavigation:
    case QStyle::SH_MainWindow_SpaceBelowMenuBar:
        return 0;
    default:
        break;
    }

    return std::nullopt;
}

std::optional<qreal> MenuBarElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_MenuBarVMargin:
        return propertyWrapper().averageVPadding();
    case QStyle::PM_MenuBarHMargin:
        return propertyWrapper().averageHPadding();
    case QStyle::PM_MenuBarPanelWidth:
        return 0;
    case QStyle::PM_MenuBarItemSpacing:
        return propertyWrapper().spacing();
    case QStyle::PM_SmallIconSize:
        return 0;
    default:
        break;
    }
    return std::nullopt;
}
