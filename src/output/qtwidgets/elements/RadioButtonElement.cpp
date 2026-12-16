// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "RadioButtonElement.h"

#include <QCheckBox>
#include <QRadioButton>

#include "IconSubElement.h"
#include "IndicatorSubElement.h"
#include "TextSubElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration radioButtonRegistration{[] {
    TypeMapping::registerWidgetToElement<RadioButtonElement, QRadioButton>();
    TypeMapping::registerFallbackElement<RadioButtonElement,
                                         QStyle::ControlElement,
                                         QStyle::CE_RadioButton,

                                         QStyle::CE_RadioButtonLabel>();
    TypeMapping::registerFallbackElement<RadioButtonElement, QStyle::PrimitiveElement, QStyle::PE_IndicatorRadioButton>();
    TypeMapping::registerFallbackElement<RadioButtonElement,
                                         QStyle::SubElement,
                                         QStyle::SE_RadioButtonClickRect,
                                         QStyle::SE_RadioButtonFocusRect,
                                         QStyle::SE_RadioButtonContents,
                                         QStyle::SE_RadioButtonIndicator>();
    TypeMapping::registerFallbackElement<RadioButtonElement,
                                         QStyle::PixelMetric,
                                         QStyle::PM_RadioButtonLabelSpacing,
                                         QStyle::PM_ExclusiveIndicatorWidth,
                                         QStyle::PM_ExclusiveIndicatorHeight>();
    TypeMapping::registerFallbackElement<RadioButtonElement, QStyle::ContentsType, QStyle::CT_RadioButton>();
}};

RadioButtonElement::RadioButtonElement(const UnionStyle *style, QWidget *widget)
    : CheckableElement(style, widget)
{
}

void RadioButtonElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementNames::RadioButton);

    if (!m_indicatorElement) {
        m_indicatorElement = emplaceChildElement<IndicatorSubElement>(style(), widget());
    }

    if (!m_iconElement) {
        m_iconElement = emplaceChildElement<IconSubElement>(style(), widget());
    }

    if (auto buttonOption = qstyleoption_cast<const QStyleOptionButton *>(option); buttonOption) {
        e->setHint(u"with-icon"_s, !buttonOption->icon.isNull());

        withFirstChild<TextSubElement>(!buttonOption->text.isEmpty(), [&](auto element) {
            element->setText(buttonOption->text);
        });

        m_iconElement->setIcon(buttonOption->icon);
        m_iconElement->setSize(buttonOption->iconSize);
        m_iconElement->setVisible(!buttonOption->icon.isNull());
    }

    AbstractElement::update(option);
}
