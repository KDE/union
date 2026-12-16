// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "SliderElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static TypeMapping::Registration sliderRegistration{[] {
    TypeMapping::registerWidgetToElement<SliderElement, QAbstractSlider>();
    TypeMapping::registerFallbackElement<SliderElement, QStyle::ComplexControl, QStyle::CC_Slider>();
    TypeMapping::registerFallbackElement<SliderElement, QStyle::SubControl, QStyle::SC_SliderTickmarks, QStyle::SC_SliderGroove, QStyle::SC_SliderHandle>();
    TypeMapping::
        registerFallbackElement<SliderElement, QStyle::PixelMetric, QStyle::PM_SliderLength, QStyle::PM_SliderThickness, QStyle::PM_SliderControlThickness>();
    TypeMapping::registerFallbackElement<SliderElement, QStyle::ContentsType, QStyle::CT_Slider>();
}};

SliderElement::SliderElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
    , m_isHorizontal(false)
    , m_isInverted(false)
    , m_isReverse(false)
{
}

void SliderElement::update(const QStyleOption *option)
{
    auto el = ensureElement();
    el->setType(ElementNames::Slider);
    const auto sliderOption = qstyleoption_cast<const QStyleOptionSlider *>(option);
    if (sliderOption) {
        m_isHorizontal = sliderOption->state.testFlag(QStyle::State_Horizontal);
        m_isInverted = sliderOption->upsideDown;
        m_isReverse = m_isHorizontal && sliderOption->direction == Qt::RightToLeft;
        Union::IdentifierList hints;
        if (m_isHorizontal) {
            hints.append(u"horizontal"_s);
        } else {
            hints.append(u"vertical"_s);
        }
        el->setHints(hints);

        if (m_isInverted) {
            m_isReverse = !m_isReverse;
        }

        if (!m_handle) {
            m_handle = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::Handle);
        }

        if (!m_tickmark) {
            m_tickmark = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::TickMark);
        }

        if (!m_highlightedTickmark) {
            m_highlightedTickmark = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::TickMark);
        }

        if (!m_fill) {
            m_fill = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::Filled);
        }
    };
    AbstractElement::update(option);

    // Update positions and sizes for all elements
    setRect(subControlRect(option, QStyle::SC_SliderGroove).value_or(rect()));

    if (m_fill && sliderOption) {
        const auto grooveRect = rect();
        const qreal p = sliderOption->sliderValue;
        const qreal min = sliderOption->minimum;
        const qreal max = sliderOption->maximum;
        const qreal percentage = (p - min) / (max - min);

        auto progress = grooveRect;

        if (m_isHorizontal) {
            const qreal progressWidth = percentage * grooveRect.width();
            if (m_isReverse) {
                progress.setLeft(grooveRect.right() - progressWidth);
            } else {
                progress.setWidth(progressWidth);
            }
        } else {
            const qreal progressHeight = percentage * grooveRect.height();
            if (m_isReverse) {
                progress.setTop(grooveRect.bottom() - progressHeight);
            } else {
                progress.setHeight(progressHeight);
            }
        }
        m_fill->setRect(progress);
    }

    if (m_handle) {
        m_handle->setRect(subControlRect(option, QStyle::SC_SliderHandle).value_or(QRectF()));
    }
}

bool SliderElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    bool handled = false;
    std::visit(overloaded{//
                          [](std::nullopt_t) { },
                          [](QStyle::ControlElement) { },
                          [&](QStyle::ComplexControl cc) {
                              if (cc == QStyle::CC_Slider) {
                                  if (const auto sliderOption = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
                                      if (m_tickmark && sliderOption->subControls & QStyle::SC_SliderTickmarks) {
                                          drawTickmarks(sliderOption, painter);
                                      }
                                      if (sliderOption->subControls & QStyle::SC_SliderGroove) {
                                          drawBackground(painter);
                                          m_fill->draw(sliderOption, painter, std::nullopt);
                                      }
                                      if (sliderOption->subControls & QStyle::SC_SliderHandle) {
                                          m_handle->draw(sliderOption, painter, std::nullopt);
                                      }
                                      handled = true;
                                  }
                              }
                          },
                          [](QStyle::PrimitiveElement) { }},
               what);
    return handled;
}

