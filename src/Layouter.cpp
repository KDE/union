// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#include "Layouter.h"

#include <QObject>

using namespace Union::Properties;
using namespace Union;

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

void Layouter::layout()
{
    for (auto container : {&itemContainer, &contentContainer, &backgroundContainer}) {
        container->setSpacing(spacing);
        container->sort();
    }

    itemContainer.size = size;
    itemContainer.layout();

    auto remainingPosition = QPointF{itemContainer.start.size.width(), 0.0};
    auto remainingSize = itemContainer.size - QSizeF{itemContainer.start.size.width() + itemContainer.end.size.width(), 0.0};

    backgroundContainer.position = remainingPosition + QPointF{inset.left(), inset.top()};
    backgroundContainer.size = remainingSize - QSizeF{inset.left() + inset.right(), inset.top() + inset.bottom()};
    backgroundContainer.layout();

    contentContainer.position = remainingPosition + QPointF{padding.left(), padding.top()};
    contentContainer.size = remainingSize - QSizeF{padding.left() + padding.right(), padding.top() + padding.bottom()};
    contentContainer.layout();

    auto implicitCenterWidth = std::max(backgroundContainer.implicitSize.width() + inset.left() + inset.right(),
                                        contentContainer.implicitSize.width() + padding.left() + padding.right());

    auto implicitWidth = spacedSize(spacing, itemContainer.start.implicitSize.width(), implicitCenterWidth, itemContainer.end.implicitSize.width());
    auto implicitHeight = std::max({itemContainer.implicitSize.height(),
                                    backgroundContainer.implicitSize.height() + inset.top() + inset.bottom(),
                                    contentContainer.implicitSize.height() + padding.top() + padding.bottom()});

    implicitSize = QSizeF{std::ceil(implicitWidth), std::ceil(implicitHeight)};

    auto bottomRight = itemContainer.size - contentContainer.size;
    itemPadding = QMarginsF(contentContainer.position.x(),
                            bottomRight.width() - contentContainer.position.x(),
                            contentContainer.position.y(),
                            bottomRight.height() - contentContainer.position.y());
}

void Layouter::LayoutBucket::layout()
{
    qreal x = 0.0;
    qreal minWidth = 0.0;
    qreal minHeight = 0.0;
    qreal maxWidth = 0.0;
    qreal maxHeight = 0.0;
    qreal totalHeight = 0.0;

    for (auto &item : items) {
        if (stackCenter || stackFill) {
            item.position.setX(0.0);
            totalHeight += item.margins.top() + item.margins.bottom() + item.implicitSize.height();

            minWidth = std::max(minWidth, item.margins.left() + item.minimumSize.width() + item.margins.right());
            minHeight += item.margins.top() + item.minimumSize.height() + item.margins.bottom();

            maxWidth = std::max(maxWidth, item.margins.left() + item.implicitSize.width() + item.margins.right());
            maxHeight = totalHeight;
        } else {
            if (qFuzzyIsNull(item.implicitSize.width())) {
                continue;
            }

            if (x > 0.0) {
                x += spacing;
            }

            x += item.margins.left();
            item.position.setX(x);
            x += item.implicitSize.width() + item.margins.right();

            minWidth += item.margins.left() + item.minimumSize.width() + item.margins.right();
            minHeight = std::max(minHeight, item.margins.top() + item.minimumSize.height() + item.margins.bottom());

            maxWidth = x;
            maxHeight = std::max(maxHeight, item.margins.top() + item.implicitSize.height() + item.margins.bottom());
        }
    }

    implicitSize.setWidth(std::ceil(std::max(maxWidth, 0.0)));
    implicitSize.setHeight(std::ceil(std::max(maxHeight, 0.0)));

    minimumSize.setWidth(minWidth);
    minimumSize.setHeight(minHeight);
}

