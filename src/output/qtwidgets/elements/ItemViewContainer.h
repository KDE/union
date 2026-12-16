// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "FrameElement.h"
#include "ItemViewElement.h"

namespace Union
{
namespace Widgets
{

class ItemViewContainer : public FrameElement
{
    Q_OBJECT

public:
    ItemViewContainer(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;
    bool draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;

    std::optional<QRectF> subElementRect(const QStyleOption *option, QStyle::SubElement element) const override;
    std::optional<QSizeF> contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const override;
    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;
    std::optional<int> styleHint(const QStyleOption *option, QStyle::StyleHint styleHint) const override;

private:
    QHash<QModelIndex, std::shared_ptr<ItemViewElement>> m_items;
};
}
}
