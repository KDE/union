// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include <QTabBar>

#include "AbstractElement.h"

namespace Union
{
namespace Widgets
{
class IconSubElement;
class IndicatorSubElement;

class TabElement : public AbstractElement
{
    Q_OBJECT

public:
    enum class Direction {
        Top,
        Bottom,
        Left,
        Right
    };
    Q_ENUM(Direction);

    TabElement(const UnionStyle *style, QWidget *widget);

    void setImmutable(bool immutable);
    void setDirection(Direction direction);

    void update(const QStyleOption *option) override;
    bool draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;

    std::optional<QRectF> subElementRect(const QStyleOption *option, QStyle::SubElement element) const override;
    std::optional<QSizeF> contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const override;
    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;
    std::optional<QIcon> standardPixmap(const QStyleOption *option, QStyle::StandardPixmap pixmap) const override;

    static inline Direction shapeToDirection(QTabBar::Shape shape)
    {
        switch (shape) {
        case QTabBar::RoundedNorth:
        case QTabBar::TriangularNorth:
            return Direction::Top;
        case QTabBar::RoundedSouth:
        case QTabBar::TriangularSouth:
            return Direction::Bottom;
        case QTabBar::RoundedWest:
        case QTabBar::TriangularWest:
            return Direction::Left;
        case QTabBar::RoundedEast:
        case QTabBar::TriangularEast:
            return Direction::Right;
        }
        return Direction::Top;
    }

protected:
    Union::Element::States states(const QStyleOption *option) const override;
    void doLayout() override;

private:
    std::shared_ptr<IconSubElement> m_iconElement;
    std::shared_ptr<IndicatorSubElement> m_indicatorElement;

    bool m_isImmutable = false;
    Direction m_direction = Direction::Top;
    QSize m_leftButtonSize;
    QSize m_rightButtonSize;
};

}
}
