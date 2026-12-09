// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#pragma once

#include "Layouter.h"
#include <QPainter>
#include <QRectF>

namespace Union
{
namespace Widgets
{
class AbstractElement;
class WidgetsLayouter
{
public:
    void update(AbstractElement *parent, const QRectF &rect = QRectF());

private:
    QList<Layouter::LayoutItem> createItems(AbstractElement *parent, const QRectF &rect);
};
}
}
