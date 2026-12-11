// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "TabBarElement.h"

#include <QTabBar>

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static TypeMapping::Registration tabBarRegistration{[] {
    TypeMapping::registerWidgetToElement<TabBarElement, QTabBar>();
    TypeMapping::registerFallbackElement<TabBarElement,
                                         QStyle::PrimitiveElement,
                                         QStyle::PE_FrameTabBarBase,
                                         QStyle::PE_IndicatorTabTearLeft,
                                         QStyle::PE_IndicatorTabTearRight>();

    TypeMapping::registerFallbackElement<TabBarElement,
                                         QStyle::SubElement,
                                         QStyle::SE_TabBarScrollLeftButton,
                                         QStyle::SE_TabBarScrollRightButton,
                                         QStyle::SE_TabBarTearIndicatorLeft,
                                         QStyle::SE_TabBarTearIndicatorRight>();
    TypeMapping::registerFallbackElement<TabBarElement,
                                         QStyle::PixelMetric,
                                         QStyle::PM_TabBarScrollButtonWidth,
                                         QStyle::PM_TabBarBaseHeight,
                                         QStyle::PM_TabBarIconSize,
                                         QStyle::PM_TabCloseIndicatorWidth,
                                         QStyle::PM_TabCloseIndicatorHeight,
                                         QStyle::PM_TabBarTabShiftHorizontal,
                                         QStyle::PM_TabBarTabShiftVertical,
                                         QStyle::PM_TabBarTabOverlap,
                                         QStyle::PM_TabBarBaseOverlap>();
    TypeMapping::registerFallbackElement<TabBarElement,
                                         QStyle::StyleHint,
                                         QStyle::SH_TabBar_CloseButtonPosition,
                                         QStyle::SH_TabBar_SelectMouseType,
                                         QStyle::SH_TabBar_AllowWheelScrolling,
                                         QStyle::SH_TabBar_PreferNoArrows,
                                         QStyle::SH_TabBar_Alignment,
                                         QStyle::SH_TabBar_ElideMode>();
}};

TabBarElement::TabBarElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void TabBarElement::setTabDirection(TabElement::Direction direction)
{
    m_direction = direction;
}

void TabBarElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementString::TabBar);

    if (auto tabbar = qobject_cast<QTabBar *>(widget())) {
        m_immutable = tabbar->documentMode() && !tabbar->tabsClosable() && !tabbar->isMovable() && tabbar->expanding();
        e->setHint(u"immutable"_s, m_immutable);
    }

    if (auto tab = findTabElement(option)) {
        tab->setDirection(m_direction);
        tab->setImmutable(m_immutable);
        tab->update(option);
        return;
    }

    const auto tabOption = qstyleoption_cast<const QStyleOptionTab *>(option);
    if (tabOption && tabOption->tabIndex >= 0) {
        auto tab = std::make_shared<TabElement>(style(), widget());
        m_tabElements.insert(tabOption->tabIndex, tab);
        tab->setDirection(m_direction);
        tab->setImmutable(m_immutable);
        tab->update(option);
        return;
    }

    const auto tabBarOption = qstyleoption_cast<const QStyleOptionTabBarBase *>(option);
    if (!tabBarOption) {
        return AbstractElement::update(option);
    }

    m_direction = TabElement::shapeToDirection(tabBarOption->shape);
    auto directionEnum = QMetaEnum::fromType<TabElement::Direction>();
    e->setAttribute(u"direction"_s, QString::fromLocal8Bit(directionEnum.valueToKey(quint64(m_direction))));

    AbstractElement::update(option);
}

bool TabBarElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    if (auto primitive = std::get_if<QStyle::PrimitiveElement>(&what); primitive) {
        switch (*primitive) {
        case QStyle::PE_FrameTabBarBase: {
            UnionPainter unionPainter(painter, properties());
            auto r = rect();
            if (option) {
                // Normally we don't use the styleoption, but in this case we may be called
                // from TabWidget's draw function with a custom rect, so use the option's
                // rect if we have one.
                r = option->rect;
            }
            unionPainter.setRect(r);
            unionPainter.draw();
            return true;
        }
        case QStyle::PE_IndicatorTabTearLeft:
        case QStyle::PE_IndicatorTabTearRight:
            return true;
        default:
            break;
        }
    }

    if (auto tab = findTabElement(option)) {
        return tab->draw(option, painter, what);
    }

    return false;
}

std::optional<QSizeF> TabBarElement::contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    if (contentsType != QStyle::CT_TabBarTab) {
        return std::nullopt;
    }

    auto tab = findTabElement(option);
    if (tab) {
        return tab->contentsSize(option, contentsSizeFromStyle, contentsType);
    }

    return std::nullopt;
}

