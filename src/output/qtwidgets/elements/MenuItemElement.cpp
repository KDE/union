// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "MenuItemElement.h"

#include <QApplication>

#include "IconSubElement.h"
#include "IndicatorSubElement.h"
#include "TextSubElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static TypeMapping::Registration menuitemRegistration{[] {
    TypeMapping::registerFallbackElement<MenuItemElement, QStyle::ControlElement, QStyle::CE_MenuItem>();
    TypeMapping::registerFallbackElement<MenuItemElement, QStyle::PixelMetric, QStyle::PM_MenuButtonIndicator>();
}};

MenuItemElement::MenuItemElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
    setFlag(AbstractElementFlag::DrawMnemonics);
}

void MenuItemElement::update(const QStyleOption *option)
{
    const auto menuItemOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
    // Inspect if we have all our menuItemOption stuff set
    m_isSeparator = menuItemOption ? (menuItemOption->menuItemType == QStyleOptionMenuItem::Separator) : false;
    m_hasSubMenu = menuItemOption ? (menuItemOption->menuItemType == QStyleOptionMenuItem::SubMenu) : false;
    m_hasCheckBox = menuItemOption ? (menuItemOption->checkType == QStyleOptionMenuItem::NonExclusive) : false;
    m_hasRadioButton = menuItemOption ? (menuItemOption->checkType == QStyleOptionMenuItem::Exclusive) : false;
    m_hasText = menuItemOption ? !menuItemOption->text.isEmpty() : false;
    m_hasIcon = menuItemOption ? !menuItemOption->icon.isNull() : false;

    // Setup type
    auto e = ensureElement();
    if (m_isSeparator) {
        e->setType(ElementString::MenuSeparator);
    } else {
        e->setType(ElementString::MenuItem);
    }

    // Setup hints
    IdentifierList hints;
    if (m_hasSubMenu) {
        hints.append(u"with-submenu"_s);
    }
    if (m_isSeparator && m_hasText) {
        hints.append(u"with-title"_s);
    }
    if (m_hasRadioButton) {
        hints.append(u"exclusive"_s);
    }
    e->setHints(hints);

    // Add icon
    withFirstChild<IconSubElement>(m_hasIcon && !QApplication::testAttribute(Qt::AA_DontShowIconsInMenus), [&](auto element) {
        element->setIcon(menuItemOption->icon);
        if (element->propertyWrapper().width() > menuItemOption->maxIconWidth) {
            element->setSize(QSize(menuItemOption->maxIconWidth, menuItemOption->maxIconWidth));
        }
    });

    // Add checkbox
    if (m_hasCheckBox || m_hasRadioButton) {
        if (!m_indicatorElement) {
            m_indicatorElement = emplaceChildElement<IndicatorSubElement>(style(), widget());
        }
    }

    // Add submenu arrow
    if (m_hasSubMenu) {
        if (!m_arrowElement) {
            m_arrowElement = emplaceChildElement<IndicatorSubElement>(style(), widget(), ElementString::Arrow);
        }
        m_arrowElement->setIcon(style()->unionIcon(properties(), u"arrow-right-symbolic"_s));
    }

    // Add text
    withFirstChild<TextSubElement>(m_hasText, [&](auto element) {
        element->setText(menuItemOption->text);
    });

    AbstractElement::update(option);
}

bool MenuItemElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    auto handled = false;
    std::visit(overloaded{//
                          [](std::nullopt_t) { },
                          [](QStyle::ComplexControl) { },
                          [&](QStyle::ControlElement controlElement) {
                              switch (controlElement) {
                              case QStyle::CE_MenuItem:
                                  drawBackground(painter);
                                  drawChildren<IconSubElement>(option, painter, std::nullopt);
                                  drawChildren<TextSubElement>(option, painter, std::nullopt);
                                  if ((m_hasCheckBox || m_hasRadioButton) && m_indicatorElement) {
                                      m_indicatorElement->draw(option, painter, std::nullopt);
                                  }
                                  if (m_hasSubMenu && m_arrowElement) {
                                      m_arrowElement->draw(option, painter, std::nullopt);
                                  }
                                  handled = true;
                                  break;
                              default:
                                  break;
                              }
                          },
                          [](QStyle::PrimitiveElement) { }},
               what);
    return handled;
}

std::optional<QSizeF> MenuItemElement::contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    QSizeF preferredSize = contentsSizeFromStyle;
    if (const auto menuItemOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
        // Handle separator separately (pun not intended)
        if (m_isSeparator) {
            auto width = propertyWrapper().width();
            auto height = propertyWrapper().height();
            if (!menuItemOption->text.isEmpty()) {
                if (preferredSize.width() > width) {
                    width = preferredSize.width();
                }
                if (preferredSize.height() > height) {
                    height = preferredSize.height();
                }
            }
            QSizeF separatorSize(width, height);
            preferredSize = AbstractElement::contentsSize(option, separatorSize, contentsType).value_or(preferredSize);
        } else {
            QSizeF itemSize(contentsSizeFromStyle);
            const qreal spacing = propertyWrapper().spacing();
            if (!menuItemOption->text.isEmpty()) {
                itemSize.rwidth() += spacing;
            }
            if (!menuItemOption->icon.isNull()) {
                itemSize.rwidth() += spacing;
            }
            if (m_hasSubMenu) {
                itemSize.rwidth() += spacing;
            }
            if (menuItemOption->menuHasCheckableItems) {
                const bool exclusive = (menuItemOption->checkType == QStyleOptionMenuItem::Exclusive);
                const qreal labelSpacing =
                    style()->pixelMetric(exclusive ? QStyle::PM_RadioButtonLabelSpacing : QStyle::PM_CheckBoxLabelSpacing, menuItemOption, widget()) + spacing;
                itemSize.rwidth() += style()->pixelMetric(exclusive ? QStyle::PM_ExclusiveIndicatorWidth : QStyle::PM_IndicatorWidth, menuItemOption, widget())
                    + spacing + labelSpacing;
            }
            if (!m_shortcutText.isEmpty()) {
                itemSize.rwidth() += spacing;
            }
            preferredSize = AbstractElement::contentsSize(option, itemSize, contentsType).value_or(preferredSize);
        }
    }

    return preferredSize;
}

std::optional<qreal> MenuItemElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_MenuButtonIndicator:
        if (m_hasSubMenu) {
            return m_arrowElement->propertyWrapper().width();
        }
    default:
        break;
    }
    return std::nullopt;
}

Union::Element::States MenuItemElement::states(const QStyleOption *option) const
{
    Union::Element::States states = AbstractElement::states(option);
    if (const auto menuItemOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
        states.setFlag(Union::Element::State::Checked, menuItemOption->checked);
        // Menuitems for some reason do not get mouseover, but they get selected instead
        states.setFlag(Union::Element::State::Hovered, menuItemOption->state.testFlag(QStyle::State_Selected));
    }
    return states;
}