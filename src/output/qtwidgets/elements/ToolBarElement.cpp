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
    TypeMapping::registerFallbackElement<ToolBarElement,
                                         QStyle::StandardPixmap,
                                         QStyle::SP_ToolBarHorizontalExtensionButton,
                                         QStyle::SP_ToolBarVerticalExtensionButton>();
}};

ToolBarElement::ToolBarElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void ToolBarElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementNames::ToolBar);

    auto toolBarOption = qstyleoption_cast<const QStyleOptionToolBar *>(option);
    if (!toolBarOption) {
        return AbstractElement::update(option);
    }
    m_movable = toolBarOption->features.testFlag(QStyleOptionToolBar::ToolBarFeature::Movable);
    e->setHint(u"header"_s, toolBarOption->toolBarArea == Qt::TopToolBarArea);
    e->setHint(u"footer"_s, toolBarOption->toolBarArea == Qt::BottomToolBarArea);
    e->setHint(u"left"_s, toolBarOption->toolBarArea == Qt::LeftToolBarArea);
    e->setHint(u"right"_s, toolBarOption->toolBarArea == Qt::RightToolBarArea);
    e->setHint(u"movable"_s, m_movable);

    if (!m_handle) {
        m_handle = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::Handle);
    }
    if (!m_separator) {
        m_separator = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::Separator);
    }
    if (!m_extension) {
        m_extension = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::Extension);
    }

    AbstractElement::update(option);
}

bool ToolBarElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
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
                if (m_handle && m_movable){
                    m_handle->draw(option, painter);
                }
                handled = true;
                break;
            case QStyle::PE_IndicatorToolBarSeparator:
                if (m_separator && option){
                    m_separator->drawAtRect(painter, option->rect);
                }
                handled = true;
                break;
            default:
                break;
            }
        }
    }, what);
    return handled;
    /* clang-format on */
}

std::optional<QRectF> Union::Widgets::ToolBarElement::subElementRect([[maybe_unused]] const QStyleOption *option, QStyle::SubElement subElement) const
{
    switch (subElement) {
    case QStyle::SE_ToolBarHandle:
        return visualRect(m_handle);
    default:
        break;
    }

    return std::nullopt;
}

std::optional<qreal> ToolBarElement::pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_ToolBarSeparatorExtent:
        return extent(option, m_separator);
    case QStyle::PM_ToolBarFrameWidth:
        return propertyWrapper().averageBorderSize();
    case QStyle::PM_ToolBarHandleExtent:
        return extent(option, m_handle);
    case QStyle::PM_ToolBarExtensionExtent:
        // The button that shows the items that do not fit
        return extent(option, m_extension);
    case QStyle::PM_ToolBarItemSpacing:
        return propertyWrapper().spacing();
    case QStyle::PM_ToolBarItemMargin:
        return propertyWrapper().averagePadding();
    case QStyle::PM_ToolBarIconSize:
        return 0;
    default:
        break;
    }
    return std::nullopt;
}

std::optional<QIcon> ToolBarElement::standardPixmap([[maybe_unused]] const QStyleOption *option, QStyle::StandardPixmap pixmap) const
{
    if (m_extension) {
        switch (pixmap) {
        case QStyle::SP_ToolBarHorizontalExtensionButton:
            return style()->unionIcon(m_extension->properties(), u"arrow-right"_s);
        case QStyle::SP_ToolBarVerticalExtensionButton:
            return style()->unionIcon(m_extension->properties(), u"arrow-left"_s);
        default:
            break;
        }
    }
    return std::nullopt;
}

qreal ToolBarElement::extent(const QStyleOption *option, std::shared_ptr<IndicatorSubElement> subElement) const
{
    if (!subElement) {
        return 0;
    }
    if (auto toolBarOption = qstyleoption_cast<const QStyleOptionToolBar *>(option)) {
        switch (toolBarOption->toolBarArea) {
        case Qt::LeftToolBarArea:
        case Qt::RightToolBarArea:
            return subElement->propertyWrapper().width();
        case Qt::TopToolBarArea:
        case Qt::BottomToolBarArea:
            return subElement->propertyWrapper().height();
        default:
            return 0;
            break;
        }
    }
    return subElement->propertyWrapper().width();
}
