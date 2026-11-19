// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "AbstractElement.h"

namespace Union
{
namespace Widgets
{

class MenuBarItemElement : public AbstractElement
{
    Q_OBJECT

public:
    MenuBarItemElement(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;
    void draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;
    // void layout() override;

    // QSizeF contentsSize(const QStyleOption * option, QSizeF contentsSizeFromStyle) const override;

private:
    // Union::IdentifierList elementHints() const override;
    // void updateSubElementList() override;
    // QString fallbackElementName(const QStyleOption *opt) const override;
    // const QStyleOptionMenuItem *m_menuItemOption = nullptr;
};
}
}
