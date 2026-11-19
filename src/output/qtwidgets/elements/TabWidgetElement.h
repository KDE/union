// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "AbstractElement.h"

#include "TabElement.h"

namespace Union
{
namespace Widgets
{

class TabWidgetElement : public AbstractElement
{
    Q_OBJECT

public:
    TabWidgetElement(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;
    bool draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;
    std::optional<QRectF> subElementRect(const QStyleOption *option, QStyle::SubElement element) const override;
    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;

private:
    TabElement::Direction m_tabDirection = TabElement::Direction::Top;
    // QTabBar::Shape m_shape;
    // bool m_isVertical;
    QSizeF m_tabBarSize;
    QSizeF m_leftCornerSize;
    QSizeF m_rightCornerSize;
};

}
}
