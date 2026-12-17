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
class TextSubElement;

class MenuItemElement : public AbstractElement
{
    Q_OBJECT

public:
    MenuItemElement(const UnionStyle *style, QWidget *widget, bool hasCheckableItems = false);

    void update(const QStyleOption *option) override;
    bool draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;

    std::optional<QSizeF> contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const override;
    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;

    Union::Element::States states(const QStyleOption *option) const override;

private:
    std::shared_ptr<IconSubElement> m_iconElement;
    std::shared_ptr<TextSubElement> m_textElement;
    std::shared_ptr<TextSubElement> m_shortcutTextElement;
    std::shared_ptr<IndicatorSubElement> m_indicatorElement;
    std::shared_ptr<IndicatorSubElement> m_arrowElement;

    bool m_isSeparator = false;
    bool m_hasSubMenu = false;
    bool m_hasCheckBox = false;
    bool m_hasRadioButton = false;
    bool m_hasIcon = false;
    bool m_hasCheckableItems = false;
    QIcon m_subMenuArrow;
};
}
}
