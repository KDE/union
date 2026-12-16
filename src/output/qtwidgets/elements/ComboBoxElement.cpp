// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "ComboBoxElement.h"

#include <QComboBox>

#include "IconSubElement.h"
#include "IndicatorSubElement.h"
#include "TextSubElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration comboBoxRegistration{[] {
    TypeMapping::registerWidgetToElement<ComboBoxElement, QComboBox>();
    TypeMapping::registerFallbackElement<ComboBoxElement, QStyle::ComplexControl, QStyle::CC_ComboBox>();
    TypeMapping::registerFallbackElement<ComboBoxElement, QStyle::ControlElement, QStyle::CE_ComboBoxLabel>();
    TypeMapping::registerFallbackElement<ComboBoxElement, QStyle::PixelMetric, QStyle::PM_ComboBoxFrameWidth>();
    TypeMapping::registerFallbackElement<ComboBoxElement,
                                         QStyle::SubControl,
                                         QStyle::SC_ComboBoxFrame,
                                         QStyle::SC_ComboBoxListBoxPopup,
                                         QStyle::SC_ComboBoxArrow,
                                         QStyle::SC_ComboBoxEditField>();
    TypeMapping::registerFallbackElement<ComboBoxElement, QStyle::ContentsType, QStyle::CT_ComboBox>();
}};

ComboBoxElement::ComboBoxElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void ComboBoxElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementNames::ComboBox);

    if (!m_indicatorElement) {
        m_indicatorElement = emplaceChildElement<IndicatorSubElement>(style(), widget());
    }

    if (const auto comboOption = qstyleoption_cast<const QStyleOptionComboBox *>(option)) {
        m_editable = comboOption->editable;
        e->setHint(u"editable"_s, m_editable);
        m_hasFrame = comboOption->frame;
        e->setHint(u"flat"_s, !m_hasFrame);

        withFirstChild<TextSubElement>(!comboOption->currentText.isEmpty(), [&](auto element) {
            element->setText(comboOption->currentText);
        });

        if (!m_iconElement) {
            m_iconElement = emplaceChildElement<IconSubElement>(style(), widget());
        }
        m_iconElement->setIcon(comboOption->currentIcon);
        if (!comboOption->iconSize.isNull()) {
            m_iconElement->setSize(comboOption->iconSize);
        }
        m_iconElement->setVisible(!comboOption->currentIcon.isNull());
    }

    if (widget()) {
        // Adding shadows to editable widgets seems to cause issues with the painter
        if (!m_editable) {
            if (!widget()->graphicsEffect()) {
                widget()->setGraphicsEffect(new UnionGraphicsEffect(widget()));
            }
        } else if (qobject_cast<UnionGraphicsEffect *>(widget()->graphicsEffect())) {
            widget()->setGraphicsEffect(nullptr);
        }
    }

    AbstractElement::update(option);
}

bool ComboBoxElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    /* clang-format off */
    bool handled = false;
    std::visit(overloaded {
        [](std::nullopt_t) { },
        [](QStyle::PrimitiveElement) { },
        [&](QStyle::ControlElement controlElement) {
            switch (controlElement) {
            case QStyle::CE_ComboBoxLabel:
                drawChildren<IconSubElement>(option, painter);
                if (!m_editable){
                    drawChildren<TextSubElement>(option, painter);
                }
                handled = true;
                break;
            default:
                break;
            }
        },
        [&](QStyle::ComplexControl complexControl) {
            switch (complexControl) {
            case QStyle::CC_ComboBox:
                if (m_hasFrame) {
                    drawBackground(painter);
                } else {
                    drawBackground(painter, UnionPainter::Parts::PanelOnly);
                }
                // We don't draw text here, as its drawn by the ComboBoxLabel in QComboBox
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

std::optional<QSizeF>
ComboBoxElement::contentsSize([[maybe_unused]] const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    if (contentsType != QStyle::CT_ComboBox) {
        return std::nullopt;
    }

    // Follow the contents width
    auto size = propertyWrapper().adjustSize(contentsSizeFromStyle, false);
    size.rwidth() += propertyWrapper().spacing() + m_indicatorElement->rect().width();
    return size;
}

std::optional<QRectF> ComboBoxElement::subControlRect([[maybe_unused]] const QStyleOption *option, QStyle::SubControl subControl) const
{
    switch (subControl) {
    case QStyle::SC_ComboBoxFrame:
        return UnionStyle::visualRect(direction(), rect(), propertyWrapper().backgroundRectangle(rect()));
    case QStyle::SC_ComboBoxListBoxPopup:
        return rect();
    case QStyle::SC_ComboBoxArrow: {
        if (m_indicatorElement) {
            auto r = m_indicatorElement->rect();
            return UnionStyle::visualRect(direction(), rect(), r);
        }
        break;
    }
    case QStyle::SC_ComboBoxEditField: {
        QRectF textRect = rect();
        // Ensure we use same height as baserect
        textRect.setTop(rect().top());
        textRect.setBottom(rect().bottom());
        if (m_indicatorElement) {
            if (m_indicatorElement->rect().intersects(textRect)) {
                textRect.setWidth(textRect.width() - m_indicatorElement->rect().width() - propertyWrapper().spacing());
            }
        }
        return UnionStyle::visualRect(direction(), rect(), textRect);
    }
    default:
        break;
    }

    return std::nullopt;
}

std::optional<qreal> ComboBoxElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_DefaultFrameWidth:
    case QStyle::PM_ComboBoxFrameWidth:
        return propertyWrapper().averageBorderSize();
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

Union::Element::States Union::Widgets::ComboBoxElement::states(const QStyleOption *option) const
{
    auto states = AbstractElement::states(option);
    // Do not use checked state for pressed comboboxes, use pressed instead.
    states.setFlag(Union::Element::State::Checked, false);
    states.setFlag(Union::Element::State::Pressed, option->state.testFlag(QStyle::State_On));
    return states;
}
