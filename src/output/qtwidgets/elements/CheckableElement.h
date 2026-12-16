// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "AbstractElement.h"

namespace Union
{
namespace Widgets
{
class IconSubElement;
class IndicatorSubElement;

class CheckableElement : public AbstractElement
{
    Q_OBJECT

public:
    CheckableElement(const UnionStyle *style, QWidget *widget);

    bool draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const override;
    std::optional<QRectF> subElementRect(const QStyleOption *option, QStyle::SubElement element) const override;
    std::optional<QSizeF> contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const override;
    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;

    static AbstractElement *create(const UnionStyle *style, QWidget *widget)
    {
        return new CheckableElement(style, widget);
    }

protected:
    std::shared_ptr<IconSubElement> m_iconElement = nullptr;
    std::shared_ptr<IndicatorSubElement> m_indicatorElement = nullptr;
};

}
}
