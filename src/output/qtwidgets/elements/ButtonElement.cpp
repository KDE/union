// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "ButtonElement.h"

#include <QPushButton>

#include "IconSubElement.h"
#include "IndicatorSubElement.h"
#include "TextSubElement.h"
#include "elements/AbstractElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;
using namespace Union::Properties;

static TypeMapping::Registration buttonRegistration{[] {
    TypeMapping::registerWidgetToElement<ButtonElement, QPushButton>();
    TypeMapping::
        registerFallbackElement<ButtonElement, QStyle::ControlElement, QStyle::CE_PushButtonBevel, QStyle::CE_PushButtonLabel, QStyle::CE_PushButton>();
    TypeMapping::registerFallbackElement<ButtonElement,
                                         QStyle::PrimitiveElement,
                                         QStyle::PE_FrameButtonBevel,
                                         QStyle::PE_FrameDefaultButton,
                                         QStyle::PE_PanelButtonCommand,
                                         QStyle::PE_PanelButtonBevel>();
    TypeMapping::registerFallbackElement<ButtonElement, QStyle::SubElement, QStyle::SE_PushButtonBevel, QStyle::SE_PushButtonFocusRect>();
    TypeMapping::
        registerFallbackElement<ButtonElement, QStyle::PixelMetric, QStyle::PM_ButtonMargin, QStyle::PM_ButtonDefaultIndicator, QStyle::PM_ButtonIconSize>();
    TypeMapping::registerFallbackElement<ButtonElement, QStyle::ContentsType, QStyle::CT_PushButton>();
}};

ButtonElement::ButtonElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
    if (widget) {
        widget->setGraphicsEffect(new UnionGraphicsEffect(widget));
    }
}

void ButtonElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementNames::Button);

    auto buttonOption = qstyleoption_cast<const QStyleOptionButton *>(option);
    if (!buttonOption) {
        return AbstractElement::update(option);
    }

    if (buttonOption->features.testFlag(QStyleOptionButton::ButtonFeature::DefaultButton)
        || buttonOption->features.testFlag(QStyleOptionButton::ButtonFeature::AutoDefaultButton)) {
        e->setState(Union::Element::State::Highlighted, true);
    }

    e->setHint(u"with-icon"_s, !buttonOption->icon.isNull());
    e->setHint(u"flat"_s, buttonOption->features.testFlag(QStyleOptionButton::Flat));
    e->setHint(u"with-menu"_s, buttonOption->features.testFlag(QStyleOptionButton::HasMenu));
    e->setHint(u"command-link-button"_s, buttonOption->features.testFlag(QStyleOptionButton::CommandLinkButton));

    if (!buttonOption->icon.isNull() && buttonOption->text.isEmpty()) {
        e->setAttribute(u"display"_s, u"icon-only"_s);
    } else if (buttonOption->icon.isNull() && !buttonOption->text.isEmpty()) {
        e->setAttribute(u"display"_s, u"text-only"_s);
    }

    auto text = firstChildOfType<TextSubElement>();
    if (!text) {
        text = emplaceChildElement<TextSubElement>(style(), widget());
    }
    text->setText(buttonOption->text);

    if (!m_iconElement) {
        m_iconElement = emplaceChildElement<IconSubElement>(style(), widget());
    }
    m_iconElement->setIcon(buttonOption->icon);
    if (buttonOption->iconSize.isValid()) {
        m_iconElement->setSize(buttonOption->iconSize);
    }

    withFirstChild<IndicatorSubElement>(buttonOption->features.testFlag(QStyleOptionButton::HasMenu), [](auto) { });
    AbstractElement::update(option);
}

bool ButtonElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    /* clang-format off */
    bool handled = false;
    std::visit(overloaded {
        [](std::nullopt_t) { },
        [&](QStyle::ControlElement element) {
            switch (element) {
            case QStyle::CE_PushButtonBevel:
                drawBackground(painter);
                handled = true;
                break;
            case QStyle::CE_PushButtonLabel:
                drawChildren<IconSubElement>(option, painter, std::nullopt);
                drawChildren<TextSubElement>(option, painter, std::nullopt);
                handled = true;
                break;
            case QStyle::CE_PushButton:
                drawBackground(painter);
                drawChildren(option, painter, std::nullopt);
                handled = true;
                break;
            default:
                break;
            }
        },
        [](QStyle::ComplexControl) { },
        [&](QStyle::PrimitiveElement primitive) {
            switch (primitive) {
            case QStyle::PE_FrameButtonBevel:
            case QStyle::PE_FrameDefaultButton:
                drawBackground(painter, UnionPainter::Parts::FrameOnly);
                handled = true;
                break;
            case QStyle::PE_PanelButtonCommand:
            case QStyle::PE_PanelButtonBevel:
            case QStyle::PE_PanelButtonTool:
                drawBackground(painter);
                handled = true;
                break;
            case QStyle::PE_IndicatorButtonDropDown:
                drawChildren<IndicatorSubElement>(option, painter);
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

std::optional<QRectF> ButtonElement::subElementRect([[maybe_unused]] const QStyleOption *option, QStyle::SubElement element) const
{
    if (element == QStyle::SE_PushButtonBevel || element == QStyle::SE_PushButtonFocusRect) {
        return UnionStyle::visualRect(direction(), rect(), propertyWrapper().backgroundRectangle(rect()));
    }

    return std::nullopt;
}

std::optional<QSizeF>
ButtonElement::contentsSize([[maybe_unused]] const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    if (contentsType != QStyle::CT_PushButton && contentsType != QStyle::CT_ToolButton) {
        return std::nullopt;
    }

    auto size = AbstractElement::contentsSize(option, contentsSizeFromStyle, contentsType).value_or(QSizeF{});
    // Since text and icon are parts of background, we need to apply the indicator width and spacing from background
    // to get the proper contentSize
    auto indicator = firstChildOfType<IndicatorSubElement>();
    if (indicator) {
        size.rwidth() += indicator->rect().width() + propertyWrapper().spacing();
    }
    return size;
}

std::optional<qreal> ButtonElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_ButtonMargin:
        return propertyWrapper().averagePadding();
    case QStyle::PM_MenuButtonIndicator:
    case QStyle::PM_ButtonDefaultIndicator:
        return propertyWrapper().averageBorderSize();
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
