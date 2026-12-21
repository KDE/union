// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "ItemViewContainer.h"

#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QColumnView>
#include <QGraphicsView>
#include <QListView>
#include <QTableView>
#include <QTreeView>

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static TypeMapping::Registration itemviewContainerRegistration{[] {
    TypeMapping::registerWidgetToElement<ItemViewContainer, QAbstractItemView, QAbstractScrollArea>();
}};
// This is a container widget for drawing itemviewitems

ItemViewContainer::ItemViewContainer(const UnionStyle *style, QWidget *widget)
    : FrameElement(style, widget)
{
}

void ItemViewContainer::update(const QStyleOption *option)
{
    if (auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
        auto subElement = m_items.value(viewItemOption->index, nullptr);
        if (!subElement) {
            subElement = emplaceChildElement<ItemViewElement>(style(), widget());
            m_items.insert(viewItemOption->index, subElement);
        }
        subElement->update(option);
        return;
    }

    if (option && ((option->type == QStyleOption::SO_Default) || (option->type == QStyleOption::SO_Frame))) {
        FrameElement::update(option);
    }
}

std::optional<QRectF> ItemViewContainer::subElementRect(const QStyleOption *option, QStyle::SubElement element) const
{
    if (auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
        auto subElement = m_items.value(viewItemOption->index);
        if (subElement) {
            return subElement->subElementRect(option, element);
        }
    }
    return FrameElement::subElementRect(option, element);
}

bool ItemViewContainer::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    if (auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
        auto subElement = m_items.value(viewItemOption->index);
        if (subElement) {
            return subElement->draw(option, painter, what);
        }
    }

    return FrameElement::draw(option, painter, what);
}

std::optional<qreal> ItemViewContainer::pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    std::optional<qreal> result;
    if (auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
        auto subElement = m_items.value(viewItemOption->index);
        if (subElement) {
            result = subElement->pixelMetric(option, pixelMetric);
        }
    } else if (auto item = firstChildOfType<ItemViewElement>()) {
        result = item->pixelMetric(option, pixelMetric);
    }

    if (result.has_value()) {
        return result;
    }

    return FrameElement::pixelMetric(option, pixelMetric);
}

std::optional<QSizeF> ItemViewContainer::contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    std::optional<QSizeF> result;
    if (auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
        auto subElement = m_items.value(viewItemOption->index);
        if (subElement) {
            result = subElement->contentsSize(option, contentsSizeFromStyle, contentsType);
        }
    }

    if (result.has_value()) {
        return result;
    }
    return FrameElement::contentsSize(option, contentsSizeFromStyle, contentsType);
}

std::optional<int> ItemViewContainer::styleHint(const QStyleOption *option, QStyle::StyleHint styleHint) const
{
    std::optional<int> result;
    if (auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
        auto subElement = m_items.value(viewItemOption->index);
        if (subElement) {
            result = subElement->styleHint(option, styleHint);
        }
    } else if (auto child = firstChildOfType<ItemViewElement>()) {
        result = child->styleHint(option, styleHint);
    }

    if (result.has_value()) {
        return result;
    }

    switch (styleHint) {
    case QStyle::SH_ItemView_ChangeHighlightOnFocus:
    case QStyle::SH_ItemView_ShowDecorationSelected:
        return false;
    case QStyle::SH_ItemView_ActivateItemOnSingleClick:
        return true;
    default:
        break;
    }

    return FrameElement::styleHint(option, styleHint);
}
