// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#include "IconSubElement.h"
#include "StyleUtils.h"

#include <QApplication>

using namespace Union::Widgets;
using namespace Union::Properties;

IconSubElement::IconSubElement(const UnionStyle *style, QWidget *widget, const QString &subElement)
    : AbstractElement(style, widget)
    , m_subElement(subElement)
{
    setFlag(AbstractElementFlag::SubElement);
}

QIcon IconSubElement::icon() const
{
    return m_icon;
}

void IconSubElement::setIcon(const QIcon &icon)
{
    if (icon.cacheKey() == m_icon.cacheKey()) {
        return;
    }

    m_icon = icon;
    markDirty();
}

QSize IconSubElement::size() const
{
    return m_size;
}

void IconSubElement::setSize(QSize size)
{
    auto scaledSize = iconSizeForSize(size);
    if (scaledSize == m_size) {
        return;
    }

    m_size = scaledSize;

    markDirty();
}

void IconSubElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setSubElement(m_subElement);

    auto unionColor = safePropertyLookup(properties(), Union::Color{}, &StylePropertyGroup::display, &DisplayPropertyGroup::color);
    m_color = unionColor.toQColor();
    if (option) {
        if (option->palette.resolveMask() > 0) {
            m_color = option->palette.text().color();
        }
        m_enabled = option->state.testFlag(QStyle::State_Enabled);
    }

    AbstractElement::update(option);
}

bool IconSubElement::draw([[maybe_unused]] const QStyleOption *option, QPainter *painter, [[maybe_unused]] DrawVariant what) const
{
    if (m_icon.isNull()) {
        return true;
    }

    auto unionIcon = style()->unionIcon(properties(), m_icon.name());
    // Fallback if union icon cant be loaded
    if (unionIcon.isNull()) {
        unionIcon = m_icon;
    }

    const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : qApp->devicePixelRatio();
    auto iconSize = m_size.isEmpty() ? rect().size() : m_size;
    const QPixmap pixmap = unionIcon.pixmap(iconSize.toSize(), dpr, m_enabled ? QIcon::Normal : QIcon::Disabled);
    painter->save();
    const auto paintRect = centerRect(rect(), iconSize.width(), iconSize.height());
    style()->drawItemPixmap(painter, paintRect, Qt::AlignCenter, pixmap);
    painter->restore();

    return true;
}

// Find a matching icon size for the given size
QSize IconSubElement::iconSizeForSize(QSizeF size) const
{
    if (m_icon.isNull()) {
        return size.toSize();
    }

    auto availableSizes = m_icon.availableSizes();
    if (availableSizes.isEmpty()) {
        return m_icon.actualSize(size.toSize());
    }

    std::ranges::sort(availableSizes, [](QSize first, QSize second) {
        return first.width() < second.width();
    });

    auto smallest = availableSizes.end();
    for (auto itr = availableSizes.begin(); itr != availableSizes.end(); ++itr) {
        if (itr->width() > size.width() || itr->height() > size.height()) {
            if (itr != availableSizes.begin()) {
                smallest = itr - 1;
            }
            break;
        }
    }

    if (smallest == availableSizes.end()) {
        return m_icon.actualSize(size.toSize());
    } else {
        return *smallest;
    }
}
