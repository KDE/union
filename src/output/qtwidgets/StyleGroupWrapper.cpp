// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#include "StyleGroupWrapper.h"

#include "UnionStyle.h"

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

StyleGroupWrapper::StyleGroupWrapper()
{
}

StyleGroupWrapper::StyleGroupWrapper(const StylePropertyGroupPtr &propertyGroup)
    : m_properties(propertyGroup)
{
}

Union::StylePropertyGroupPtr StyleGroupWrapper::properties() const
{
    return m_properties;
}

bool StyleGroupWrapper::isVisible() const
{
    return safePropertyLookup(m_properties, true, &StylePropertyGroup::display, &DisplayPropertyGroup::visible);
}

QSizeF StyleGroupWrapper::adjustSize(QSizeF contentsSize, bool includesAveragePadding) const
{
    if (!m_properties) {
        return contentsSize;
    }

    QMarginsF p = padding();
    QMarginsF i = inset();

    auto preferredSize = QSizeF(width(), height());

    auto size = contentsSize;
    if (includesAveragePadding) {
        size.rwidth() -= averageHPadding() * 2;
        size.rheight() -= averageVPadding() * 2;
    }

    // We need to apply the maximum of each component of either padding or inset
    // since we need to ensure things are large enough for either of these
    // properties.
    auto spacing = QMarginsF{
        std::max(p.left(), i.left()),
        std::max(p.top(), i.top()),
        std::max(p.right(), i.right()),
        std::max(p.bottom(), i.bottom()),
    };

    size = size.grownBy(spacing);
    if (size.width() < preferredSize.width()) {
        size.setWidth(preferredSize.width());
    }
    if (size.height() < preferredSize.height()) {
        size.setHeight(preferredSize.height());
    }

    return size.toSize();
}

QRectF StyleGroupWrapper::backgroundRectangle(const QRectF &input)
{
    return input.marginsRemoved(inset());
}

QSizeF StyleGroupWrapper::size() const
{
    return QSizeF(width(), height());
}

qreal StyleGroupWrapper::width() const
{
    return safePropertyLookup(m_properties, 0.0, &StylePropertyGroup::layout, &LayoutPropertyGroup::width);
}

qreal StyleGroupWrapper::height() const
{
    return safePropertyLookup(m_properties, 0.0, &StylePropertyGroup::layout, &LayoutPropertyGroup::height);
}

qreal StyleGroupWrapper::maximumDimension() const
{
    return std::max(width(), height());
}

QMarginsF StyleGroupWrapper::padding() const
{
    return safePropertyLookup(m_properties, QMarginsF{}, &StylePropertyGroup::layout, &LayoutPropertyGroup::padding, &SizePropertyGroup::toMargins);
}

qreal StyleGroupWrapper::averagePadding() const
{
    const auto p = padding();
    if (p.isNull()) {
        return 0;
    }
    return (p.left() + p.right() + p.top() + p.bottom()) / 4;
}

qreal StyleGroupWrapper::averageHPadding() const
{
    const auto p = padding();
    if (p.isNull()) {
        return 0;
    }
    return (p.left() + p.right()) / 2;
}

qreal StyleGroupWrapper::averageVPadding() const
{
    const auto p = padding();
    if (p.isNull()) {
        return 0;
    }
    return (p.top() + p.bottom()) / 2;
}

QMarginsF StyleGroupWrapper::inset() const
{
    return safePropertyLookup(m_properties, QMarginsF{}, &StylePropertyGroup::layout, &LayoutPropertyGroup::inset, &SizePropertyGroup::toMargins);
}

qreal StyleGroupWrapper::spacing() const
{
    return safePropertyLookup(m_properties, 0.0, &StylePropertyGroup::layout, &LayoutPropertyGroup::spacing);
}

QMarginsF StyleGroupWrapper::borderSize() const
{
    return safePropertyLookup(m_properties, QMarginsF{}, &StylePropertyGroup::border, &BorderPropertyGroup::sizes);
}

qreal StyleGroupWrapper::averageBorderSize() const
{
    auto b = borderSize();
    if (b.isNull()) {
        return 0;
    }
    return (b.left() + b.right() + b.top() + b.bottom()) / 4;
}

QSizeF StyleGroupWrapper::iconSize() const
{
    auto width = safePropertyLookup(m_properties, 0.0, &StylePropertyGroup::icon, &IconPropertyGroup::width);
    auto height = safePropertyLookup(m_properties, 0.0, &StylePropertyGroup::icon, &IconPropertyGroup::height);
    return QSizeF(width, height);
}

int StyleGroupWrapper::textFlags(Qt::LayoutDirection direction) const
{
    int textFlags = 0;
    Qt::Alignment horizontalAlignment =
        Qt::AlignmentFlag(m_properties->safePropertyLookup(HorizontalTextAlignment::Start, &StylePropertyGroup::text, &TextPropertyGroup::horizontalAlignment));
    Qt::Alignment verticalAlignment =
        Qt::AlignmentFlag(m_properties->safePropertyLookup(VerticalTextAlignment::Middle, &StylePropertyGroup::text, &TextPropertyGroup::verticalAlignment));

    horizontalAlignment = UnionStyle::visualAlignment(direction, horizontalAlignment);
    verticalAlignment = UnionStyle::visualAlignment(direction, verticalAlignment);

    const auto textAlign = horizontalAlignment | verticalAlignment;
    auto textWrap =
        toQtWrapMode(m_properties->safePropertyLookup(Union::Properties::TextWrapMode::NoWrap, &StylePropertyGroup::text, &TextPropertyGroup::wrapMode));
    textFlags |= textAlign;
    // Do not add wrap flags if we get DontClip
    // This could be done better
    if (textWrap != Qt::TextDontClip) {
        textFlags |= textWrap;
    }
    return textFlags;
}

QMarginsF StyleGroupWrapper::margins() const
{
    auto margins = safePropertyLookup(m_properties, QMarginsF{}, &StylePropertyGroup::layout, &LayoutPropertyGroup::margins, &SizePropertyGroup::toMargins);
    return margins;
}

// QRectF StyleGroupWrapper::visualRect(const QRectF &rect) const
// {
//     if (m_style && m_styleOption) {
//         return m_style->visualRect(m_styleOption->direction, m_styleOption->rect, rect);
//     }
//     return rect;
// }
