// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "ToolButtonElement.h"

#include <QToolButton>

#include "IconSubElement.h"
#include "IndicatorSubElement.h"
#include "TextSubElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static TypeMapping::Registration toolButtonRegistration{[] {
    TypeMapping::registerWidgetToElement<ToolButtonElement, QToolButton>();
    TypeMapping::registerFallbackElement<ToolButtonElement, QStyle::ComplexControl, QStyle::CC_ToolButton>();
    TypeMapping::registerFallbackElement<ToolButtonElement, QStyle::ControlElement, QStyle::CE_ToolButtonLabel>();
    TypeMapping::registerFallbackElement<ToolButtonElement, QStyle::PrimitiveElement, QStyle::PE_FrameButtonTool, QStyle::PE_PanelButtonTool>();
    TypeMapping::registerFallbackElement<ToolButtonElement, QStyle::SubControl, QStyle::SC_ToolButton, QStyle::SC_ToolButtonMenu>();
    TypeMapping::registerFallbackElement<ToolButtonElement, QStyle::ContentsType, QStyle::CT_ToolButton>();
}};

ToolButtonElement::ToolButtonElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
    if (widget) {
        widget->setGraphicsEffect(new UnionGraphicsEffect(widget));
    }
}

void ToolButtonElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType({ElementNames::ToolButton});

    const auto toolOption = qstyleoption_cast<const QStyleOptionToolButton *>(option);
    if (!toolOption) {
        return AbstractElement::update(option);
    }

    e->setHint(u"raised"_s, !option->state.testFlag(QStyle::State_AutoRaise));
    e->setHint(u"menu-open"_s, option->state.testFlags({QStyle::State_Sunken, QStyle::State_Raised}));

    const bool hasIndicator = toolOption->features.testFlag(QStyleOptionToolButton::HasMenu) || toolOption->features.testFlag(QStyleOptionToolButton::Menu);
    const bool hasPopupMenu = (hasIndicator && toolOption->features.testFlag(QStyleOptionToolButton::MenuButtonPopup));
    const bool hasInlineIndicator = (hasIndicator && !hasPopupMenu);
    const bool hasDelayedMenu = (hasInlineIndicator && toolOption->features.testFlag(QStyleOptionToolButton::PopupDelay));
    const bool hasIcon = !toolOption->icon.isNull() || (toolOption->features.testFlag(QStyleOptionToolButton::Arrow));
    const bool iconOnly = toolOption->toolButtonStyle == Qt::ToolButtonIconOnly || (toolOption->text.isEmpty() && hasIcon);

    if (hasPopupMenu) {
        m_arrowStyle = ArrowStyle::MenuButton;
    } else if (hasDelayedMenu) {
        m_arrowStyle = ArrowStyle::InlineArrow;
    } else if (hasInlineIndicator && !iconOnly) {
        m_arrowStyle = ArrowStyle::Menu;
    } else {
        m_arrowStyle = ArrowStyle::None;
    }

    e->setHint(u"with-menu"_s, m_arrowStyle == ArrowStyle::Menu);
    e->setHint(u"with-inline-arrow"_s, m_arrowStyle == ArrowStyle::InlineArrow);
    e->setHint(u"with-menu-button"_s, m_arrowStyle == ArrowStyle::MenuButton);

    m_toolButtonStyle = toolOption->toolButtonStyle;
    switch (m_toolButtonStyle) {
    case Qt::ToolButtonIconOnly:
        e->setAttribute(u"display"_s, u"icon-only"_s);
        break;
    case Qt::ToolButtonTextOnly:
        e->setAttribute(u"display"_s, u"text-only"_s);
        break;
    case Qt::ToolButtonFollowStyle:
    case Qt::ToolButtonTextBesideIcon:
        e->setAttribute(u"display"_s, u"text-beside-icon"_s);
        break;
    case Qt::ToolButtonTextUnderIcon:
        e->setAttribute(u"display"_s, u"text-under-icon"_s);
        break;
    default:
        break;
    }

    withFirstChild<IndicatorSubElement>(m_arrowStyle != ArrowStyle::None, [](auto) { });

    auto text = firstChildOfType<TextSubElement>();
    if (!text) {
        text = emplaceChildElement<TextSubElement>(style(), widget());
    }
    text->setText(toolOption->text);

    if (!m_iconElement) {
        m_iconElement = emplaceChildElement<IconSubElement>(style(), widget());
    }
    if (toolOption->features.testFlag(QStyleOptionToolButton::Arrow)) {
        switch (toolOption->arrowType) {
        case Qt::LeftArrow:
            m_iconElement->setIcon(QIcon::fromTheme(u"arrow-left"_s));
            break;
        case Qt::RightArrow:
            m_iconElement->setIcon(QIcon::fromTheme(u"arrow-right"_s));
            break;
        case Qt::UpArrow:
            m_iconElement->setIcon(QIcon::fromTheme(u"arrow-up"_s));
            break;
        case Qt::DownArrow:
            m_iconElement->setIcon(QIcon::fromTheme(u"arrow-down"_s));
            break;
        case Qt::NoArrow:
            break;
        }
    } else {
        m_iconElement->setIcon(toolOption->icon);
    }
    m_iconElement->setSize(toolOption->iconSize);

    AbstractElement::update(option);
}

