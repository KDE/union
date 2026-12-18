// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2025 Joshua Goins <josh@redstrate.com>

#pragma once

#include <QMargins>
#include <QPainterPath>

#include <Element.h>
#include <properties/SizePropertyGroup.h>
#include <properties/StylePropertyGroup.h>

#include "SharedNames.h"

#include "qtwidgets_logging.h"

class QStyleOption;

namespace Union
{
namespace Widgets
{

const char property_union_member_list[] = "_union_member_list";

Qt::Alignment toQtHorizontalAlignment(Union::Properties::Alignment alignment);
Qt::Alignment toQtVerticalAlignment(Union::Properties::Alignment alignment);
Qt::TextElideMode toQtElideMode(Union::Properties::TextElide elideMode);
Qt::TextFlag toQtWrapMode(Union::Properties::TextWrapMode wrapMode);

/*!
 * \brief Returns the background rectangle of an option, but removes its insets according to the properties first.
 */
QRectF backgroundRectangle(const QStyleOption *option, const Union::StylePropertyGroupPtr &properties);

/*!
 * \brief Helper function to get text from any QStyleOption that has a field with QString (text/title)
 */
QString textFromOption(const QStyleOption *opt);

/*!
 * \brief Helper function to get the icon size from any QStyleOption that has it declared
 */
QSizeF iconSizeFromOption(const QStyleOption *opt);

/*!
 * \brief Returns flags for text drawing purposes. Applies the text alignment based on the layouting.
 */
int textFlagsFromProperties(const Union::StylePropertyGroupPtr &properties);

/*!
 * \brief Centers a rectangle depending on width and height. Copied from Breeze.
 */
QRectF centerRect(const QRectF &rect, qreal width, qreal height);

/*!
 * \brief Returns the closest matching size from the icon sizes for the given size.
 * For example, if asked 20x20 size, it will return 16x16.
 */
QSize iconSizeForSize(QSizeF size, const QIcon &icon);
}
}
