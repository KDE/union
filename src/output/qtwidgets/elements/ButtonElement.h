// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#pragma once

#include "AbstractElement.h"

namespace Union
{
namespace Widgets
{
class IconSubElement;

class ButtonElement : public AbstractElement
{
    Q_OBJECT

public:
    ButtonElement(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;

    bool draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const override;

    std::optional<QRectF> subElementRect(const QStyleOption *option, QStyle::SubElement element) const override;
    std::optional<QSizeF> contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const override;
    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;

private:
    std::shared_ptr<IconSubElement> m_iconElement;
};

}
}
