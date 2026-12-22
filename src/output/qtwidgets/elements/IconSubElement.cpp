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
    if (parentElement()) {
        parentElement()->markLayoutDirty();
    }
}

QSize IconSubElement::size() const
{
    return m_size;
}

void IconSubElement::setSize(QSize size)
{
    auto scaledSize = iconSizeForSize(size, m_icon);
    if (scaledSize == m_size) {
        return;
    }

    m_size = scaledSize;
    markDirty();
    // TODO: fix the change guard so that the layout can be switched
    // without updating all properties
    if (parentElement()) {
        parentElement()->markDirty();
        parentElement()->markLayoutDirty();
    }
}

void IconSubElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setSubElement(m_subElement);

    if (option) {
        if (option->palette.resolveMask() > 0) {
            m_color = option->palette.text().color();
        } else {
            m_color = QColor{};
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

    // TODO: Do something with m_color
    auto iconSize = m_size.isEmpty() ? rect().size() : m_size;
    const auto paintRect = centerRect(rect(), iconSize.width(), iconSize.height());
    style()->drawIcon(painter, paintRect, unionIcon, m_enabled);
    return true;
}