std::optional<QRectF> Union::Widgets::TabBarElement::subElementRect(const QStyleOption *option, QStyle::SubElement element) const
{
    switch (element) {
    // TODO: Allow customizing positions and sizes for scroll buttons. Right now
    // we match Breeze behavior.
    case QStyle::SE_TabBarScrollLeftButton: {
        auto w = rect().width(); // - m_righ;
        auto h = rect().height();
        if (m_direction == TabElement::Direction::Top || m_direction == TabElement::Direction::Bottom) {
            return QRectF{w - h, 0, h / 2, h};
        } else if (m_direction == TabElement::Direction::Left) {
            return QRectF{0, h - w, w, w / 2};
        } else {
            return QRectF{0, h - w / 2, w, w / 2};
        }
    }
    case QStyle::SE_TabBarScrollRightButton: {
        auto w = rect().width();
        auto h = rect().height();
        if (m_direction == TabElement::Direction::Top || m_direction == TabElement::Direction::Bottom) {
            return QRectF{w - h / 2, 0, h / 2, h};
        } else if (m_direction == TabElement::Direction::Left) {
            return QRectF{0, h - w / 2, w, w / 2};
        } else {
            return QRectF{0, h - w, w, w / 2};
        }
    }
    case QStyle::SE_TabBarTearIndicatorLeft:
    case QStyle::SE_TabBarTearIndicatorRight:
        return QRectF{};
    default:
        break;
    }

    if (auto tab = findTabElement(option)) {
        return tab->subElementRect(option, element);
    }

    return std::nullopt;
}

std::optional<qreal> TabBarElement::pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_TabBarScrollButtonWidth:
        if (m_direction == TabElement::Direction::Top || m_direction == TabElement::Direction::Bottom) {
            return rect().height() / 2;
        } else {
            return rect().width() / 2;
        }
    case QStyle::PM_TabBarBaseHeight:
        return propertyWrapper().height();
    case QStyle::PM_TabBarIconSize:
    // TODO: Find a better way to get the sizes of close buttons. Will require
    // custom querying for close button elements.
    case QStyle::PM_TabCloseIndicatorWidth:
    case QStyle::PM_TabCloseIndicatorHeight:
        return propertyWrapper().iconSize().width();
    case QStyle::PM_TabBarTabShiftHorizontal:
    case QStyle::PM_TabBarTabShiftVertical:
    case QStyle::PM_TabBarTabOverlap:
    case QStyle::PM_TabBarBaseOverlap:
    case QStyle::PM_DefaultFrameWidth:
        return 0;
    default:
        break;
    }

    if (auto tab = findTabElement(option)) {
        return tab->pixelMetric(option, pixelMetric);
    }

    return std::nullopt;
}

std::optional<int> TabBarElement::styleHint([[maybe_unused]] const QStyleOption *option, QStyle::StyleHint styleHint) const
{
    switch (styleHint) {
    case QStyle::SH_TabBar_CloseButtonPosition:
        return QTabBar::RightSide;
    case QStyle::SH_TabBar_SelectMouseType:
        return QEvent::MouseButtonPress;
    case QStyle::SH_TabBar_AllowWheelScrolling:
        return true;
    case QStyle::SH_TabBar_PreferNoArrows:
        return false;
    case QStyle::SH_TabBar_Alignment:
        return toQtHorizontalAlignment(safePropertyLookup(properties(),
                                                          Alignment::Start,
                                                          &StylePropertyGroup::layout,
                                                          &LayoutPropertyGroup::alignment,
                                                          &AlignmentPropertyGroup::horizontal));
    case QStyle::SH_TabBar_ElideMode:
        return toQtElideMode(safePropertyLookup(properties(), Union::Properties::TextElide::Right, &StylePropertyGroup::text, &TextPropertyGroup::elide));
    default:
        break;
    }
    return std::nullopt;
}

std::optional<QIcon> TabBarElement::standardPixmap([[maybe_unused]] const QStyleOption *option, QStyle::StandardPixmap pixmap) const
{
    switch (pixmap) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
    case QStyle::SP_TabScrollLeftButton:
    case QStyle::SP_TabScrollRightButton:
    case QStyle::SP_TabScrollUpButton:
    case QStyle::SP_TabScrollDownButton:
        // Explicitly return a null icon so that Qt will use the arrow types rather than the
        // buttons, which is properly handled by our ToolButton element.
        return QIcon{};
#endif
    default:
        break;
    }

    return std::nullopt;
}

std::shared_ptr<TabElement> TabBarElement::findTabElement(const QStyleOption *option) const
{
    if (!option) {
        return nullptr;
    }

    if (auto tabOption = qstyleoption_cast<const QStyleOptionTab *>(option); tabOption) {
        return m_tabElements.value(tabOption->tabIndex, nullptr);
    }

    auto buttonWidget = qobject_cast<QWidget *>(option->styleObject);
    if (!buttonWidget) {
        return nullptr;
    }

    if (m_tabCloseButtons.contains(buttonWidget)) {
        return m_tabCloseButtons.value(buttonWidget);
    }

    auto tabBar = qobject_cast<QTabBar *>(widget());
    for (int i = 0; i < tabBar->count(); ++i) {
        if (tabBar->tabButton(i, QTabBar::RightSide) == buttonWidget) {
            auto tabElement = m_tabElements.value(i);
            if (tabElement) {
                m_tabCloseButtons.insert(buttonWidget, tabElement);
                return tabElement;
            }
        }
    }

    return nullptr;
}
