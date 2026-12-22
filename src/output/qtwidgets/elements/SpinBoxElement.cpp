// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "SpinBoxElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static TypeMapping::Registration spinboxRegistration{[] {
    TypeMapping::registerWidgetToElement<SpinBoxElement, QAbstractSpinBox>();
    TypeMapping::registerFallbackElement<SpinBoxElement, QStyle::ComplexControl, QStyle::CC_SpinBox>();
    TypeMapping::registerFallbackElement<SpinBoxElement,
                                         QStyle::PrimitiveElement,
                                         QStyle::QStyle::PE_IndicatorSpinPlus,
                                         QStyle::PE_IndicatorSpinUp,
                                         QStyle::PE_IndicatorSpinMinus,
                                         QStyle::PE_IndicatorSpinDown>();
    TypeMapping::registerFallbackElement<SpinBoxElement,
                                         QStyle::SubControl,
                                         QStyle::SC_SpinBoxUp,
                                         QStyle::SC_SpinBoxDown,
                                         QStyle::SC_SpinBoxFrame,
                                         QStyle::SC_SpinBoxEditField>();
    TypeMapping::registerFallbackElement<SpinBoxElement, QStyle::PixelMetric, QStyle::PM_SpinBoxFrameWidth>();
    TypeMapping::registerFallbackElement<SpinBoxElement, QStyle::ContentsType, QStyle::CT_SpinBox>();
}};

SpinBoxElement::SpinBoxElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
    , m_hasButtons(true)
    , m_hasFrame(true)
    , m_usesArrows(true)
{
    setFlags(AbstractElementFlag::ContentsSizeIncludesAveragePadding);
}

void SpinBoxElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementNames::SpinBox);
    if (const auto spinboxOpt = qstyleoption_cast<const QStyleOptionSpinBox *>(option)) {
        m_hasFrame = spinboxOpt->frame;
        m_hasButtons = (spinboxOpt->buttonSymbols != QAbstractSpinBox::NoButtons);
        m_usesArrows = (spinboxOpt->buttonSymbols == QAbstractSpinBox::UpDownArrows);
        Union::IdentifierList hints;
        // Force the constrained look, as no other spinbox look will work due to QStyle expectations.
        hints.append(u"constrained"_s);
        e->setHints(hints);

        if (!m_increaseIcon) {
            m_increaseIcon = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::Increase);
            m_increaseIcon->setIcon(style()->unionIcon(properties(), m_usesArrows ? u"arrow-up-symbolic"_s : u"spinbox-increase"_s));
        }

        if (!m_decreaseIcon) {
            m_decreaseIcon = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::Decrease);
            m_decreaseIcon->setIcon(style()->unionIcon(properties(), m_usesArrows ? u"arrow-down-symbolic"_s : u"spinbox-decrease"_s));
        }

        if (m_increaseIcon->element()) {
            auto disabled = !spinboxOpt->stepEnabled.testFlag(QAbstractSpinBox::StepUpEnabled);
            m_increaseIcon->element()->setState(Union::Element::State::Disabled, disabled);
            auto hovered = spinboxOpt->activeSubControls.testFlag(QStyle::SC_SpinBoxUp);
            m_increaseIcon->element()->setState(Union::Element::State::Hovered, hovered && !disabled);
            m_increaseIcon->update(option);
        }

        if (m_decreaseIcon->element()) {
            auto disabled = !spinboxOpt->stepEnabled.testFlag(QAbstractSpinBox::StepDownEnabled);
            m_decreaseIcon->element()->setState(Union::Element::State::Disabled, disabled);
            auto hovered = spinboxOpt->activeSubControls.testFlag(QStyle::SC_SpinBoxDown);
            m_decreaseIcon->element()->setState(Union::Element::State::Hovered, hovered && !disabled);
            m_decreaseIcon->update(option);
        }
    }
    AbstractElement::update(option);
}

bool SpinBoxElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    bool handled = false;
    std::visit(overloaded{//
                          [](std::nullopt_t) { },
                          [](QStyle::ControlElement) { },
                          [&](QStyle::ComplexControl complex) {
                              switch (complex) {
                              case QStyle::CC_SpinBox:
                                  drawBackground(painter, m_hasFrame ? UnionPainter::Parts::All : UnionPainter::Parts::PanelOnly);
                                  drawChildren(option, painter);
                                  handled = true;
                                  break;
                              default:
                                  break;
                              }
                          },
                          [&](QStyle::PrimitiveElement primitive) {
                              switch (primitive) {
                              case QStyle::PE_IndicatorSpinPlus:
                              case QStyle::PE_IndicatorSpinUp:
                                  if (m_increaseIcon) {
                                      m_increaseIcon->draw(option, painter, std::nullopt);
                                      handled = true;
                                  }
                                  break;
                              case QStyle::PE_IndicatorSpinMinus:
                              case QStyle::PE_IndicatorSpinDown:
                                  if (m_decreaseIcon) {
                                      m_decreaseIcon->draw(option, painter, std::nullopt);
                                      handled = true;
                                  }
                                  break;
                              default:
                                  break;
                              }
                          }},
               what);
    return handled;
}

std::optional<QSizeF> SpinBoxElement::contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    if (contentsType != QStyle::CT_SpinBox) {
        return contentsSizeFromStyle;
    }
    auto size = contentsSizeFromStyle;
    if (m_hasButtons) {
        auto topButton = subControlRect(option, QStyle::SC_SpinBoxUp).value_or(QRectF()).size();
        auto bottomButton = subControlRect(option, QStyle::SC_SpinBoxDown).value_or(QRectF()).size();
        const auto buttonWidth = std::max(topButton.width(), bottomButton.width());
        size.rwidth() += buttonWidth + propertyWrapper().spacing();
    }
    size.rwidth() += propertyWrapper().padding().left() + propertyWrapper().padding().right() + propertyWrapper().averageBorderSize();
    return size;
}

std::optional<QRectF> SpinBoxElement::subControlRect([[maybe_unused]] const QStyleOption *option, QStyle::SubControl subControl) const
{
    switch (subControl) {
    case QStyle::SC_SpinBoxUp:
        if (m_hasButtons) {
            return m_increaseIcon->rect();
        } else {
            return QRectF();
        }
    case QStyle::SC_SpinBoxDown:
        if (m_hasButtons) {
            return m_decreaseIcon->rect();
        } else {
            return QRectF();
        }
    case QStyle::SC_SpinBoxFrame:
        return rect();
    case QStyle::SC_SpinBoxEditField: {
        auto r = rect();
        if (m_hasButtons) {
            r.setWidth(r.width() - std::max(m_increaseIcon->rect().width(), m_decreaseIcon->rect().width()));
        }
        return r;
    }
    default:
        return std::nullopt;
    }
}

std::optional<qreal> SpinBoxElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_SpinBoxFrameWidth:
        return propertyWrapper().averageBorderSize();
    default:
        break;
    }
    return std::nullopt;
}
