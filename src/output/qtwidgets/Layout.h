// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#pragma once

#include <QPainter>
#include <QRectF>

#include "PropertiesTypes.h"

namespace Union
{
namespace Widgets
{

class AbstractElement;

struct Layout {
    enum class BucketType {
        Start,
        Center,
        End,
        Fill
    };

    struct LayoutItem {
        std::shared_ptr<AbstractElement> element = nullptr;
        int order;
        Union::Properties::Alignment horizontalAlignment;
        Union::Properties::Alignment verticalAlignment;
        QRectF rect;
    };

    struct LayoutBucket {
        BucketType type;
        QRectF rect;
        QList<LayoutItem> items;
    };

    using LayoutMap = QMap<std::shared_ptr<AbstractElement>, LayoutItem>;
    LayoutMap m_layoutMap;
    qreal m_spacing = 0.0;

    bool m_enableDebug = false;

    LayoutMap layout(AbstractElement *element, const QRectF &rect = QRectF{});

    LayoutBucket createBucket(const QList<LayoutItem> &items, const BucketType &type, const QRectF &containerRect) const;
    QRectF resizeBucket(const LayoutBucket &bucket) const;
    void mapBucketItems(LayoutBucket &bucket, LayoutMap &map) const;

    // For debug painting
    struct DebugData {
        QRectF containerRect;
        QRectF startBucketRect;
        QRectF centerBucketRect;
        QRectF endBucketRect;
        QRectF fillBucketRect;
    };
    std::optional<DebugData> m_debugData;

    void paintDebug(QPainter *painter) const;
};
}
}
