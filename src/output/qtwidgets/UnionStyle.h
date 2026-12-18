// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2025 Joshua Goins <josh@redstrate.com>
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#pragma once

#include <QCommonStyle>

#include <Element.h>
#include <LruCache.h>
#include <Style.h>

#include "DragEventFilter.h"
#include "elements/AbstractElement.h"

namespace Union
{
namespace Widgets
{

/*!
 * \brief Provides Union styling for QtWidgets applications.
 */
class UnionStyle : public QCommonStyle
{
    Q_OBJECT
    /* KStyle has custom elements mechanism, disable it. */
    Q_CLASSINFO("X-KDE-CustomElements", "false")

public:
    UnionStyle();
    ~UnionStyle() override;

    std::shared_ptr<AbstractElement> element(const QWidget *widget, const QStyleOption *option) const;
    // std::shared_ptr<AbstractElement> fallbackElement(TypeMapping::QStyleEnumType enumType, int enumValue) const;

    void drawControl(QStyle::ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override;
    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget = nullptr) const override;
    SubControl hitTestComplexControl(ComplexControl, const QStyleOptionComplex *, const QPoint &, const QWidget *) const override;
    void drawPrimitive(QStyle::PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget = nullptr) const override;

    QSize sizeFromContents(QStyle::ContentsType contentsType, const QStyleOption *option, const QSize &contentsSize, const QWidget *widget) const override;
    QRect subElementRect(QStyle::SubElement element, const QStyleOption *option, const QWidget *widget = nullptr) const override;
    QRect
    subControlRect(ComplexControl complexControl, const QStyleOptionComplex *option, SubControl subControl, const QWidget *widget = nullptr) const override;

    int pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const override;
    int styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget, QStyleHintReturn *returnData) const override;

    QIcon standardIcon(StandardPixmap pixmap, const QStyleOption *option = nullptr, const QWidget *widget = nullptr) const override;

    void polish(QWidget *) override;

    void unpolish(QWidget *) override;

    bool eventFilter(QObject *object, QEvent *event) override;

    // QStyle::visualAlignment, but constexpr
    static constexpr Qt::Alignment visualAlignment(Qt::LayoutDirection direction, Qt::Alignment alignment, Qt::Alignment defaultHorizontalAlignment = Qt::AlignLeft)
    {
        if (!alignment.testAnyFlags(Qt::AlignHorizontal_Mask)) {
            alignment |= defaultHorizontalAlignment & Qt::AlignHorizontal_Mask;
        }
        if (alignment.testFlag(Qt::AlignAbsolute)) {
            return alignment;
        }
        constexpr Qt::Alignment leftRightMask = Qt::AlignLeft | Qt::AlignRight;
        if (direction == Qt::RightToLeft && alignment.testAnyFlags(leftRightMask)) {
            alignment ^= leftRightMask;
        }
        return alignment | Qt::AlignAbsolute;
    }

    // QStyle::visualRect, but constexpr and using QRectF
    static constexpr QRectF visualRect(Qt::LayoutDirection direction, const QRectF &boundingRect, const QRectF &logicalRect)
    {
        if (direction == Qt::LeftToRight) {
            return logicalRect;
        }
        return {boundingRect.x() + boundingRect.right() - logicalRect.right(), logicalRect.y(), logicalRect.width(), logicalRect.height()};
    }

    // QStyle::visualPos, but constexpr and using QRectF/QPointF
    static constexpr QPointF visualPos(Qt::LayoutDirection direction, const QRectF &boundingRect, QPointF logicalPos)
    {
        if (direction == Qt::LeftToRight) {
            return logicalPos;
        }
        return {boundingRect.right() - logicalPos.x(), logicalPos.y()};
    }

    // QStyle::alignedRect, but constexpr, no direction parameter and using QSizeF/QRectF.
    // Unlike QStyle::alignedRect, you need to do RTL alignment adjustments with
    // visualAlignment outside of this function.
    static constexpr QRectF alignedRect(Qt::Alignment alignment, QSizeF contentSize, const QRectF &containerRect)
    {
        QRectF contentRect{containerRect.topLeft(), contentSize};
        if (alignment.testFlag(Qt::AlignVCenter)) {
            contentRect.moveTop(containerRect.y() + (containerRect.height() - contentRect.height()) / 2);
        } else if (alignment.testFlag(Qt::AlignBottom)) {
            contentRect.moveBottom(containerRect.bottom());
        }
        if (alignment.testFlag(Qt::AlignRight)) {
            contentRect.moveRight(containerRect.right());
        } else if (alignment.testFlag(Qt::AlignHCenter)) {
            contentRect.moveLeft(containerRect.x() + (containerRect.width() - contentRect.width()) / 2);
        }
        return contentRect;
    }

    // QStyle::alignedRect, but constexpr and using QSizeF/QRectF
    // A mostly drop-in replacement for QStyle::alignedRect.
    static constexpr QRectF alignedRect(Qt::LayoutDirection direction, Qt::Alignment alignment, QSizeF contentSize, const QRectF &containerRect)
    {
        alignment = visualAlignment(direction, alignment);
        return alignedRect(alignment, contentSize, containerRect);
    }

    // QStyle::drawItemPixmap, but using QRectF.
    // Not an override of QStyle::drawItemPixmap.
    // Unlike QStyle::drawItemPixmap, you need to do RTL alignment adjustments with
    // visualAlignment outside of this function.
    void drawItemPixmap(QPainter *painter, const QRectF &rect, Qt::Alignment alignment, const QPixmap &pixmap) const;

    void drawItemPixmap(QPainter *painter, const QRect &rect, int alignment, const QPixmap &pixmap) const override;

    void drawItemText(QPainter *painter,
                      const QRect &rect,
                      int flags,
                      const QPalette &pal,
                      bool enabled,
                      const QString &text,
                      QPalette::ColorRole textRole = QPalette::NoRole) const override;

    QIcon unionIcon(const Union::StylePropertyGroupPtr &properties, const QString &defaultName) const;

    void drawIcon(QPainter *painter, const QRectF &rect, const QIcon &icon, bool enabled) const;

private:
    void setMnemonics(bool enabled);

    bool m_showMnemonics = false;
    std::unique_ptr<DragEventFilter> m_dragFilter;

    QHash<const QWidget *, std::shared_ptr<AbstractElement>> m_elements;

    static QString standardPixmapToIconName(QStyle::StandardPixmap pixmap, Qt::LayoutDirection direction);
};
}
}