bool ToolButtonElement::draw([[maybe_unused]] const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    /* clang-format off */
    bool handled = false;
    std::visit(overloaded {
        [](std::nullopt_t) { },
        [&](QStyle::ComplexControl complexControl) {
            if (complexControl == QStyle::CC_ToolButton) {
                drawBackground(painter);
                drawChildren(option, painter);
                handled = true;
            }
        },
        [&](QStyle::ControlElement controlElement) {
            if (controlElement == QStyle::CE_ToolButtonLabel) {
                drawChildren<TextSubElement>(option, painter);
                handled = true;
            }
        },
        [&](QStyle::PrimitiveElement primitiveElement) {
            switch (primitiveElement) {
            case QStyle::PE_FrameButtonTool:
                drawBackground(painter, UnionPainter::Parts::FrameOnly);
                handled = true;
                break;
            case QStyle::PE_PanelButtonTool:
                drawBackground(painter);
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

std::optional<QSizeF>
ToolButtonElement::contentsSize([[maybe_unused]] const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    if (contentsType != QStyle::CT_ToolButton && contentsType != QStyle::CT_PushButton) {
        return std::nullopt;
    }

    auto size = propertyWrapper().adjustSize(contentsSizeFromStyle, false);

    auto indicator = firstChildOfType<IndicatorSubElement>();
    if (indicator && indicator->isVisible() && m_arrowStyle == ArrowStyle::Menu) {
        // Ensure we have enough room for indicator so it wont be drawn over text
        size.rwidth() += indicator->rect().width();
    }

    return size;
}

std::optional<QRectF> ToolButtonElement::subControlRect([[maybe_unused]] const QStyleOption *option, QStyle::SubControl subControl) const
{
    if (subControl == QStyle::SC_ToolButton) {
        if (m_arrowStyle == ArrowStyle::MenuButton) {
            auto indicator = firstChildOfType<IndicatorSubElement>();
            auto r = rect();
            if (indicator->isVisible()) {
                r.setWidth(r.width() - indicator->rect().width() - propertyWrapper().spacing());
            }
            return r;
        } else {
            return rect();
        }
    }
    if (subControl == QStyle::SC_ToolButtonMenu) {
        auto indicator = firstChildOfType<IndicatorSubElement>();
        if (indicator && indicator->isVisible()) {
            return indicator->rect();
        } else {
            return QRectF{};
        }
    }

    return std::nullopt;
}

std::optional<qreal> ToolButtonElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_MenuButtonIndicator: {
        auto indicator = firstChildOfType<IndicatorSubElement>();
        if (indicator) {
            return indicator->propertyWrapper().maximumDimension();
        }
        // Fallback to iconsize if indicator size could not be found.
        [[fallthrough]];
    }
    case QStyle::PM_SmallIconSize:
    case QStyle::PM_ButtonIconSize:
        if (m_iconElement) {
            return m_iconElement->propertyWrapper().maximumDimension();
        }
        break;
    default:
        break;
    }

    return std::nullopt;
}
