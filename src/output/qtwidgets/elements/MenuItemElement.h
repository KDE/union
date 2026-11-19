// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "AbstractElement.h"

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
    void layout() override;
    void draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;

    std::optional<QSizeF> contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const override;
    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;

private:
    Union::IdentifierList elementHints() const override;
    void drawBackground(QPainter *painter) const override;
    void drawText(QPainter *painter) const override;
    void drawSubMenuArrow(QPainter *painter) const;
    void updateSubElementList() override;
    Union::Element::States elementStates() const override;
    QString fallbackElementName(const QStyleOption *opt) const override;
    const QStyleOptionMenuItem *m_menuItemOption = nullptr;
    Union::ElementList m_indicatorElementList;
    Union::StylePropertyGroupPtr m_indicatorProperties;
    Union::ElementList m_checkElementList;
    Union::StylePropertyGroupPtr m_checkProperties;
    Union::ElementList m_arrowElementList;
    Union::StylePropertyGroupPtr m_arrowProperties;
    Union::ElementList m_shortcutElementList;
    Union::StylePropertyGroupPtr m_shortcutProperties;
    Union::ElementList m_separatorElementList;
    Union::StylePropertyGroupPtr m_separatorProperties;
    bool m_isSeparator;
    bool m_hasSubMenu;
    bool m_hasCheckBox;
    bool m_hasRadioButton;
    bool m_hasCheckableItems;
    QString m_shortcutText;
    QIcon m_subMenuArrow;
};
}
}
