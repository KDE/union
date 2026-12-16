// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "AbstractElement.h"
#include "BranchElement.h"
#include "IconSubElement.h"
#include "IndicatorSubElement.h"
#include "TextSubElement.h"

namespace Union
{
namespace Widgets
{

class ItemViewElement : public AbstractElement
{
    Q_OBJECT

public:
    ItemViewElement(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;
    bool draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;

    std::optional<QRectF> subElementRect(const QStyleOption *option, QStyle::SubElement element) const override;
    std::optional<QSizeF> contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const override;
    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;

private:
    Union::IdentifierVariantHash elementAttributes(const QStyleOption *option) const;
    Union::IdentifierList elementHints(const QStyleOption *option) const;
    Union::Element::States states(const QStyleOption *option) const override;

    std::shared_ptr<IconSubElement> m_iconElement;
    std::shared_ptr<IndicatorSubElement> m_indicatorElement;

    qreal m_totalSpacing = 0;
    bool m_hasCheckBox = false;
    bool m_hasIcon = false;
    bool m_hasText = false;
    bool m_hasChildren = false;
    QStyleOptionViewItem::Position m_position;
};
}
}
