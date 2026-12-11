// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "ToolBarElement.h"

#include <QToolBar>

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static TypeMapping::Registration toolBarRegistration{[] {
    TypeMapping::registerWidgetToElement<ToolBarElement, QToolBar>();
    TypeMapping::registerFallbackElement<ToolBarElement, QStyle::ControlElement, QStyle::CE_ToolBar>();
    TypeMapping::registerFallbackElement<ToolBarElement,
                                         QStyle::PrimitiveElement,
                                         QStyle::PE_PanelToolBar,
                                         QStyle::PE_IndicatorToolBarHandle,
                                         QStyle::PE_IndicatorToolBarSeparator>();
    TypeMapping::registerFallbackElement<ToolBarElement, QStyle::SubElement, QStyle::SE_ToolBarHandle>();
    TypeMapping::registerFallbackElement<ToolBarElement,
                                         QStyle::PixelMetric,
                                         QStyle::PM_ToolBarSeparatorExtent,
                                         QStyle::PM_ToolBarFrameWidth,
                                         QStyle::PM_ToolBarHandleExtent,
                                         QStyle::PM_ToolBarExtensionExtent,
                                         QStyle::PM_ToolBarItemSpacing,
                                         QStyle::PM_ToolBarItemMargin,
                                         QStyle::PM_ToolBarIconSize>();
}};

ToolBarElement::ToolBarElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void ToolBarElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementString::ToolBar);

    auto toolBarOption = qstyleoption_cast<const QStyleOptionToolBar *>(option);
    if (!toolBarOption) {
        return AbstractElement::update(option);
    }

    e->setHint(u"header"_s, toolBarOption->toolBarArea == Qt::TopToolBarArea);
    e->setHint(u"footer"_s, toolBarOption->toolBarArea == Qt::BottomToolBarArea);
    e->setHint(u"left"_s, toolBarOption->toolBarArea == Qt::LeftToolBarArea);
    e->setHint(u"right"_s, toolBarOption->toolBarArea == Qt::RightToolBarArea);

    AbstractElement::update(option);
}

bool ToolBarElement::draw([[maybe_unused]] const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    /* clang-format off */
    bool handled = false;
    std::visit(overloaded {
        [](std::nullopt_t) { },
        [](QStyle::ComplexControl) { },
        [&](QStyle::ControlElement controlElement) {
            if (controlElement == QStyle::CE_ToolBar) {
                drawBackground(painter);
                handled = true;
            }
        },
        [&](QStyle::PrimitiveElement primitive) {
            switch (primitive) {
            case QStyle::PE_PanelToolBar:
                drawBackground(painter);
                handled = true;
                break;
            case QStyle::PE_IndicatorToolBarHandle:
                handled = true;
                break;
            case QStyle::PE_IndicatorToolBarSeparator:
                handled = true;
                break;
            default:
                break;
            }
        }
    }, what);
    return handled;
    /* clang-format off */
}

std::optional<QRectF> Union::Widgets::ToolBarElement::subElementRect([[maybe_unused]] const QStyleOption *option, QStyle::SubElement subElement) const
{
    switch (subElement) {
    case QStyle::SE_ToolBarHandle:
        return QRectF{};
    default:
        break;
    }

    return std::nullopt;
}

std::optional<qreal> ToolBarElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_ToolBarSeparatorExtent:
        // TODO Toolbar separators
        // return extent(m_separatorProperties);
        break;
    case QStyle::PM_ToolBarFrameWidth:
        return propertyWrapper().averageBorderSize();
    case QStyle::PM_ToolBarHandleExtent:
        // TODO Toolbar handle
        // return extent(m_handleProperties);
        break;
    case QStyle::PM_ToolBarExtensionExtent:
        // TODO Toolbar extension (whatever that is?)
        // return extent(m_extensionProperties);
        break;
    case QStyle::PM_ToolBarItemSpacing:
        return propertyWrapper().spacing();
    case QStyle::PM_ToolBarItemMargin:
        return propertyWrapper().averagePadding();
    case QStyle::PM_ToolBarIconSize:
        return propertyWrapper().iconSize().width();
    default:
        break;
    }
    return std::nullopt;
}

// QRectF ToolBarElement::handleSeparatorRect(qreal extent) const
// {
//     if (!option) {
//         return QRectF();
//     }
//     QRectF rect = option->rect;
//     if (m_toolBarOption) {
//         switch (m_toolBarOption->toolBarArea) {
//         case Qt::LeftToolBarArea:
//         case Qt::RightToolBarArea:
//         case Qt::ToolBarArea_Mask:
//         case Qt::NoToolBarArea:
//             rect = centerRect(rect, rect.width(), extent);
//             break;
//         case Qt::TopToolBarArea:
//         case Qt::BottomToolBarArea:
//             rect = centerRect(rect, extent, rect.height());
//             break;
//         }
//     } else {
//         if (rect.height() > rect.width()) {
//             rect = centerRect(rect, extent, rect.height());
//         } else {
//             rect = centerRect(rect, rect.width(), extent);
//         }
//     }
//     return rect;
// }

// void ToolBarElement::drawHandle(QPainter *painter) const
// {
//     if (m_isValid && option && m_handleProperties) {
//         UnionPainter unionPainter(painter, m_handleProperties);
//         unionPainter.setRect(handleSeparatorRect(extent(m_handleProperties)));
//         unionPainter.draw();
//     }
// }
//
// void ToolBarElement::drawSeparator(QPainter *painter) const
// {
//     if (m_isValid && option && m_separatorProperties) {
//         UnionPainter unionPainter(painter, m_separatorProperties);
//         unionPainter.setRect(handleSeparatorRect(extent(m_separatorProperties)));
//         unionPainter.draw();
//     }
// }

// qreal ToolBarElement::extent(Union::StylePropertyGroupPtr properties) const
// {
//     if (m_isValid && m_toolBarOption && properties) {
//         switch (m_toolBarOption->toolBarArea) {
//         case Qt::LeftToolBarArea:
//         case Qt::RightToolBarArea:
//             return width(properties);
//         case Qt::TopToolBarArea:
//         case Qt::BottomToolBarArea:
//             return height(properties);
//         default:
//             return 0;
//             break;
//         }
//     }
//     if (properties) {
//         return width(properties);
//     }
//     return 0;
// }