void Layouter::LayoutContainer::layout()
{
    std::ranges::for_each(buckets(), &LayoutBucket::layout);

    const qreal height =
        std::ranges::max({size.height(), start.implicitSize.height(), center.implicitSize.height(), end.implicitSize.height(), fill.implicitSize.height()});

    std::ranges::for_each(buckets(), [height](LayoutBucket *bucket) {
        bucket->size = QSizeF{bucket->implicitSize.width(), height};
    });

    auto maxImplicitCenter = QSizeF{std::max(center.implicitSize.width(), fill.implicitSize.width()), //
                                    std::max(center.implicitSize.height(), fill.implicitSize.height())};

    implicitSize = QSizeF{spacedSize(spacing, start.implicitSize.width(), maxImplicitCenter.width(), end.implicitSize.width()),
                          std::max({start.implicitSize.height(), maxImplicitCenter.height(), end.implicitSize.height()})};

    if (size.isEmpty()) {
        size = implicitSize;
    }

    start.position = position;
    end.position = QPointF{position.x() + size.width() - end.implicitSize.width(), position.y()};

    qreal startSpace = start.size.width() > 0 ? start.size.width() + spacing : 0.0;
    qreal endSpace = end.size.width() > 0 ? end.size.width() + spacing : 0.0;

    QPointF centerPosition = position + QPointF{startSpace, 0.0};
    QSizeF remainingSize = size - QSizeF{startSpace + endSpace, 0.0};

    fill.position = centerPosition;
    fill.size = remainingSize;

    center.size = QSizeF{std::max(std::min(remainingSize.width(), center.size.width()), center.minimumSize.width()),
                         std::max(std::min(remainingSize.height(), center.size.height()), center.minimumSize.height())};
    center.position = centerPosition + QPointF{(remainingSize.width() - center.size.width()) / 2.0, (remainingSize.height() - center.size.height()) / 2.0};

    for (auto bucket : buckets()) {
        qreal stackedY = bucket->stackCenter ? std::max(0.0, (bucket->size.height() - bucket->implicitSize.height()) / 2.0) : 0.0;
        qreal stackFillHeight = bucket->size.height() / bucket->items.count();

        qreal fillX = bucket->position.x();
        qreal fillWidth = bucket->size.width() / bucket->items.count();

        for (auto &item : bucket->items) {
            item.position = bucket->position + item.position;

            auto constrainedWidth = std::min(item.implicitSize.width(), bucket->size.width());
            auto constrainedHeight = std::min(item.implicitSize.height(), bucket->size.height());
            item.size = QSizeF{std::max(constrainedWidth, item.minimumSize.width()), std::max(constrainedHeight, item.minimumSize.height())};

            if (bucket == &fill) {
                fillX += item.margins.left();
                item.position.setX(fillX);
                item.size.setWidth(fillWidth - item.margins.left() - item.margins.right());
                fillX += fillWidth;
            }

            const qreal top = bucket->position.y() + item.margins.top();

            switch (item.verticalAlignment) {
            case Union::Properties::Alignment::Unspecified:
            case Union::Properties::Alignment::Start:
                item.position.setY(top);
                break;
            case Union::Properties::Alignment::Center:
                item.position.setY(top + (bucket->size.height() - item.margins.top() - item.margins.bottom() - item.size.height()) / 2);
                break;
            case Union::Properties::Alignment::End:
                item.position.setY(bucket->position.y() + (bucket->size.height() - item.size.height() - item.margins.bottom()));
                break;
            case Union::Properties::Alignment::Fill:
                item.position.setY(top);
                item.size.setHeight(bucket->size.height() - item.margins.top() - item.margins.bottom());
                break;
            case Union::Properties::Alignment::StackCenter:
                stackedY += item.margins.top();
                item.size.setWidth(std::min(bucket->size.width(), item.size.width()));
                item.position.setX(bucket->position.x() + (bucket->size.width() - item.size.width()) / 2);
                item.position.setY(bucket->position.y() + stackedY);
                stackedY += item.size.height() + item.margins.bottom();
                break;
            case Union::Properties::Alignment::StackFill:
                stackedY += item.margins.top();
                item.position.setY(bucket->position.y() + stackedY);
                item.size.setWidth(bucket->size.width());
                item.size.setHeight(stackFillHeight - item.margins.top() - item.margins.bottom());
                stackedY += stackFillHeight + item.margins.bottom();
                break;
            }
        }
    }
}
