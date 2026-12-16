
// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "CheckableElement.h"

#include <QCheckBox>
#include <QRadioButton>

#include "IconSubElement.h"
#include "IndicatorSubElement.h"
#include "TextSubElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

CheckableElement::CheckableElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

bool CheckableElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    /* clang-format off */
    bool handled = false;
    std::visit(overloaded {
        [](std::nullopt_t) { },
        [](QStyle::ComplexControl) { },
        [&](QStyle::ControlElement controlElement) {
            switch (controlElement) {
            case QStyle::CE_CheckBox:
            case QStyle::CE_RadioButton:
                drawBackground(painter);
                drawChildren(option, painter, std::nullopt);
                handled = true;
                break;
            case QStyle::CE_CheckBoxLabel:
            case QStyle::CE_RadioButtonLabel:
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
            case QStyle::PE_IndicatorRadioButton:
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

std::optional<QSizeF> CheckableElement::contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    if (contentsType != QStyle::CT_CheckBox && contentsType != QStyle::CT_RadioButton) {
        return std::nullopt;
    }

    auto size = AbstractElement::contentsSize(option, contentsSizeFromStyle, contentsType).value_or(QSizeF{});
    // Ensure indicator size is taken into account with the label
    size.rwidth() += propertyWrapper().spacing() + m_indicatorElement->rect().width();
    return size;
}

std::optional<QRectF> CheckableElement::subElementRect([[maybe_unused]] const QStyleOption *option, QStyle::SubElement element) const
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

std::optional<qreal> CheckableElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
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
    case QStyle::PM_SmallIconSize:
        if (m_iconElement) {
            return m_iconElement->propertyWrapper().maximumDimension();
        }
        break;
    default:
        break;
    }
    return std::nullopt;
}
