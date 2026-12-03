// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "AbstractElement.h"
#include "CheckBoxElement.h"
#include "IconSubElement.h"
#include "IndicatorSubElement.h"
#include "TextSubElement.h"

namespace Union
{
namespace Widgets
{

class MenuItemElement : public AbstractElement
{
    Q_OBJECT

public:
    MenuItemElement(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;
    void draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;

    std::optional<QSizeF> contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const override;
    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;

    Union::Element::States states(const QStyleOption *option) const override;

private:
    std::shared_ptr<IndicatorSubElement> m_indicatorElement;
    std::shared_ptr<IndicatorSubElement> m_arrowElement;

    bool m_isSeparator = false;
    bool m_hasSubMenu = false;
    bool m_hasCheckBox = false;
    bool m_hasRadioButton = false;
    bool m_hasCheckableItems = false;
    bool m_hasText = false;
    bool m_hasIcon = false;
    QString m_shortcutText;
    QIcon m_subMenuArrow;
};
}
}
