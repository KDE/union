// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "TabElement.h"

#include "IconSubElement.h"
#include "IndicatorSubElement.h"
#include "TextSubElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static TypeMapping::Registration tabRegistration{[] {
    TypeMapping::registerFallbackElement<TabElement, QStyle::PrimitiveElement, QStyle::PE_IndicatorTabClose>();
    TypeMapping::registerFallbackElement<TabElement, QStyle::ControlElement, QStyle::CE_TabBarTab, QStyle::CE_TabBarTabShape, QStyle::CE_TabBarTabLabel>();
    TypeMapping::registerFallbackElement<TabElement, QStyle::SubElement, QStyle::SE_TabBarTabText, QStyle::SE_TabBarTabRightButton>();
    TypeMapping::registerFallbackElement<TabElement, QStyle::PixelMetric, QStyle::PM_TabBarTabHSpace, QStyle::PM_TabBarTabVSpace>();
    TypeMapping::registerFallbackElement<TabElement, QStyle::ContentsType, QStyle::CT_TabBarTab>();
    TypeMapping::registerFallbackElement<TabElement, QStyle::StandardPixmap, QStyle::SP_TabCloseButton>();
}};

TabElement::TabElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void TabElement::setImmutable(bool immutable)
{
    m_isImmutable = immutable;
}

void Union::Widgets::TabElement::setDirection(Direction direction)
{
    m_direction = direction;
}

void TabElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementNames::Tab);

    e->setHint(u"immutable"_s, m_isImmutable);

    auto directionEnum = QMetaEnum::fromType<Direction>();
    e->setAttribute(u"direction"_s, QString::fromLocal8Bit(directionEnum.valueToKey(quint64(m_direction))));

    if (!m_iconElement) {
        m_iconElement = emplaceChildElement<IconSubElement>(style(), widget());
        m_iconElement->setVisible(false);
    }

    if (!m_indicatorElement) {
        m_indicatorElement = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::CloseButton);
        if (auto tabBar = qobject_cast<QTabBar *>(widget())) {
            m_indicatorElement->setVisible(tabBar->tabsClosable());
        }
    }

    if (!option) {
        return AbstractElement::update(option);
    }

    auto tabOption = qstyleoption_cast<const QStyleOptionTab *>(option);
    if (tabOption) {
        withFirstChild<TextSubElement>(!tabOption->text.isEmpty(), [&](auto element) {
            element->setText(tabOption->text);
        });

        m_iconElement->setIcon(tabOption->icon);
        m_iconElement->setSize(tabOption->iconSize);
        if (tabOption->icon.isNull()) {
            m_iconElement->setVisible(false);
        } else {
            m_iconElement->resetVisible();
        }

        e->setHint(u"first"_s, tabOption->position == QStyleOptionTab::Beginning);
        e->setHint(u"last"_s, tabOption->position == QStyleOptionTab::End);

        m_leftButtonSize = tabOption->leftButtonSize;
        m_rightButtonSize = tabOption->rightButtonSize;
    } else {
        if (m_indicatorElement) {
            m_indicatorElement->element()->setStates(states(option));
            m_indicatorElement->update(option);
            m_indicatorElement->resetVisible();
            return;
        }
    }

    AbstractElement::update(option);
}

void TabElement::doLayout()
{
    auto l = layout();
    auto r = rect();
    if (m_direction == Direction::Top || m_direction == Direction::Bottom) {
        l.update(this);
    } else {
        r = QRectF{r.x(), r.y(), r.height(), r.width()};
        l.update(this, r);
    }
}

bool TabElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    // Rotate the painter if needed, remember to restore after
    // TODO: Tab buttons have some issues with shadows on vertical tabs
    // The effect painter gets upset at saveAndRotatePainter
    auto saveAndRotatePainter = [this](QPainter *painter) {
        painter->save();

        if (m_direction == Direction::Top || m_direction == Direction::Bottom) {
            return;
        }

        auto tabRect = rect();
        qreal newX = 0.0;
        qreal newY = 0.0;
        qreal rotation = 0.0;

        if (m_direction == Direction::Right) {
            newX = tabRect.width() + tabRect.y();
            newY = tabRect.y();
            rotation = 90;
        } else {
            newX = -tabRect.y();
            newY = tabRect.y() + tabRect.height();
            rotation = -90;
        }
        QTransform m = QTransform::fromTranslate(newX, newY);
        m.rotate(rotation);
        painter->setTransform(m, true);
    };

    bool handled = false;

    /* clang-format off */
    std::visit(overloaded {
        [](std::nullopt_t) { },
        [](QStyle::ComplexControl) { },
        [&](QStyle::ControlElement controlElement) {
            switch (controlElement) {
            case QStyle::CE_TabBarTab: {
                drawBackground(painter);
                saveAndRotatePainter(painter);
                // Skip painting the indicator, as it is handled by PE_IndicatorTabClose below.
                drawChildren<IconSubElement>(option, painter);
                drawChildren<TextSubElement>(option, painter);
                painter->restore();
                handled = true;
                break;
            }
            case QStyle::CE_TabBarTabShape:
                drawBackground(painter);
                handled = true;
                break;
            case QStyle::CE_TabBarTabLabel:
                saveAndRotatePainter(painter);
                drawChildren<IconSubElement>(option, painter);
                drawChildren<TextSubElement>(option, painter);
                painter->restore();
                handled = true;
                break;
            default:
                break;
            }
        },
        [&](QStyle::PrimitiveElement primitive) {
            if (primitive == QStyle::PE_IndicatorTabClose) {
                auto indicator = firstChildOfType<IndicatorSubElement>();
                if (!indicator) {
                    return;
                }

                // We get a painter in indicator coordinates for painting the indicator, but
                // the indicator's rect is in tabbar coordinates. This means we need to adjust
                // drawing to account for the translation by using 0 as position.
                // We also need to handle rotation of the painter, but slightly differently from
                // saveAndRotatePainter as we need to just rotate around the center.
                painter->save();
                auto indicatorSize = indicator->rect().size();
                if (m_direction == Direction::Left || m_direction == Direction::Right) {
                    painter->translate(indicatorSize.width() / 2, indicatorSize.height() / 2);
                    if (m_direction == Direction::Left) {
                        painter->rotate(-90);
                    } else if (m_direction == Direction::Right) {
                        painter->rotate(90);
                    }
                    painter->translate(-indicatorSize.width() / 2, -indicatorSize.height() / 2);
                }

                indicator->drawAtRect(painter, QRectF{QPointF{0, 0}, indicatorSize});
                painter->restore();
                handled = true;
            }
        }
    }, what);
    /* clang-format on */

    return handled;
}

