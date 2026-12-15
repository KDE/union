// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "TabWidgetElement.h"

#include <QTabWidget>

#include "TabBarElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration tabWidgetRegistration{[] {
    TypeMapping::registerWidgetToElement<TabWidgetElement, QTabWidget>();
    TypeMapping::registerFallbackElement<TabWidgetElement, QStyle::PrimitiveElement, QStyle::PE_FrameTabWidget>();
    TypeMapping::registerFallbackElement<TabWidgetElement,
                                         QStyle::SubElement,
                                         QStyle::SE_TabWidgetTabBar,
                                         QStyle::SE_TabWidgetTabPane,
                                         QStyle::SE_TabWidgetTabContents,
                                         QStyle::SE_TabWidgetLayoutItem,
                                         QStyle::SE_TabWidgetLeftCorner,
                                         QStyle::SE_TabWidgetRightCorner>();
    TypeMapping::registerFallbackElement<TabWidgetElement, QStyle::PixelMetric, QStyle::PM_TabBarBaseHeight, QStyle::PM_TabBarBaseOverlap>();
    TypeMapping::registerFallbackElement<TabWidgetElement, QStyle::ContentsType, QStyle::CT_TabWidget>();
}};

TabWidgetElement::TabWidgetElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void TabWidgetElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementString::TabWidget);

    const auto tabWidgetOption = qstyleoption_cast<const QStyleOptionTabWidgetFrame *>(option);
    if (!tabWidgetOption) {
        return AbstractElement::update(option);
    }

    m_tabDirection = TabElement::shapeToDirection(tabWidgetOption->shape);
    auto directionEnum = QMetaEnum::fromType<TabElement::Direction>();
    e->setAttribute(u"direction"_s, QString::fromLocal8Bit(directionEnum.valueToKey(quint64(m_tabDirection))));

    if (auto tabWidget = qobject_cast<QTabWidget *>(widget()); tabWidget && tabWidget->tabBar()) {
        e->setHint(u"without-tabbar"_s, !tabWidget->tabBar()->isVisible());

        auto tabBarElement = qobject_pointer_cast<TabBarElement>(style()->element(tabWidget->tabBar(), nullptr));
        if (tabBarElement) {
            tabBarElement->setTabDirection(m_tabDirection);
        }
    }

    e->setHint(u"frameless"_s, tabWidgetOption->lineWidth == 0);

    m_tabBarSize = tabWidgetOption->tabBarSize;
    m_leftCornerSize = tabWidgetOption->leftCornerWidgetSize;
    m_rightCornerSize = tabWidgetOption->rightCornerWidgetSize;

    return AbstractElement::update(option);
}

bool TabWidgetElement::draw([[maybe_unused]] const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    if (auto primitive = std::get_if<QStyle::PrimitiveElement>(&what); primitive && *primitive == QStyle::PE_FrameTabWidget) {
        // For some obscure reason, QTabBar has a property that determines if it should be drawing a background or
        // not. This property is forced off for QTabWidget unless documentMode is true. This means that nothing draws a
        // background for a QTabWidget that's not in documentMode, which is inconsistent and annoying. So what we do
        // here is that we tell Qt that the entire tab widget needs to be drawn and then manually call into the
        // TabBarElement of the tab bar to draw the background.
        if (auto tw = qobject_cast<QTabWidget *>(widget()); tw && tw->tabBar()) {
            if (auto tabBarElement = style()->element(tw->tabBar(), nullptr)) {
                QStyleOptionTabBarBase option;
                auto tabBarRect = subElementRect(nullptr, QStyle::SE_TabWidgetTabBar).value_or(QRectF{});
                if (m_tabDirection == TabElement::Direction::Top || m_tabDirection == TabElement::Direction::Bottom) {
                    tabBarRect.setWidth(rect().width());
                } else {
                    tabBarRect.setHeight(rect().height());
                }
                option.rect = tabBarRect.toRect();
                tabBarElement->draw(&option, painter, QStyle::PE_FrameTabBarBase);
            }
        }

        UnionPainter unionPainter(painter, properties());
        auto frameRect = subElementRect(nullptr, QStyle::SE_TabWidgetTabContents).value_or(rect());
        frameRect = frameRect.marginsAdded(propertyWrapper().padding());
        unionPainter.setRect(frameRect);
        unionPainter.draw();
        return true;
    }

    return false;
}

