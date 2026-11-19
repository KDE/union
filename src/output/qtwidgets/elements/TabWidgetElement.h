// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "AbstractElement.h"

namespace Union
{
namespace Widgets
{

class TabWidgetElement : public AbstractElement
{
    Q_OBJECT

public:
    TabWidgetElement(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;
    void draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;
    QRectF subElementRect(QStyle::SubElement element) const override;

private:
    Union::IdentifierVariantHash elementAttributes() const override;
    QString fallbackElementName(const QStyleOption *opt) const override;

    const QStyleOptionTabWidgetFrame *m_tabFrameOption = nullptr;

    QTabBar::Shape m_shape;
    bool m_isVertical;
};

}
}
