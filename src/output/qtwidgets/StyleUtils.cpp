// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2025 Joshua Goins <josh@redstrate.com>

#include "StyleUtils.h"

#include <QCheckBox>
#include <QListView>
#include <QPushButton>
#include <QRadioButton>
#include <QStyleOptionFrame>
#include <QTableView>
#include <QTextOption>
#include <QTreeView>

#include "SharedNames.h"

using namespace Qt::StringLiterals;
using namespace Union::Properties;

Qt::Alignment Union::Widgets::toQtVerticalAlignment(Alignment alignment)
{
    switch (alignment) {
    case Union::Properties::Alignment::Unspecified:
    case Union::Properties::Alignment::Fill:
    case Union::Properties::Alignment::StackCenter:
    case Union::Properties::Alignment::StackFill:
    case Union::Properties::Alignment::Center:
        return Qt::AlignVCenter;
        break;
    case Union::Properties::Alignment::Start:
        return Qt::AlignTop;
        break;
    case Union::Properties::Alignment::End:
        return Qt::AlignBottom;
        break;
    }
    return Qt::AlignVCenter;
}

Qt::Alignment Union::Widgets::toQtHorizontalAlignment(Alignment alignment)
{
    switch (alignment) {
    case Union::Properties::Alignment::Unspecified:
    case Union::Properties::Alignment::Start:
        return Qt::AlignLeft;
    case Union::Properties::Alignment::Center:
        return Qt::AlignHCenter;
    case Union::Properties::Alignment::End:
        return Qt::AlignRight;
    case Union::Properties::Alignment::Fill:
    case Union::Properties::Alignment::StackFill:
    case Union::Properties::Alignment::StackCenter:
        return Qt::AlignJustify;
    }
    return Qt::AlignHCenter;
}

Qt::TextElideMode Union::Widgets::toQtElideMode(TextElide elideMode)
{
    Qt::TextElideMode elide;
    switch (elideMode) {
    case Union::Properties::TextElide::None:
        elide = Qt::TextElideMode::ElideNone;
        break;
    case Union::Properties::TextElide::Left:
        elide = Qt::TextElideMode::ElideLeft;
        break;
    case Union::Properties::TextElide::Middle:
        elide = Qt::TextElideMode::ElideMiddle;
        break;
    case Union::Properties::TextElide::Right:
        elide = Qt::TextElideMode::ElideRight;
        break;
    }
    return elide;
}
Qt::TextFlag Union::Widgets::toQtWrapMode(TextWrapMode wrapMode)
{
    Qt::TextFlag wrap = Qt::TextFlag::TextDontClip;
    switch (wrapMode) {
    case Union::Properties::TextWrapMode::NoWrap:
    case Union::Properties::TextWrapMode::ManualWrap:
        break;
    case Union::Properties::TextWrapMode::WordWrap:
    case Union::Properties::TextWrapMode::WrapAtWordBoundaryOrAnywhere:
        wrap = Qt::TextFlag::TextWordWrap;
        break;
    case Union::Properties::TextWrapMode::WrapAnywhere:
        wrap = Qt::TextFlag::TextWrapAnywhere;
        break;
    }
    return wrap;
}

QRectF Union::Widgets::backgroundRectangle(const QStyleOption *option, const Union::StylePropertyGroupPtr &properties)
{
    // Shrink the widget rect by the insets
    if (!option) {
        return QRectF();
    }
    QRectF rect = option->rect;
    const auto insets = safePropertyLookup(properties, QMarginsF(), &StylePropertyGroup::layout, &LayoutPropertyGroup::inset, &SizePropertyGroup::toMargins);
    return rect.marginsRemoved(insets);
}

