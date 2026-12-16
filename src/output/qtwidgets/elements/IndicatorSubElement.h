// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#pragma once

#include "AbstractElement.h"

namespace Union
{
namespace Widgets
{
class IndicatorSubElement : public AbstractElement
{
    Q_OBJECT
public:
    IndicatorSubElement(const UnionStyle *style, QWidget *widget, const QString &type = SubElementNames::Indicator);

    QIcon icon() const;
    void setIcon(const QIcon &icon);

    void update(const QStyleOption *option) override;

    bool draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;

    bool drawAtRect(QPainter *painter, const QRectF &rect) const;

private:
    const QString m_type;
    QIcon m_icon;
    QSize m_size;
    bool m_enabled = true;
    QColor m_color;
};
}
}
