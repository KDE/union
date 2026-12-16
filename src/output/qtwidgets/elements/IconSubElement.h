// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#pragma once

#include "AbstractElement.h"

namespace Union
{
namespace Widgets
{
class IconSubElement : public AbstractElement
{
    Q_OBJECT
public:
    IconSubElement(const UnionStyle *style, QWidget *widget, const QString &subElement = SubElementNames::Icon);

    QIcon icon() const;
    void setIcon(const QIcon &icon);

    QSize size() const;
    void setSize(QSize size);

    void update(const QStyleOption *option) override;

    bool draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;

private:
    QSize iconSizeForSize(QSizeF size) const;

    const QString m_subElement;
    QIcon m_icon;
    QSize m_size;
    bool m_enabled = true;
    QColor m_color;
};
}
}