QString Union::Widgets::textFromOption(const QStyleOption *opt)
{
    if (const auto comboBoxOption = qstyleoption_cast<const QStyleOptionComboBox *>(opt)) {
        return comboBoxOption->currentText;
    }

    switch ((QStyleOption::OptionType)opt->type) {
    case QStyleOption::SO_Button:
        if (const auto option = qstyleoption_cast<const QStyleOptionButton *>(opt)) {
            return option->text;
        }
        break;
    case QStyleOption::SO_ToolButton:
        if (const auto option = qstyleoption_cast<const QStyleOptionToolButton *>(opt)) {
            return option->text;
        }
        break;
    case QStyleOption::SO_DockWidget:
        if (const auto option = qstyleoption_cast<const QStyleOptionDockWidget *>(opt)) {
            return option->title;
        }
        break;
    case QStyleOption::SO_Header:
        if (const auto option = qstyleoption_cast<const QStyleOptionHeader *>(opt)) {
            return option->text;
        }
        break;
    case QStyleOption::SO_MenuItem:
        if (const auto option = qstyleoption_cast<const QStyleOptionMenuItem *>(opt)) {
            return option->text;
        }
        break;
    case QStyleOption::SO_ProgressBar:
        if (const auto option = qstyleoption_cast<const QStyleOptionProgressBar *>(opt)) {
            return option->text;
        }
        break;
    case QStyleOption::SO_Tab:
        if (const auto option = qstyleoption_cast<const QStyleOptionTab *>(opt)) {
            return option->text;
        }
        break;
    case QStyleOption::SO_ToolBox:
        if (const auto option = qstyleoption_cast<const QStyleOptionToolBox *>(opt)) {
            return option->text;
        }
        break;
    case QStyleOption::SO_ViewItem:
        if (const auto option = qstyleoption_cast<const QStyleOptionViewItem *>(opt)) {
            return option->text;
        }
        break;
    case QStyleOption::SO_GroupBox:
        if (const auto option = qstyleoption_cast<const QStyleOptionGroupBox *>(opt)) {
            return option->text;
        }
        break;
    default:
        break;
    }
    return QString();
}

QSizeF Union::Widgets::iconSizeFromOption(const QStyleOption *opt)
{
    switch ((QStyleOption::OptionType)opt->type) {
    case QStyleOption::SO_Button:
        if (const auto option = qstyleoption_cast<const QStyleOptionButton *>(opt)) {
            return option->iconSize;
        }
        break;
    case QStyleOption::SO_ToolButton:
        if (const auto option = qstyleoption_cast<const QStyleOptionToolButton *>(opt)) {
            return option->iconSize;
        }
        break;
    case QStyleOption::SO_MenuItem:
        if (const auto option = qstyleoption_cast<const QStyleOptionMenuItem *>(opt)) {
            return QSizeF(option->maxIconWidth, option->maxIconWidth);
        }
        break;
    case QStyleOption::SO_Tab:
        if (const auto option = qstyleoption_cast<const QStyleOptionTab *>(opt)) {
            return option->iconSize;
        }
        break;
    case QStyleOption::SO_ViewItem:
        if (const auto option = qstyleoption_cast<const QStyleOptionViewItem *>(opt)) {
            if (!option->icon.isNull()) {
                return option->decorationSize;
            }
        }
        break;
    case QStyleOption::SO_ComboBox:
        if (const auto option = qstyleoption_cast<const QStyleOptionComboBox *>(opt)) {
            return option->iconSize;
        }
        break;
    default:
        break;
    }
    return QSizeF(-1, -1);
}

QRectF Union::Widgets::centerRect(const QRectF &rect, qreal width, qreal height)
{
    return {rect.left() + (rect.width() - width) / 2, rect.top() + (rect.height() - height) / 2, width, height};
}

// Find a matching icon size for the given size
QSize Union::Widgets::iconSizeForSize(QSizeF size, const QIcon &icon)
{
    if (icon.isNull()) {
        return size.toSize();
    }

    auto availableSizes = icon.availableSizes();
    if (availableSizes.isEmpty()) {
        return icon.actualSize(size.toSize());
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
        return icon.actualSize(size.toSize());
    } else {
        return *smallest;
    }
}