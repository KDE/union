// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#pragma once

#include <QRectF>

#include "PropertiesTypes.h"

namespace Union
{

class UNION_EXPORT SharedLayouter : public QObject
{
    Q_OBJECT
public:
    struct LayoutItem {
        QPointF position = QPointF{0.0, 0.0};
        QSizeF size = QSizeF{0.0, 0.0};
        QSizeF implicitSize = QSizeF{0.0, 0.0};
        QSizeF minimumSize = QSizeF{0.0, 0.0};
        Union::Properties::Alignment horizontalAlignment = Union::Properties::Alignment::Unspecified;
        Union::Properties::Alignment verticalAlignment = Union::Properties::Alignment::Unspecified;
        Union::Properties::AlignmentContainer container = Union::Properties::AlignmentContainer::Content;
        int order = 0;
        QMarginsF margins;
        QObject *object;
    };

    struct LayoutBucket {
        QPointF position = QPointF{0.0, 0.0};
        QSizeF size = QSizeF{0.0, 0.0};
        QSizeF implicitSize = QSizeF{0.0, 0.0};
        QSizeF minimumSize = QSizeF{0.0, 0.0};
        qreal spacing = 0.0;
        bool stackCenter = false;
        bool stackFill = false;
        QList<LayoutItem> items;

        bool isEmpty()
        {
            return items.isEmpty();
        }

        void sort()
        {
            std::ranges::stable_sort(items, std::ranges::less(), &LayoutItem::order);
        }

        void layout();
    };
    struct LayoutContainer {
        QPointF position = QPointF{0.0, 0.0};
        QSizeF size = QSizeF{0.0, 0.0};
        QSizeF implicitSize = QSizeF{0.0, 0.0};
        qreal spacing = 0.0;

        LayoutBucket start;
        LayoutBucket center;
        LayoutBucket end;
        LayoutBucket fill;

        inline std::array<LayoutBucket *, 4> buckets()
        {
            return {&start, &center, &end, &fill};
        }

        inline bool isEmpty()
        {
            return std::ranges::all_of(buckets(), std::bind_front(std::ranges::equal_to(), true), &LayoutBucket::isEmpty);
        }

        void setSpacing(qreal _spacing)
        {
            spacing = _spacing;
            for (auto bucket : buckets()) {
                bucket->spacing = _spacing;
            }
        }

        void sort()
        {
            for (auto bucket : buckets()) {
                bucket->sort();
            }
        }

        void layout();
    };

    /*!
     * \enum PositionerSource::Source
     * \relates Positioner
     *
     * Indicates what property to use for alignment information.
     *
     * \value Layout
     *  Read from the Layout property.
     * \value Text
     *  Read from the Text property.
     * \value Icon
     *  Read from the Icon property.
     */
    enum class Source {
        Layout,
        Text,
        Icon
    };

    LayoutContainer itemContainer;
    LayoutContainer contentContainer;
    LayoutContainer backgroundContainer;

    QSizeF size;
    QMarginsF inset;
    QMarginsF padding;
    qreal spacing = 0.0;

    QSizeF implicitSize;
    QMarginsF itemPadding;
    Source m_source = Source::Layout;
    Union::Properties::Alignment m_horizontalAlignment = Union::Properties::Alignment::Unspecified;
    Union::Properties::Alignment m_verticalAlignment = Union::Properties::Alignment::Unspecified;

    void layout();

    void update(QObject *element);
};
template<typename T>
concept convertible_to_qreal = requires(T t) { std::is_convertible<T, qreal>(); };

template<convertible_to_qreal... Args>
inline qreal spacedSize(qreal spacing, Args &&...sizes)
{
    constexpr auto count = sizeof...(sizes);
    qreal result = (qreal(sizes) + ...);

    if constexpr (count > 1) {
        qreal totalSpacing = ((sizes > 0 ? spacing : 0.0) + ...);
        result += totalSpacing > 0 ? totalSpacing - spacing : 0.0;
    }

    return result;
}
}
