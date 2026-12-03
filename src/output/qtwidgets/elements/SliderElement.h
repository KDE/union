// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "AbstractElement.h"
#include "IndicatorSubElement.h"

namespace Union
{
namespace Widgets
{

class SliderElement : public AbstractElement
{
    Q_OBJECT

public:
    SliderElement(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;
    void draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;

    std::optional<QRectF> subControlRect(const QStyleOption *option, QStyle::SubControl subControl) const override;
    std::optional<QSizeF> contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const override;
    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;

private:
    bool m_isHorizontal;
    bool m_isInverted;
    bool m_isReverse;
    QList<QRectF> tickLines(const QStyleOption *option) const;
    qreal controlThickness() const;
    QSizeF tickMarkSize() const;
    void drawTickmarks(const QStyleOptionSlider *sliderOption, QPainter *painter) const;

    std::shared_ptr<IndicatorSubElement> m_groove;
    std::shared_ptr<IndicatorSubElement> m_handle;
    std::shared_ptr<IndicatorSubElement> m_tickmark;
    std::shared_ptr<IndicatorSubElement> m_highlightedTickmark;
    std::shared_ptr<IndicatorSubElement> m_fill;
};
}
}
