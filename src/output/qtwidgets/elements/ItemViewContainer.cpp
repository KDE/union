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

static WidgetToElementRegistration<ItemViewContainer, QAbstractItemView, QAbstractScrollArea> viewItemContainerWidgetRegistration;

// This is a container widget for drawing itemviewitems

ItemViewContainer::ItemViewContainer(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void ItemViewContainer::update(const QStyleOption *option)
{
    auto e = ensureElement();
    if (qobject_cast<QGraphicsView *>(widget())) {
        e->setType(ElementString::GraphicsView);
    } else if (qobject_cast<QListView *>(widget())) {
        e->setType(ElementString::ListView);
    } else if (qobject_cast<QTreeView *>(widget())) {
        e->setType(ElementString::TreeView);
    } else if (qobject_cast<QTableView *>(widget())) {
        e->setType(ElementString::TableView);
    } else if (qobject_cast<QColumnView *>(widget())) {
        e->setType(ElementString::ColumnView);
    } else {
        e->setType(ElementString::ScrollView);
    }

    if (auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
        auto subElement = m_items.value(viewItemOption->text, nullptr);
        if (!subElement) {
            subElement = emplaceChildElement<ItemViewElement>(style(), widget());
            m_items.insert(viewItemOption->text, subElement);
        }
        subElement->update(option);
    }
}

std::optional<QRectF> ItemViewContainer::subElementRect(const QStyleOption *option, QStyle::SubElement element) const
{
    if (auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
        auto subElement = m_items.value(viewItemOption->text);
        if (subElement) {
            return subElement->subElementRect(option, element);
        }
    }
    return style()->QCommonStyle::subElementRect(element, option, widget());
}

void ItemViewContainer::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    if (auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
        auto subElement = m_items.value(viewItemOption->text);
        if (subElement) {
            subElement->draw(option, painter, what);
        }
    }
}

std::optional<QSizeF> ItemViewContainer::contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    if (auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
        auto subElement = m_items.value(viewItemOption->text);
        if (subElement) {
            return subElement->contentsSize(option, contentsSizeFromStyle, contentsType);
        }
    }

    return contentsSizeFromStyle;
}
