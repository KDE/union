// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "AbstractElement.h"

namespace Union
{
namespace Widgets
{

class TabBarElement : public AbstractElement
{
    Q_OBJECT

public:
    TabBarElement(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;
    void draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;

    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;
    std::optional<int> styleHint(const QStyleOption *option, QStyle::StyleHint styleHint) const override;
    Union::IdentifierVariantHash elementAttributes() const override;
    Union::IdentifierList elementHints() const override;

private:
    QString fallbackElementName(const QStyleOption *opt) const override;
    void drawBackground(QPainter *painter) const override;
    const QStyleOptionTabBarBase *m_tabBarOption = nullptr;
    qreal scrollButtonWidth() const;
};
}
}
