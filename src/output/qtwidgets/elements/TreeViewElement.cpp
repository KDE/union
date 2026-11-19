// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "TreeViewElement.h"

#include <QApplication>

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

TreeViewElement::TreeViewElement(const QStyleOption *option, const UnionStyle *style, QWidget *widget)
    : AbstractElement(option, style, widget)
    , m_itemIsOpen(false)
{
    update(option);
}

void TreeViewElement::update(const QStyleOption *option)
{
    AbstractElement::update(option);
    if (!option) {
        return;
    }
    if (!option->state.testFlag(QStyle::State_Children)) {
        m_isValid = false;
        return;
    }
    if (option->state.testFlag(QStyle::State_Item)) {
        m_itemIsOpen = false;
        m_isValid = true;
    }
    if (option->state.testFlag(QStyle::State_Open)) {
        m_itemIsOpen = true;
        m_isValid = true;
    }
    layout();
}

void TreeViewElement::layout()
{
    m_indicatorElementList = prepareElements(option, widget(), {ElementString::TreeViewDelegate, ElementString::Indicator});
    if (!m_indicatorElementList.isEmpty()) {
        m_indicatorProperties = queryProperties(m_indicatorElementList);
        m_isValid = true;
    } else {
        m_isValid = false;
    }
}

void TreeViewElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    if (!m_isValid) {
        return;
    }
    switch (enums.PrimitiveElement) {
    case QStyle::PE_IndicatorBranch:
        drawIndicator(painter);
        break;
    }
}

void TreeViewElement::drawIndicator(QPainter *painter) const
{
    // For some reason treeview related items can have null styleoption :(
    if (!m_isValid || !option) {
        return;
    }
    if (!option->state.testFlag(QStyle::State_Children)) {
        return;
    }
    const qreal width = m_indicatorProperties->safePropertyLookup(0.0, &StylePropertyGroup::layout, &LayoutPropertyGroup::width);
    const qreal height = m_indicatorProperties->safePropertyLookup(0.0, &StylePropertyGroup::layout, &LayoutPropertyGroup::height);
    QSizeF size(width, height);

    const auto arrowName = option->direction == Qt::RightToLeft ? u"arrow-left-symbolic"_s : u"arrow-right-symbolic"_s;
    const auto defaultIconName = m_itemIsOpen ? u"arrow-down-symbolic"_s : arrowName;
    const auto icon = style()->unionIcon(m_indicatorProperties, defaultIconName);
    const bool enabled = option->state.testFlag(QStyle::State_Enabled);

    const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : qApp->devicePixelRatio();
    QSize iconSize = size.toSize().boundedTo(option->rect.size());
    if (iconSize.isEmpty()) {
        iconSize = option->rect.size();
    }
    const int side = std::min(iconSize.width(), iconSize.height());
    const QPixmap pixmap = icon.pixmap(QSize(side, side), dpr, enabled ? QIcon::Normal : QIcon::Disabled);

    painter->save();
    auto rect = centerRect(option->rect, size.width(), size.height());
    style()->drawItemPixmap(painter, rect, Qt::AlignCenter, pixmap);
    painter->restore();
}

Union::IdentifierList TreeViewElement::elementHints() const
{
    Union::IdentifierList elementHints;
    if (option && option->state.testFlag(QStyle::State_Open)) {
        elementHints.append(u"expanded"_s);
    }
    return elementHints;
}

qreal TreeViewElement::indentation() const
{
    return querySize({ElementString::TreeViewDelegate, ElementString::Indentation}).width();
}

std::optional<qreal> TreeViewElement::pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_TreeViewIndentation:
        return indentation();
    default:
        break;
    }
    return std::nullopt;
}

QString TreeViewElement::fallbackElementName([[maybe_unused]] const QStyleOption *opt) const
{
    return ElementString::TreeView;
}