std::optional<QSizeF>
TabElement::contentsSize([[maybe_unused]] const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    if (contentsType != QStyle::CT_TabBarTab) {
        return std::nullopt;
    }

    // QTabBar adds hardcoded spacing between elements. First thing we need to do
    // is replace that with the actual spacing we use.
    auto hardcodedSpacing = 0;
    const auto spacing = propertyWrapper().spacing();
    auto actualSpacing = 0;
    if (!m_leftButtonSize.isEmpty()) {
        hardcodedSpacing += 4;
        actualSpacing += spacing;
    }
    if (!m_rightButtonSize.isEmpty()) {
        hardcodedSpacing += 4;
        actualSpacing += spacing;
    }
    if (auto icon = firstChildOfType<IconSubElement>()) {
        if (icon->isVisible()) {
            hardcodedSpacing += 4;
            actualSpacing += spacing;
        }
    }

    if (m_direction == Direction::Top || m_direction == Direction::Bottom) {
        contentsSizeFromStyle.rwidth() += actualSpacing - hardcodedSpacing;
    } else {
        contentsSizeFromStyle.rheight() += actualSpacing - hardcodedSpacing;
    }

    return propertyWrapper().adjustSize(contentsSizeFromStyle, true);
}

std::optional<QRectF> TabElement::subElementRect([[maybe_unused]] const QStyleOption *option, QStyle::SubElement element) const
{
    switch (element) {
    case QStyle::SE_TabBarTabText: {
        auto text = firstChildOfType<TextSubElement>();
        if (text) {
            return text->rect();
        }
        break;
    }
    case QStyle::SE_TabBarTabRightButton: {
        auto indicator = firstChildOfType<IndicatorSubElement>();
        if (indicator) {
            auto r = indicator->rect();
            auto tabRect = rect();
            switch (m_direction) {
            case Direction::Top:
            case Direction::Bottom:
                return r;
            case Direction::Left: {
                qreal x = r.y() - tabRect.y();
                qreal y = (tabRect.height() - r.x() - r.height()) + tabRect.y();
                r.moveTopLeft(QPointF{x, y});
                return r;
            }
            case Direction::Right:
                qreal x = r.y() - tabRect.y();
                qreal y = r.x() + tabRect.y();
                r.moveTopLeft(QPointF{x, y});
                return r;
            }
        }
        break;
    }
    default:
        break;
    }

    return std::nullopt;
}

Union::Element::States TabElement::states(const QStyleOption *option) const
{
    auto states = AbstractElement::states(option);
    states.setFlag(Union::Element::State::Highlighted, false);
    states.setFlag(Union::Element::State::Checked, option->state.testFlag(QStyle::State_Selected));
    return states;
}

std::optional<qreal> TabElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_TabBarTabHSpace:
        return propertyWrapper().averageHPadding() * 2;
    case QStyle::PM_TabBarTabVSpace:
        return propertyWrapper().averageVPadding() * 2;
    case QStyle::PM_TabCloseIndicatorWidth:
        if (m_indicatorElement) {
            return m_indicatorElement->propertyWrapper().width();
        }
        break;
    case QStyle::PM_TabCloseIndicatorHeight:
        if (m_indicatorElement) {
            return m_indicatorElement->propertyWrapper().height();
        }
        break;
    case QStyle::PM_TabBarIconSize:
    case QStyle::PM_SmallIconSize:
        if (m_iconElement) {
            return m_iconElement->propertyWrapper().maximumDimension();
        }
        break;
    default:
        break;
    }
    return std::nullopt;
}

std::optional<QIcon> TabElement::standardPixmap([[maybe_unused]] const QStyleOption *option, QStyle::StandardPixmap pixmap) const
{
    if (pixmap == QStyle::SP_TabCloseButton) {
        if (auto indicator = firstChildOfType<IndicatorSubElement>()) {
            return style()->unionIcon(indicator->properties(), u"dialog-close"_s);
        }
    }
    return std::nullopt;
}
