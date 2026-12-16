// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "AbstractElement.h"
#include "IconSubElement.h"
#include "IndicatorSubElement.h"
#include "TextSubElement.h"

namespace Union
{
namespace Widgets
{

class TitleBarElement : public AbstractElement
{
    Q_OBJECT

public:
    TitleBarElement(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;
    bool draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;

    std::optional<QRectF> subControlRect(const QStyleOption *option, QStyle::SubControl subControl) const override;
    std::optional<QSizeF> contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const override;
    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;
    std::optional<QIcon> standardPixmap(const QStyleOption *option, QStyle::StandardPixmap pixmap) const override;

private:
    std::shared_ptr<TextSubElement> m_text;
    std::shared_ptr<IconSubElement> m_icon;
    std::shared_ptr<IndicatorSubElement> m_normalButton;
    std::shared_ptr<IndicatorSubElement> m_helpButton;
    std::shared_ptr<IndicatorSubElement> m_minimizeButton;
    std::shared_ptr<IndicatorSubElement> m_maximizeButton;
    std::shared_ptr<IndicatorSubElement> m_closeButton;
    std::shared_ptr<IndicatorSubElement> m_menuButton;
    std::shared_ptr<IndicatorSubElement> m_shadeButton;
};

}
}