void SliderElement::drawTickmarks(const QStyleOptionSlider *sliderOption, QPainter *painter) const
{
    // Tickmark drawing is copied from breeze
    const auto &rect(sliderOption->rect);
    const int available(style()->pixelMetric(QStyle::PM_SliderSpaceAvailable, sliderOption, widget()));
    int interval = sliderOption->tickInterval;
    if (interval < 1) {
        interval = sliderOption->pageStep;
    }
    if (interval >= 1) {
        // Offset the tickmarks to the center of the handle
        const int handleOffset(pixelMetric(sliderOption, QStyle::PM_SliderLength).value_or(2) / 2);
        int current(sliderOption->minimum);

        // store tick lines
        QList<QRectF> ticks = tickLines(sliderOption);
        // colors
        const auto reverse(sliderOption->direction == Qt::RightToLeft);
        while (current <= sliderOption->maximum) {
            // calculate positions and draw lines
            const int position(style()->sliderPositionFromValue(sliderOption->minimum, sliderOption->maximum, current, available, m_isInverted) + handleOffset);
            for (const auto &tickLine : std::as_const(ticks)) {
                QRectF translatedRect;
                if (m_isHorizontal) {
                    translatedRect = tickLine.translated(reverse ? (rect.width() - position) : position, 0);
                } else {
                    translatedRect = tickLine.translated(0, position);
                }
                if (current <= sliderOption->sliderPosition) {
                    m_highlightedTickmark->element()->setState(Union::Element::State::Highlighted, true);
                    m_highlightedTickmark->setRect(translatedRect);
                    m_highlightedTickmark->draw(sliderOption, painter, std::nullopt);
                } else {
                    m_tickmark->element()->setState(Union::Element::State::Highlighted, false);
                    m_tickmark->setRect(translatedRect);
                    m_tickmark->draw(sliderOption, painter, std::nullopt);
                }
            }
            // go to next position
            current += interval;
        }
    }
}

std::optional<QSizeF> SliderElement::contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    if (const auto sliderOption = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
        // store tick position and orientation
        const QSlider::TickPosition tickPosition(sliderOption->tickPosition);
        const bool horizontal(sliderOption->orientation == Qt::Horizontal);
        const auto tick = tickMarkSize();

        // do nothing if no ticks are requested
        if (tickPosition == QSlider::NoTicks) {
            return AbstractElement::contentsSize(option, contentsSizeFromStyle, contentsType);
        }

        QSizeF size(contentsSizeFromStyle);
        if (horizontal) {
            if (tickPosition & QSlider::TicksAbove) {
                size.rheight() += tick.height();
            }
            if (tickPosition & QSlider::TicksBelow) {
                size.rheight() += tick.height();
            }
        } else {
            if (tickPosition & QSlider::TicksAbove) {
                size.rwidth() += tick.width();
            }
            if (tickPosition & QSlider::TicksBelow) {
                size.rwidth() += tick.width();
            }
        }
        return AbstractElement::contentsSize(option, size, contentsType);
    }

    return AbstractElement::contentsSize(option, contentsSizeFromStyle, contentsType);
}

