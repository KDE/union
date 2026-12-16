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
    TypeMapping::registerWidgetToElement<CheckBoxElement, QCheckBox>();
    TypeMapping::registerFallbackElement<CheckBoxElement, QStyle::ControlElement, QStyle::CE_CheckBox, QStyle::CE_CheckBoxLabel>();
    TypeMapping::registerFallbackElement<CheckBoxElement, QStyle::PrimitiveElement, QStyle::PE_IndicatorCheckBox>();
    TypeMapping::registerFallbackElement<CheckBoxElement,
                                         QStyle::SubElement,
                                         QStyle::SE_CheckBoxClickRect,
                                         QStyle::SE_CheckBoxFocusRect,
                                         QStyle::SE_CheckBoxContents,
                                         QStyle::SE_CheckBoxIndicator>();
    TypeMapping::
        registerFallbackElement<CheckBoxElement, QStyle::PixelMetric, QStyle::PM_CheckBoxLabelSpacing, QStyle::PM_IndicatorWidth, QStyle::PM_IndicatorHeight>();
    TypeMapping::registerFallbackElement<CheckBoxElement, QStyle::ContentsType, QStyle::CT_CheckBox>();
}};

CheckBoxElement::CheckBoxElement(const UnionStyle *style, QWidget *widget)
    : CheckableElement(style, widget)
{
}

void CheckBoxElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementNames::CheckBox);

    if (!m_indicatorElement) {
        m_indicatorElement = emplaceChildElement<IndicatorSubElement>(style(), widget());
    }

    if (!m_iconElement) {
        m_iconElement = emplaceChildElement<IconSubElement>(style(), widget());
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

        m_iconElement->setIcon(buttonOption->icon);
        m_iconElement->setSize(buttonOption->iconSize);
        m_iconElement->setVisible(!buttonOption->icon.isNull());
    }

    AbstractElement::update(option);
}
