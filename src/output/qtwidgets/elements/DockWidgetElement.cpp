// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "DockWidgetElement.h"

#include <QDockWidget>

#include "TextSubElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static TypeMapping::Registration dockWidgetRegistration{[] {
    TypeMapping::registerWidgetToElement<DockWidgetElement, QDockWidget>();
    TypeMapping::registerFallbackElement<DockWidgetElement, QStyle::ControlElement, QStyle::CE_DockWidgetTitle>();
    TypeMapping::registerFallbackElement<DockWidgetElement,
                                         QStyle::SubElement,
                                         QStyle::SE_DockWidgetTitleBarText,
                                         QStyle::SE_DockWidgetFloatButton,
                                         QStyle::SE_DockWidgetCloseButton>();
    TypeMapping::registerFallbackElement<DockWidgetElement, QStyle::PixelMetric, QStyle::PM_DockWidgetFrameWidth>();
    TypeMapping::registerFallbackElement<DockWidgetElement,
                                         QStyle::StandardPixmap,
                                         QStyle::SP_TitleBarNormalButton,
                                         QStyle::SP_TitleBarCloseButton,
                                         QStyle::SP_DockWidgetCloseButton>();
}};

DockWidgetElement::DockWidgetElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void DockWidgetElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementString::DockWidget);

    const auto dockOption = qstyleoption_cast<const QStyleOptionDockWidget *>(option);
    if (dockOption) {
        withFirstChild<TextSubElement>(!dockOption->title.isEmpty(), [&](auto element) {
            element->setText(dockOption->title);
        });

        if (dockOption->closable) {
            if (!m_closeIndicator) {
                m_closeIndicator = emplaceChildElement<IndicatorSubElement>(style(), widget(), ElementString::CloseButton);
            }
        } else {
            if (m_closeIndicator) {
                removeChildElement(m_closeIndicator);
                m_closeIndicator = nullptr;
            }
        }

        if (dockOption->floatable) {
            if (!m_floatIndicator) {
                m_floatIndicator = emplaceChildElement<IndicatorSubElement>(style(), widget(), ElementString::FloatButton);
            }
        } else {
            if (m_floatIndicator) {
                removeChildElement(m_floatIndicator);
                m_floatIndicator = nullptr;
            }
        }
        if (widget()) {
            if (const auto dock = qobject_cast<const QDockWidget *>(widget()->parentWidget())) {
                // For some reason the dock->dockLocation segfaults if there are no dockWidgetFeatures set
                // so check for that.
                if (!dock->features().testFlag(QDockWidget::NoDockWidgetFeatures)) {
                    e->setHint(u"dock-left"_s, false);
                    e->setHint(u"dock-right"_s, false);
                    e->setHint(u"dock-top"_s, false);
                    e->setHint(u"dock-bottom"_s, false);
                    switch (dock->dockLocation()) {
                    case Qt::LeftDockWidgetArea:
                        e->setHint(u"dock-left"_s, true);
                        break;
                    case Qt::RightDockWidgetArea:
                        e->setHint(u"dock-right"_s, true);
                        break;
                    case Qt::TopDockWidgetArea:
                        e->setHint(u"dock-top"_s, true);
                        break;
                    case Qt::BottomDockWidgetArea:
                        e->setHint(u"dock-bottom"_s, true);
                        break;
                    case Qt::DockWidgetArea_Mask:
                    case Qt::NoDockWidgetArea:
                        break;
                    }
                }
            }
        }
    }
    AbstractElement::update(option);
}

bool DockWidgetElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    if (std::holds_alternative<QStyle::ControlElement>(what)) {
        if (std::get<QStyle::ControlElement>(what) == QStyle::CE_DockWidgetTitle) {
            drawBackground(painter);
            drawChildren<TextSubElement>(option, painter);
            return true;
        }
    }

    return false;
}

std::optional<QRectF> DockWidgetElement::subElementRect([[maybe_unused]] const QStyleOption *option, QStyle::SubElement subElement) const
{
    if (subElement == QStyle::SE_DockWidgetTitleBarText) {
        return visualRect(firstChildOfType<TextSubElement>());
    } else if (subElement == QStyle::SE_DockWidgetFloatButton) {
        return visualRect(m_floatIndicator);
    } else if (subElement == QStyle::SE_DockWidgetCloseButton) {
        return visualRect(m_closeIndicator);
    } else if (subElement == QStyle::SE_DockWidgetIcon) {
        // The styleoption has no icon, yet there is whole thing for an icon? Wtf.
        // Rely on QCommonStyle fallback for now
        return std::nullopt;
    }

    return std::nullopt;
}

std::optional<qreal> DockWidgetElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_DockWidgetFrameWidth:
        return propertyWrapper().averageBorderSize();
    default:
        break;
    }
    return std::nullopt;
}

std::optional<QIcon> DockWidgetElement::standardPixmap([[maybe_unused]] const QStyleOption *option, QStyle::StandardPixmap pixmap) const
{
    switch (pixmap) {
    case QStyle::SP_TitleBarNormalButton:
        if (m_floatIndicator) {
            return style()->unionIcon(m_floatIndicator->properties(), u"window-restore"_s);
        }
        break;
    case QStyle::SP_TitleBarCloseButton:
    case QStyle::SP_DockWidgetCloseButton:
        if (m_closeIndicator) {
            return style()->unionIcon(m_closeIndicator->properties(), u"window-close-symbolic"_s);
        }
        break;
    default:
        break;
    }

    return std::nullopt;
}
