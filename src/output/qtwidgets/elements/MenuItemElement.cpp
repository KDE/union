// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "MenuItemElement.h"
#include "TextSubElement.h"

#include <QApplication>

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static OptionToElementRegistration<MenuItemElement, QStyleOption::SO_MenuItem> menuItemOptionRegistration;

MenuItemElement::MenuItemElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
    , m_isSeparator(false)
    , m_hasSubMenu(false)
    , m_hasCheckBox(false)
    , m_hasRadioButton(false)
    , m_hasCheckableItems(false)
    , m_shortcutText(QString())
{
    setFlag(AbstractElementFlag::DrawMnemonics);
}

void MenuItemElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementString::MenuItem);
    if (const auto menuItemOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
        m_isSeparator = (menuItemOption->menuItemType == QStyleOptionMenuItem::Separator);
        if (m_isSeparator) {
            e->setType(ElementString::MenuSeparator);
        }
        m_hasSubMenu = (menuItemOption->menuItemType == QStyleOptionMenuItem::SubMenu);
        m_hasCheckBox = (menuItemOption->checkType == QStyleOptionMenuItem::NonExclusive);
        m_hasRadioButton = (menuItemOption->checkType == QStyleOptionMenuItem::Exclusive);
        m_hasCheckableItems = menuItemOption->menuHasCheckableItems;
        const auto maxIconSize = QSize(menuItemOption->maxIconWidth, menuItemOption->maxIconWidth);
        IdentifierList hints;
        if (m_hasSubMenu) {
            hints.append(u"with-submenu"_s);
        }
        if (m_isSeparator && !menuItemOption->text.isEmpty()) {
            hints.append(u"with-title"_s);
        }
        if (m_hasRadioButton) {
            hints.append(u"exclusive"_s);
        }
        e->setHints(hints);

        withFirstChild<IconSubElement>(!QApplication::testAttribute(Qt::AA_DontShowIconsInMenus), [&](auto element) {
            element->setIcon(menuItemOption->icon);
            element->setSize(maxIconSize);
        });

        firstChildOfType<IndicatorSubElement>(m_hasCheckBox || m_hasRadioButton);

        if (m_hasSubMenu) {
            if (!m_arrowElement) {
                m_arrowElement = emplaceChildElement<IndicatorSubElement>(style(), widget(), ElementString::Arrow);
            }
            m_arrowElement->setIcon(style()->unionIcon(properties(), u"arrow-right-symbolic"_s));
        }

        withFirstChild<TextSubElement>(!menuItemOption->text.isEmpty(), [&](auto element) {
            element->setText(menuItemOption->text);
        });
    }
    AbstractElement::update(option);
}

void MenuItemElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    std::visit(overloaded{//
                          [](std::nullopt_t) { },
                          [](QStyle::ComplexControl) { },
                          [&](QStyle::ControlElement controlElement) {
                              switch (controlElement) {
                              case QStyle::CE_MenuItem:
                                  drawBackground(painter);
                                  drawChildren(option, painter, std::nullopt);
                                  if (m_hasSubMenu && m_arrowElement) {
                                      m_arrowElement->draw(option, painter, std::nullopt);
                                  }
                                  break;
                              default:
                                  break;
                              }
                          },
                          [](QStyle::PrimitiveElement) { }},
               what);
}

std::optional<QSizeF> MenuItemElement::contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    QSizeF preferredSize = contentsSizeFromStyle;
    if (const auto menuItemOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
        // Handle separator separately (pun not intended)
        if (menuItemOption->menuItemType == QStyleOptionMenuItem::Separator) {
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