std::optional<QRectF> TabWidgetElement::subElementRect([[maybe_unused]] const QStyleOption *option, QStyle::SubElement element) const
{
    const QRectF r = rect();
    QRectF cornerRect;
    switch (element) {
    case QStyle::SE_TabWidgetTabBar: {
        auto tabBarRect = rect();
        tabBarRect.setSize(m_tabBarSize);
        qreal maxWidth = rect().width() - m_leftCornerSize.width() - m_rightCornerSize.width();
        switch (m_tabDirection) {
        case TabElement::Direction::Top:
            tabBarRect.moveLeft(m_leftCornerSize.width());
            tabBarRect.setWidth(std::min(m_tabBarSize.width(), maxWidth));
            break;
        case TabElement::Direction::Left:
            tabBarRect.setHeight(std::min(rect().height(), m_tabBarSize.height()));
            break;
        case TabElement::Direction::Bottom:
            tabBarRect.moveBottom(r.bottom());
            tabBarRect.moveLeft(m_leftCornerSize.width());
            tabBarRect.setWidth(std::min(m_tabBarSize.width(), maxWidth));
            break;
        case TabElement::Direction::Right:
            tabBarRect.moveRight(r.right());
            tabBarRect.setHeight(std::min(rect().height(), m_tabBarSize.height()));
            break;
        }
        return tabBarRect;
    }
    case QStyle::SE_TabWidgetTabPane:
        // This includes the tabbar area, see above for why.
        return r;
    case QStyle::SE_TabWidgetTabContents: {
        auto r = rect();
        switch (m_tabDirection) {
        case TabElement::Direction::Top:
            r = QRectF{0.0, m_tabBarSize.height(), r.width(), r.height() - m_tabBarSize.height()};
            break;
        case TabElement::Direction::Bottom:
            r = QRectF{0.0, 0.0, r.width(), r.height() - m_tabBarSize.height()};
            break;
        case TabElement::Direction::Left:
            r = QRectF{m_tabBarSize.width(), 0.0, r.width() - m_tabBarSize.width(), r.height()};
            break;
        case TabElement::Direction::Right:
            r = QRectF{0.0, m_tabBarSize.height(), r.width() - m_tabBarSize.width(), r.height()};
            break;
        }
        return r.marginsRemoved(propertyWrapper().padding());
    }
    case QStyle::SE_TabWidgetLayoutItem:
        return r;

    case QStyle::SE_TabWidgetLeftCorner:
        cornerRect = QRectF{QPointF{0, 0}, m_leftCornerSize};
        cornerRect.moveLeft(r.left());
        break;

    case QStyle::SE_TabWidgetRightCorner:
        cornerRect = QRectF{QPointF{0, 0}, m_rightCornerSize};
        cornerRect.moveRight(r.right());
        break;

    default:
        return std::nullopt;
    }

    // expand height to tabBarSize, if needed, to make sure base is properly rendered
    cornerRect.setHeight(std::max(cornerRect.height(), m_tabBarSize.height()));

    switch (m_tabDirection) {
    case TabElement::Direction::Top:
        cornerRect.moveTop(r.top());
        break;
    case TabElement::Direction::Bottom:
        cornerRect.moveBottom(r.bottom());
        break;
    default:
        // Hide corner buttons for vertical tabs, Qt does not support them.
        cornerRect = QRectF{};
        break;
    }

    cornerRect = style()->visualRect(direction(), r, cornerRect);
    return cornerRect;
}

std::optional<qreal> TabWidgetElement::pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_DefaultFrameWidth:
        return propertyWrapper().averageBorderSize();
    case QStyle::PM_TabBarBaseHeight:
        if (auto tw = qobject_cast<QTabWidget *>(widget()); tw && tw->tabBar()) {
            if (auto tabBarElement = style()->element(tw->tabBar(), nullptr)) {
                return tabBarElement->pixelMetric(option, pixelMetric);
            }
        }
        break;
    case QStyle::PM_TabBarBaseOverlap:
        return 0;
    default:
        break;
    }

    return std::nullopt;
}
