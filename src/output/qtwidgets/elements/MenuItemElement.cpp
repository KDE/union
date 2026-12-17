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
    TypeMapping::registerFallbackElement<MenuItemElement, QStyle::ContentsType, QStyle::CT_MenuItem>();
}};

MenuItemElement::MenuItemElement(const UnionStyle *style, QWidget *widget, bool hasCheckableItems)
    : AbstractElement(style, widget)
    , m_hasCheckableItems(hasCheckableItems)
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
    m_hasIcon = (menuItemOption ? menuItemOption->maxIconWidth > 0 : false) && !QApplication::testAttribute(Qt::AA_DontShowIconsInMenus);
    m_hasCheckableItems = menuItemOption ? menuItemOption->menuHasCheckableItems : false;

    if (menuItemOption) {
        setEnabled(menuItemOption->state.testFlag(QStyle::State_Enabled));
    } else {
        resetEnabled();
    }

    // Setup type
    auto e = ensureElement();
    if (m_isSeparator) {
        e->setType(ElementNames::MenuSeparator);
    } else {
        e->setType(ElementNames::MenuItem);
    }

    // Setup hints
    IdentifierList hints;
    if (m_hasSubMenu) {
        hints.append(u"with-submenu"_s);
    }
    if (m_isSeparator && !menuItemOption->text.isNull()) {
        hints.append(u"with-title"_s);
    }
    if (m_hasRadioButton) {
        hints.append(u"exclusive"_s);
    }
    e->setHints(hints);

    // Add icon
    if (!m_iconElement) {
        m_iconElement = emplaceChildElement<IconSubElement>(style(), widget());
    }
    if (m_hasIcon) {
        m_iconElement->resetVisible();
        m_iconElement->setIcon(menuItemOption->icon);
        if (m_iconElement->propertyWrapper().width() > menuItemOption->maxIconWidth) {
            m_iconElement->setSize(QSize(menuItemOption->maxIconWidth, menuItemOption->maxIconWidth));
        }
    } else {
        m_iconElement->setVisible(false);
    }

    // Add checkbox
    if (!m_indicatorElement) {
        m_indicatorElement = emplaceChildElement<IndicatorSubElement>(style(), widget());
    }
    m_indicatorElement->setVisible(m_hasCheckableItems);

    // Add submenu arrow
    if (!m_arrowElement) {
        m_arrowElement = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::Arrow);
    }
    m_arrowElement->setIcon(style()->unionIcon(properties(), u"arrow-right-symbolic"_s));
    m_arrowElement->setVisible(m_hasSubMenu);

    // Add text
    auto text = menuItemOption ? menuItemOption->text : QString{};
    auto shortcutText = QString{};
    const int tabPosition(text.indexOf(QLatin1Char('\t')));
    if (tabPosition >= 0) {
        shortcutText = text.mid(tabPosition + 1);
        text = text.left(tabPosition);
    }

    if (!m_textElement) {
        m_textElement = emplaceChildElement<TextSubElement>(style(), widget());
    }
    m_textElement->setText(text);

    if (!m_shortcutTextElement) {
        m_shortcutTextElement = emplaceChildElement<TextSubElement>(style(), widget(), SubElementNames::Shortcut);
    }
    m_shortcutTextElement->setText(shortcutText);
    m_shortcutTextElement->setVisible(!shortcutText.isEmpty());

    AbstractElement::update(option);
}

bool MenuItemElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    /* clang-format off */
    auto handled = false;
    std::visit(overloaded{//
        [](std::nullopt_t) { },
        [](QStyle::ComplexControl) { },
        [&](QStyle::ControlElement controlElement) {
            switch (controlElement) {
            case QStyle::CE_MenuItem:
                drawBackground(painter);
                // We want to have an indicator for spacing, but should only
                // draw it when we actually have a checkable item.
                if (m_hasCheckBox || m_hasRadioButton) {
                    drawChildren<IndicatorSubElement>(option, painter);
                }
                drawChildren<IconSubElement>(option, painter);
                drawChildren<TextSubElement>(option, painter);
                if (m_arrowElement->isVisible()) {
                    m_arrowElement->draw(option, painter);
                }
                handled = true;
                break;
            default:
                break;
            }
        },
        [](QStyle::PrimitiveElement) { }
    }, what);
    return handled;
    /* clang-format on */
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
            QSizeF itemSize;
            const qreal spacing = propertyWrapper().spacing();
            if (auto text = firstChildOfType<TextSubElement>()) {
                itemSize.rwidth() += text->rect().width() + spacing;
            }
            if (auto icon = firstChildOfType<IconSubElement>()) {
                itemSize.rwidth() += icon->rect().width() + spacing;
            }
            if (m_arrowElement) {
                itemSize.rwidth() += m_arrowElement->rect().width() + spacing;
            }
            if (m_indicatorElement && m_hasCheckableItems) {
                auto margins = m_indicatorElement->propertyWrapper().margins();
                itemSize.rwidth() += m_indicatorElement->rect().width() + spacing + margins.left() + margins.right();
            }
            if (m_shortcutTextElement) {
                itemSize.rwidth() += m_shortcutTextElement->rect().width() + spacing;
            }
            // Ensure we are at least the size of contentsSizeFromStyle
            itemSize = itemSize.expandedTo(contentsSizeFromStyle);

            preferredSize = AbstractElement::contentsSize(option, itemSize, contentsType).value_or(preferredSize);
        }
    }

    return preferredSize;
}

std::optional<qreal> MenuItemElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_SmallIconSize:
        if (m_iconElement) {
            return m_iconElement->propertyWrapper().maximumDimension();
        }
        break;
    case QStyle::PM_MenuButtonIndicator:
        if (m_hasSubMenu) {
            return m_arrowElement->propertyWrapper().width();
        }
        break;
    case QStyle::PM_IndicatorWidth:
        if (m_indicatorElement) {
            auto margins = m_indicatorElement->propertyWrapper().margins();
            return m_indicatorElement->propertyWrapper().width() + margins.left() + margins.right();
        }
        break;
    case QStyle::PM_IndicatorHeight:
        if (m_indicatorElement) {
            auto margins = m_indicatorElement->propertyWrapper().margins();
            return m_indicatorElement->propertyWrapper().height() + margins.top() + margins.bottom();
        }
        break;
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
