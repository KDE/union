// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "AbstractElement.h"

#include "TabElement.h"

namespace Union
{
namespace Widgets
{
class TabElement;

class TabBarElement : public AbstractElement
{
    Q_OBJECT

public:
    TabBarElement(const UnionStyle *style, QWidget *widget);

    void setTabDirection(TabElement::Direction direction);

    void update(const QStyleOption *option) override;
    bool draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;

    std::optional<QSizeF> contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const override;
    std::optional<QRectF> subElementRect(const QStyleOption *option, QStyle::SubElement element) const override;
    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;
    std::optional<int> styleHint(const QStyleOption *option, QStyle::StyleHint styleHint) const override;
    std::optional<QIcon> standardPixmap(const QStyleOption *option, QStyle::StandardPixmap pixmap) const override;

private:
    std::shared_ptr<TabElement> findTabElement(const QStyleOption *option) const;

    QHash<int, std::shared_ptr<TabElement>> m_tabElements;
    mutable QHash<QWidget *, std::shared_ptr<TabElement>> m_tabCloseButtons;
    bool m_immutable = false;
    TabElement::Direction m_direction = TabElement::Direction::Top;
    QSizeF m_leftButtonSize;
    QSizeF m_rightButtonSize;
};
}
}
