// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "AbstractElement.h"

namespace Union
{
namespace Widgets
{

class IndicatorSubElement;

class CheckBoxElement : public AbstractElement
{
    Q_OBJECT

public:
    CheckBoxElement(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;
    void draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const override;
    std::optional<QRectF> subElementRect(const QStyleOption *option, QStyle::SubElement element) const override;
    std::optional<QSizeF> contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const override;
    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;

    static AbstractElement *create(const UnionStyle *style, QWidget *widget)
    {
        return new CheckBoxElement(style, widget);
    }

private:
    std::shared_ptr<IndicatorSubElement> m_indicatorElement = nullptr;

    // void updateSubElementList() override;
    // void drawIndicator(QPainter *painter) const override;
    // Union::IdentifierList elementHints() const override;
    // QString fallbackElementName(const QStyleOption *opt) const override;
    // const QStyleOptionButton *m_buttonOption = nullptr;
    // Union::ElementList m_indicatorElementList;
    // Union::StylePropertyGroupPtr m_indicatorProperties = nullptr;
};

}
}