std::optional<QRectF> SliderElement::subControlRect(const QStyleOption *option, QStyle::SubControl subControl) const
{
    if (const auto sliderOption = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
        if (subControl == QStyle::SC_SliderGroove) {
            int grooveHeight = propertyWrapper().height();
            int grooveWidth = propertyWrapper().width();
            int frameWidth = propertyWrapper().averageBorderSize();

            QRectF grooveRect = rect().adjusted(frameWidth, frameWidth, -frameWidth, -frameWidth);

            // centering
            if (m_isHorizontal) {
                grooveRect = centerRect(rect(), grooveRect.width(), grooveHeight);
            } else {
                grooveRect = centerRect(rect(), grooveWidth, grooveRect.height());
            }
            return style()->visualRect(sliderOption->direction, rect(), grooveRect);
        }
        if (subControl == QStyle::SC_SliderHandle) {
            int handleHeight = m_handle->propertyWrapper().height();
            int handleWidth = m_handle->propertyWrapper().width();

            QRectF handleRect(centerRect(rect(), handleWidth, handleHeight));
            const int sliderPos = style()->sliderPositionFromValue(sliderOption->minimum,
                                                                   sliderOption->maximum,
                                                                   sliderOption->sliderPosition,
                                                                   (m_isHorizontal ? (rect().width() - handleWidth) : (rect().height() - handleHeight)),
                                                                   sliderOption->upsideDown);
            if (m_isHorizontal) {
                handleRect.moveLeft(rect().x() + sliderPos);
            } else {
                handleRect.moveTop(rect().y() + sliderPos);
            }
            return style()->visualRect(sliderOption->direction, rect(), handleRect);
        }
    }
    return style()->QCommonStyle::subControlRect(QStyle::CC_Slider, qstyleoption_cast<const QStyleOptionComplex *>(option), subControl, widget());
}

QList<QRectF> SliderElement::tickLines(const QStyleOption *option) const
{
    QList<QRectF> tickLines;
    if (const auto sliderOption = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
        auto rect(sliderOption->rect);
        const auto grooveRect(subControlRect(option, QStyle::SC_SliderGroove).value_or(QRectF()));
        const int tickPosition(sliderOption->tickPosition);
        int interval = sliderOption->tickInterval;
        if (interval < 1) {
            interval = sliderOption->pageStep;
        }
        if (interval >= 1) {
            const auto tickSize = tickMarkSize();
            const QMarginsF tickMargins = m_tickmark->propertyWrapper().margins();

            const auto tickLeft = grooveRect.center().x() - tickSize.width() / 2;
            const auto tickTop = grooveRect.center().y() - tickSize.height() / 2;

            if (m_isHorizontal) {
                if (tickPosition & QSlider::TicksAbove) {
                    tickLines.append(QRectF(rect.left(), tickTop - tickMargins.bottom(), tickSize.width(), tickSize.height()));
                }
                if (tickPosition & QSlider::TicksBelow) {
                    tickLines.append(QRectF(rect.left(), tickTop + tickMargins.top(), tickSize.width(), tickSize.height()));
                }
            } else {
                if (tickPosition & QSlider::TicksAbove) {
                    tickLines.append(QRectF(tickLeft - tickMargins.right(), rect.top(), tickSize.width(), tickSize.height()));
                }
                if (tickPosition & QSlider::TicksBelow) {
                    tickLines.append(QRectF(tickLeft + tickMargins.left(), rect.top(), tickSize.width(), tickSize.height()));
                }
            }
        }
    }
    return tickLines;
}

qreal SliderElement::controlThickness() const
{
    if (m_handle) {
        QSizeF controlSize = m_handle->propertyWrapper().size();
        QMarginsF padding = m_handle->propertyWrapper().padding();
        controlSize = controlSize.shrunkBy(padding);
        if (m_isHorizontal) {
            return controlSize.height();
        } else {
            return controlSize.width();
        }
    }
    return 0;
}

std::optional<qreal> SliderElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_SliderLength:
    case QStyle::PM_SliderThickness:
    case QStyle::PM_SliderControlThickness:
        return controlThickness();
    default:
        break;
    }
    return std::nullopt;
}

QSizeF SliderElement::tickMarkSize() const
{
    if (m_tickmark) {
        return m_tickmark->propertyWrapper().size();
    }
    return QSizeF();
}
