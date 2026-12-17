// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "ScrollBarElement.h"

#include <QScrollBar>

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration scrollbarRegistration{[] {
    TypeMapping::registerWidgetToElement<ScrollBarElement, QScrollBar>();
    TypeMapping::registerFallbackElement<ScrollBarElement, QStyle::ControlElement, QStyle::CE_ScrollBarSlider>();
    TypeMapping::registerFallbackElement<ScrollBarElement, QStyle::ComplexControl, QStyle::CC_ScrollBar>();
    TypeMapping::registerFallbackElement<ScrollBarElement, QStyle::SubControl, QStyle::SC_ScrollBarSlider>();
    TypeMapping::registerFallbackElement<ScrollBarElement, QStyle::PixelMetric, QStyle::PM_ScrollBarExtent, QStyle::PM_ScrollBarSliderMin>();
    TypeMapping::registerFallbackElement<ScrollBarElement, QStyle::ContentsType, QStyle::CT_ScrollBar>();
}};

ScrollBarElement::ScrollBarElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
    , m_horizontal(false)
{
}

void ScrollBarElement::update(const QStyleOption *option)
{
    auto el = ensureElement();
    el->setType(ElementNames::ScrollBar);
    if (!m_handle) {
        m_handle = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::Handle);
    }

    if (const auto scrollBarOption = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
        m_horizontal = (scrollBarOption->state.testFlag(QStyle::State_Horizontal));
    }

    Union::IdentifierList hints;
    if (m_horizontal) {
        hints.append(u"horizontal"_s);
    } else {
        hints.append(u"vertical"_s);
    }
    el->setHints(hints);

    AbstractElement::update(option);
    m_handle->setRect(subControlRect(option, QStyle::SC_ScrollBarSlider).value_or(rect()));
    m_handle->element()->setStates(states(option));
    m_handle->update(option);
}

bool ScrollBarElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    bool handled = false;
    std::visit(overloaded{//
                          [](std::nullopt_t) { },
                          [&](QStyle::ControlElement ce) {
                              switch (ce) {
                              case QStyle::CE_ScrollBarSlider:
                                  drawIndicator(option, painter);
                                  handled = true;
                                  break;
                                  // We do not want to draw these buttons, as they do not exist in QtQuick yet
                              case QStyle::CE_ScrollBarAddLine:
                              case QStyle::CE_ScrollBarSubLine:
                              case QStyle::CE_ScrollBarAddPage:
                              case QStyle::CE_ScrollBarSubPage:
                              case QStyle::CE_ScrollBarFirst:
                              case QStyle::CE_ScrollBarLast:
                                  break;
                              default:
                                  break;
                              }
                          },
                          [&](QStyle::ComplexControl cc) {
                              if (cc == QStyle::CC_ScrollBar) {
                                  drawBackground(painter);
                                  drawIndicator(option, painter);
                                  handled = true;
                              }
                          },
                          [](QStyle::PrimitiveElement) { }},
               what);
    return handled;
}

void ScrollBarElement::drawIndicator(const QStyleOption *option, QPainter *painter) const
{
    if (const auto scrollBarOption = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
        if (scrollBarOption->subControls & QStyle::SC_ScrollBarSlider) {
            m_handle->draw(scrollBarOption, painter, std::nullopt);
        }
    }
}

std::optional<QSizeF> ScrollBarElement::contentsSize([[maybe_unused]] const QStyleOption *option,
                                                     QSizeF contentsSizeFromStyle,
                                                     [[maybe_unused]] QStyle::ContentsType contentsType) const
{
    return contentsSizeFromStyle;
}

std::optional<QRectF> ScrollBarElement::subControlRect(const QStyleOption *option, QStyle::SubControl subControl) const
{
    if (const auto scrollBarOption = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
        // Copied from Breeze
        auto baseRect = scrollBarOption->rect;
        if (widget()) {
            baseRect = widget()->visibleRegion().boundingRect();
        }
        if (subControl == QStyle::SC_ScrollBarSlider) {
            auto groove =
                style()->visualRect(scrollBarOption->direction, baseRect, subControlRect(scrollBarOption, QStyle::SC_ScrollBarGroove).value_or(rect()));

            int space(m_horizontal ? groove.width() : groove.height());
            int thickness = extent();
            QMarginsF padding = propertyWrapper().padding();
            // Return early with just padding changes
            if (scrollBarOption->minimum == scrollBarOption->maximum) {
                if (m_horizontal) {
                    return style()->visualRect(scrollBarOption->direction, groove, groove.marginsRemoved(padding));
                } else {
                    return style()->visualRect(scrollBarOption->direction, groove, groove.marginsRemoved(padding));
                }
            }

            int sliderSize = space * qreal(scrollBarOption->pageStep) / (scrollBarOption->maximum - scrollBarOption->minimum + scrollBarOption->pageStep);
            int min = minimumSize();
            sliderSize = std::max({sliderSize, thickness, min});
            sliderSize = qMin(sliderSize, space);
            space -= sliderSize;
            if (space <= 0) {
                if (m_horizontal) {
                    return style()->visualRect(scrollBarOption->direction, groove, groove.marginsRemoved(padding));
                } else {
                    return style()->visualRect(scrollBarOption->direction, groove, groove.marginsRemoved(padding));
                }
            }
            int pos = qRound(qreal(scrollBarOption->sliderPosition - scrollBarOption->minimum) / (scrollBarOption->maximum - scrollBarOption->minimum) * space);
            if (scrollBarOption->upsideDown) {
                pos = space - pos;
            }
            if (m_horizontal) {
                const QRectF rect(groove.left() + pos, groove.top(), sliderSize, groove.height());
                return style()->visualRect(scrollBarOption->direction, rect, rect.marginsRemoved(padding));
            } else {
                const QRectF rect(groove.left(), groove.top() + pos, groove.width(), sliderSize);
                return style()->visualRect(scrollBarOption->direction, rect, rect.marginsRemoved(padding));
            }
        } else if (subControl == QStyle::SC_ScrollBarGroove) {
            return style()->visualRect(scrollBarOption->direction, scrollBarOption->rect, baseRect);
        }
    }
    return style()->QCommonStyle::subControlRect(QStyle::CC_ScrollBar, qstyleoption_cast<const QStyleOptionComplex *>(option), subControl, widget());
}

qreal ScrollBarElement::extent() const
{
    if (m_horizontal) {
        return propertyWrapper().width();
    } else {
        return propertyWrapper().height();
    }
}

qreal ScrollBarElement::controlThickness() const
{
    if (m_handle) {
        QSizeF size = m_handle->propertyWrapper().size();
        size = size.shrunkBy(m_handle->propertyWrapper().margins());
        if (m_horizontal) {
            return size.height();
        } else {
            return size.width();
        }
    }
    return 0;
}

qreal ScrollBarElement::minimumSize() const
{
    return extent() * 2;
}

std::optional<qreal> ScrollBarElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_ScrollBarExtent:
        return extent();
    case QStyle::PM_SliderControlThickness:
        return controlThickness();
    case QStyle::PM_ScrollBarSliderMin:
        return minimumSize();
    default:
        break;
    }
    return std::nullopt;
}

std::optional<int> Union::Widgets::ScrollBarElement::styleHint([[maybe_unused]] const QStyleOption *option, QStyle::StyleHint styleHint) const
{
    switch (styleHint) {
    case QStyle::SH_ScrollBar_Transient:
        return false;
    case QStyle::SH_ScrollBar_ContextMenu:
        return true;
    default:
        break;
    }

    return std::nullopt;
}
