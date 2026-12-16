// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "AbstractElement.h"

namespace Union
{
namespace Widgets
{
class IconSubElement;

enum class ArrowStyle {
    None,
    Menu,
    InlineArrow,
    MenuButton,
};

class ToolButtonElement : public AbstractElement
{
    Q_OBJECT

public:
    ToolButtonElement(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;
    bool draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;

    std::optional<QSizeF> contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const override;
    std::optional<QRectF> subControlRect(const QStyleOption *option, QStyle::SubControl subControl) const override;
    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;

private:
    std::shared_ptr<IconSubElement> m_iconElement;
    ArrowStyle m_arrowStyle = ArrowStyle::None;
    Qt::ToolButtonStyle m_toolButtonStyle = Qt::ToolButtonFollowStyle;
};
}
}
