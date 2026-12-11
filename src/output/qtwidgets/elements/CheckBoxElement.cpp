// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "CheckBoxElement.h"

#include <QCheckBox>
#include <QRadioButton>

#include "IconSubElement.h"
#include "IndicatorSubElement.h"
#include "TextSubElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration checkBoxRegistration{[] {
    TypeMapping::registerWidgetToElement<CheckBoxElement, QCheckBox, QRadioButton>();
    TypeMapping::registerFallbackElement<CheckBoxElement,
                                         QStyle::ControlElement,
                                         QStyle::CE_CheckBox,
                                         QStyle::CE_RadioButton,
                                         QStyle::CE_CheckBoxLabel,
                                         QStyle::CE_RadioButtonLabel>();
    TypeMapping::registerFallbackElement<CheckBoxElement, QStyle::PrimitiveElement, QStyle::PE_IndicatorCheckBox, QStyle::PE_IndicatorRadioButton>();
    TypeMapping::registerFallbackElement<CheckBoxElement,
                                         QStyle::SubElement,
                                         QStyle::SE_CheckBoxClickRect,
                                         QStyle::SE_CheckBoxFocusRect,
                                         QStyle::SE_CheckBoxContents,
                                         QStyle::SE_RadioButtonClickRect,
                                         QStyle::SE_RadioButtonFocusRect,
                                         QStyle::SE_RadioButtonContents,
                                         QStyle::SE_CheckBoxIndicator,
                                         QStyle::SE_RadioButtonIndicator>();
    TypeMapping::registerFallbackElement<CheckBoxElement,
                                         QStyle::PixelMetric,
                                         QStyle::PM_CheckBoxLabelSpacing,
                                         QStyle::PM_RadioButtonLabelSpacing,
                                         QStyle::PM_IndicatorWidth,
                                         QStyle::PM_ExclusiveIndicatorWidth,
                                         QStyle::PM_IndicatorHeight,
                                         QStyle::PM_ExclusiveIndicatorHeight>();
    TypeMapping::registerFallbackElement<CheckBoxElement, QStyle::ContentsType, QStyle::CT_CheckBox, QStyle::CT_RadioButton>();
}};

CheckBoxElement::CheckBoxElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void CheckBoxElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    if (qobject_cast<QCheckBox *>(widget())) {
        e->setType(ElementString::CheckBox);
    } else if (qobject_cast<QRadioButton *>(widget())) {
        e->setType(ElementString::RadioButton);
    }

    if (!m_indicatorElement) {
        m_indicatorElement = emplaceChildElement<IndicatorSubElement>(style(), widget());
    }

    if (auto buttonOption = qstyleoption_cast<const QStyleOptionButton *>(option); buttonOption) {
        e->setHint(u"with-icon"_s, !buttonOption->icon.isNull());

        if (buttonOption->state.testFlag(QStyle::State_NoChange)) {
            e->setHint(u"indeterminate"_s, true);
        } else {
            e->setHint(u"indeterminate"_s, false);
        }

        withFirstChild<TextSubElement>(!buttonOption->text.isEmpty(), [&](auto element) {
            element->setText(buttonOption->text);
        });

        withFirstChild<IconSubElement>(!buttonOption->icon.isNull(), [&](auto element) {
            element->setIcon(buttonOption->icon);
            element->setSize(buttonOption->iconSize);
        });
    }

    AbstractElement::update(option);
}

bool CheckBoxElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    /* clang-format off */
    bool handled = false;
    std::visit(overloaded {
        [](std::nullopt_t) { },
        [](QStyle::ComplexControl) { },
        [&](QStyle::ControlElement controlElement) {
            switch (controlElement) {
            case QStyle::CE_CheckBox:
                element()->setType(ElementString::CheckBox);
                drawBackground(painter);
                drawChildren(option, painter, std::nullopt);
                handled = true;
                break;
            case QStyle::CE_RadioButton:
                element()->setType(ElementString::RadioButton);
                drawBackground(painter);
                drawChildren(option, painter, std::nullopt);
                handled = true;
                break;
            case QStyle::CE_CheckBoxLabel:
                element()->setType(ElementString::CheckBox);
                drawChildren<TextSubElement>(option, painter, std::nullopt);
                handled = true;
                break;
            case QStyle::CE_RadioButtonLabel:
                element()->setType(ElementString::RadioButton);
                drawChildren<TextSubElement>(option, painter, std::nullopt);
                handled = true;
                break;
            default:
                break;
            }
        },
        [&](QStyle::PrimitiveElement primitiveElement) {
            switch (primitiveElement) {
            case QStyle::PE_IndicatorCheckBox:
                element()->setType(ElementString::CheckBox);
                drawChildren<IndicatorSubElement>(option, painter, std::nullopt);
                handled = true;
                break;
            case QStyle::PE_IndicatorRadioButton:
                element()->setType(ElementString::RadioButton);
                drawChildren<IndicatorSubElement>(option, painter, std::nullopt);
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

std::optional<QSizeF> CheckBoxElement::contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    if (contentsType != QStyle::CT_CheckBox && contentsType != QStyle::CT_RadioButton) {
        return std::nullopt;
    }

    auto size = AbstractElement::contentsSize(option, contentsSizeFromStyle, contentsType).value_or(QSizeF{});
    // Ensure indicator size is taken into account with the label
    size.rwidth() += propertyWrapper().spacing() + m_indicatorElement->rect().width();
    return size;
}

std::optional<QRectF> CheckBoxElement::subElementRect([[maybe_unused]] const QStyleOption *option, QStyle::SubElement element) const
{
    switch (element) {
    case QStyle::SE_CheckBoxClickRect:
    case QStyle::SE_CheckBoxFocusRect:
    case QStyle::SE_CheckBoxContents:
    case QStyle::SE_RadioButtonClickRect:
    case QStyle::SE_RadioButtonFocusRect:
    case QStyle::SE_RadioButtonContents:
        return rect();
    case QStyle::SE_CheckBoxIndicator:
    case QStyle::SE_RadioButtonIndicator:
        return visualRect(m_indicatorElement);
    default:
        break;
    }

    // The indicator is drawn standalone (PE_IndicatorCheckBox for example)
    return std::nullopt;
}

std::optional<qreal> CheckBoxElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_CheckBoxLabelSpacing:
    case QStyle::PM_RadioButtonLabelSpacing:
        return propertyWrapper().spacing();
    case QStyle::PM_IndicatorWidth:
    case QStyle::PM_ExclusiveIndicatorWidth:
        return m_indicatorElement->propertyWrapper().width();
    case QStyle::PM_IndicatorHeight:
    case QStyle::PM_ExclusiveIndicatorHeight:
        return m_indicatorElement->propertyWrapper().height();
    case QStyle::PM_ButtonIconSize:
        return std::max(propertyWrapper().iconSize().width(), propertyWrapper().iconSize().height());
    default:
        break;
    }
    return std::nullopt;
}
