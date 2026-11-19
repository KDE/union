// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "ScrollBarElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

ScrollBarElement::ScrollBarElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
    , m_horizontal(false)
{
}

void ScrollBarElement::update(const QStyleOption *option)
{
    AbstractElement::update(option);
    if (const auto newOpt = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
        m_scrollBarOption = newOpt;
    }
    m_horizontal = (m_scrollBarOption && m_scrollBarOption->state.testFlag(QStyle::State_Horizontal));
    updateSubElementList();
    layout();
}

void ScrollBarElement::layout()
{
    // Background and indicator (handle) is separate
    m_elementList = prepareElements(option, widget());
    if (!m_elementList.isEmpty()) {
        m_elementProperties = queryProperties(m_elementList);
        m_layoutMap = layoutMap(option, m_subElementList);
    }
    m_indicatorElementList = prepareElements(option, widget(), {ElementString::Handle});
    if (!m_indicatorElementList.empty()) {
        m_indicatorProperties = queryProperties(m_indicatorElementList);
        m_isValid = true;
    } else {
        m_isValid = false;
        qCWarning(UNION_QTWIDGETS) << "Could not find elementlist for this element!";
    }
}

void ScrollBarElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    if (!m_isValid) {
        return;
    }

    switch (enums.ControlElement) {
    case QStyle::CE_ScrollBarSlider:
        drawIndicator(painter);
        break;
    case QStyle::CE_ScrollBarAddLine:
    case QStyle::CE_ScrollBarSubLine:
    case QStyle::CE_ScrollBarAddPage:
    case QStyle::CE_ScrollBarSubPage:
    case QStyle::CE_ScrollBarFirst:
    case QStyle::CE_ScrollBarLast:
        break;
    }

    switch (enums.ComplexControl) {
    case QStyle::CC_ScrollBar:
        drawBackground(painter);
        drawIndicator(painter);
        break;
    }
}

void ScrollBarElement::drawBackground(QPainter *painter) const
{
    UnionPainter unionPainter(painter, m_elementProperties);
    unionPainter.setRect(subControlRect(QStyle::SC_ScrollBarGroove));
    unionPainter.draw();
}

void ScrollBarElement::drawIndicator(QPainter *painter) const
{
    if (m_scrollBarOption && m_scrollBarOption->subControls & QStyle::SC_ScrollBarSlider) {
        QStyleOptionSlider subopt = *m_scrollBarOption;
        subopt.state = m_scrollBarOption->state;
        subopt.rect = visualRect(subControlRect(QStyle::SC_ScrollBarSlider)).toRect();
        if (subopt.rect.isValid()) {
            if (!(m_scrollBarOption->activeSubControls & QStyle::SC_ScrollBarSlider)) {
                subopt.state &= ~(QStyle::State_Sunken | QStyle::State_MouseOver);
            }
            UnionPainter unionPainter(painter, m_indicatorProperties);
            unionPainter.setRect(subopt.rect);
            unionPainter.draw();
            if (m_scrollBarOption->state & QStyle::State_HasFocus) {
                style()->drawPrimitive(QStyle::PE_FrameFocusRect, &subopt, painter);
            }
        }
    }
}

void ScrollBarElement::updateSubElementList()
{
    m_subElementList.clear();
    m_subElementList.append(ElementString::Handle);
}

std::optional<QSizeF> ScrollBarElement::contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    return contentsSizeFromStyle;
}

