// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "SpinBoxElement.h"
#include "IconSubElement.h"
#include "TextSubElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static OptionToElementRegistration<SpinBoxElement, QStyleOption::SO_SpinBox> spinboxOptionRegistration;
static WidgetToElementRegistration<SpinBoxElement, QAbstractSpinBox> spinboxWidgetRegistration;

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
    e->setType(ElementString::SpinBox);
    if (const auto spinboxOpt = qstyleoption_cast<const QStyleOptionSpinBox *>(option)) {
        m_hasFrame = spinboxOpt->frame;
        m_hasButtons = (spinboxOpt->buttonSymbols != QAbstractSpinBox::NoButtons);
        m_usesArrows = (spinboxOpt->buttonSymbols == QAbstractSpinBox::UpDownArrows);
        Union::IdentifierList hints;
        // Force the constrained look, as no other spinbox look will work due to QStyle expectations.
        hints.append(u"constrained"_s);
        e->setHints(hints);

        if (const auto spinboxwidget = qobject_cast<const QAbstractSpinBox *>(widget())) {
            withFirstChild<TextSubElement>(!spinboxwidget->text().isEmpty(), [&](auto element) {
                element->setText(spinboxwidget->text());
            });
        }

        if (!m_increaseIcon) {
            m_increaseIcon = emplaceChildElement<IndicatorSubElement>(style(), widget());
            m_increaseIcon->setIcon(style()->unionIcon(properties(), m_usesArrows ? u"arrow-up-symbolic"_s : u"spinbox-increase"_s));
        }
        if (!m_decreaseIcon) {
            m_decreaseIcon = emplaceChildElement<IndicatorSubElement>(style(), widget());
            m_decreaseIcon->setIcon(style()->unionIcon(properties(), m_usesArrows ? u"arrow-down-symbolic"_s : u"spinbox-decrease"_s));
        }
    }
    AbstractElement::update(option);

    if (m_increaseIcon) {
        m_increaseIcon->element()->setHint(u"increase"_s);
    }
    if (m_decreaseIcon) {
        m_decreaseIcon->element()->setHint(u"decrease"_s);
    }
}

void SpinBoxElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    std::visit(overloaded{//
                          [](std::nullopt_t) { },
                          [](QStyle::ControlElement) { },
                          [&](QStyle::ComplexControl complex) {
                              switch (complex) {
                              case QStyle::CC_SpinBox:
                                  drawBackground(painter, m_hasFrame ? UnionPainter::Parts::All : UnionPainter::Parts::PanelOnly);
                                  drawChildren(option, painter);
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
                                  }
                                  break;
                              case QStyle::PE_IndicatorSpinMinus:
                              case QStyle::PE_IndicatorSpinDown:
                                  if (m_decreaseIcon) {
                                      m_decreaseIcon->draw(option, painter, std::nullopt);
                                  }
                                  break;
                              default:
                                  break;
                              }
                          }},
               what);
}

std::optional<QRectF> SpinBoxElement::subControlRect(const QStyleOption *option, QStyle::SubControl subControl) const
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
    default:
        return style()->QCommonStyle::subControlRect(QStyle::CC_SpinBox, qstyleoption_cast<const QStyleOptionSpinBox *>(option), subControl, widget());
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
