// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "AbstractElement.h"
#include "IndicatorSubElement.h"

namespace Union
{
namespace Widgets
{

class ToolBarElement : public AbstractElement
{
    Q_OBJECT

public:
    ToolBarElement(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;
    bool draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;
    std::optional<QRectF> subElementRect(const QStyleOption *option, QStyle::SubElement subElement) const override;
    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;
    std::optional<QIcon> standardPixmap(const QStyleOption *option, QStyle::StandardPixmap pixmap) const override;

private:
    qreal extent(const QStyleOption *option, std::shared_ptr<IndicatorSubElement> subElement) const;

    bool m_movable = false;
    std::shared_ptr<IndicatorSubElement> m_handle;
    std::shared_ptr<IndicatorSubElement> m_separator;
    std::shared_ptr<IndicatorSubElement> m_extension;
};
}
}