std::optional<QRectF> ScrollBarElement::subControlRect(const QStyleOption *option, QStyle::SubControl subControl) const
{
    if (m_isValid && m_scrollBarOption) {
        // Copied from Breeze
        auto rect = m_scrollBarOption->rect;
        if (widget()) {
            rect = widget()->visibleRegion().boundingRect();
        }
        if (subControl == QStyle::SC_ScrollBarSlider) {
            auto groove = style()->visualRect(m_scrollBarOption->direction, rect, subControlRect(QStyle::SC_ScrollBarGroove));

            int space(m_horizontal ? groove.width() : groove.height());
            int thickness = 0;
            QMarginsF padding;

            if (m_elementProperties->layout() && m_elementProperties->layout()->padding()) {
                padding = m_elementProperties->layout()->padding()->toMargins().toMargins();
                if (m_scrollBarOption->orientation == Qt::Horizontal) {
                    thickness = m_elementProperties->layout()->height().value_or(0);
                } else {
                    thickness = m_elementProperties->layout()->width().value_or(0);
                }
            }

            // Return early with just padding changes
            if (m_scrollBarOption->minimum == m_scrollBarOption->maximum) {
                if (m_horizontal) {
                    return style()->visualRect(m_scrollBarOption->direction, groove, groove.marginsRemoved(padding));
                } else {
                    return style()->visualRect(m_scrollBarOption->direction, groove, groove.marginsRemoved(padding));
                }
            }

            int sliderSize =
                space * qreal(m_scrollBarOption->pageStep) / (m_scrollBarOption->maximum - m_scrollBarOption->minimum + m_scrollBarOption->pageStep);
            sliderSize = std::max({sliderSize, thickness, style()->pixelMetric(QStyle::PM_ScrollBarSliderMin, m_scrollBarOption, widget())});
            sliderSize = qMin(sliderSize, space);
            space -= sliderSize;
            if (space <= 0) {
                if (m_horizontal) {
                    return style()->visualRect(m_scrollBarOption->direction, groove, groove.marginsRemoved(padding));
                } else {
                    return style()->visualRect(m_scrollBarOption->direction, groove, groove.marginsRemoved(padding));
                }
            }
            int pos = qRound(qreal(m_scrollBarOption->sliderPosition - m_scrollBarOption->minimum) / (m_scrollBarOption->maximum - m_scrollBarOption->minimum)
                             * space);
            if (m_scrollBarOption->upsideDown) {
                pos = space - pos;
            }
            if (m_horizontal) {
                const QRectF rect(groove.left() + pos, groove.top(), sliderSize, groove.height());
                return style()->visualRect(m_scrollBarOption->direction, rect, rect.marginsRemoved(padding));
            } else {
                const QRectF rect(groove.left(), groove.top() + pos, groove.width(), sliderSize);
                return style()->visualRect(m_scrollBarOption->direction, rect, rect.marginsRemoved(padding));
            }
        } else if (subControl == QStyle::SC_ScrollBarGroove) {
            return style()->visualRect(m_scrollBarOption->direction, m_scrollBarOption->rect, rect);
        }
    }
    return style()->QCommonStyle::subControlRect(QStyle::CC_ScrollBar, qstyleoption_cast<const QStyleOptionComplex *>(option), subControl, widget());
}

qreal ScrollBarElement::extent() const
{
    if (m_isValid && m_elementProperties && m_elementProperties->layout()) {
        if (m_horizontal) {
            return m_elementProperties->layout()->height().value_or(0);
        } else {
            return m_elementProperties->layout()->width().value_or(0);
        }
    }
    return 0;
}

qreal ScrollBarElement::controlThickness() const
{
    if (m_isValid && m_indicatorProperties && m_indicatorProperties->layout()) {
        QSizeF size(m_indicatorProperties->layout()->width().value_or(1), m_indicatorProperties->layout()->height().value_or(1));
        if (m_indicatorProperties->layout()->padding()) {
            size = size.shrunkBy(m_indicatorProperties->layout()->padding()->toMargins().toMargins());
        }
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

Union::IdentifierList ScrollBarElement::elementHints() const
{
    Union::IdentifierList hints;
    if (m_scrollBarOption) {
        if (m_scrollBarOption->orientation == Qt::Horizontal) {
            hints.append(u"horizontal"_s);
        } else {
            hints.append(u"vertical"_s);
        }
    }
    return hints;
}

std::optional<qreal> ScrollBarElement::pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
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

QString ScrollBarElement::fallbackElementName([[maybe_unused]] const QStyleOption *opt) const
{
    return ElementString::ScrollBar;
}
