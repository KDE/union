// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "HeaderViewElement.h"

#include <QHeaderView>

#include "IconSubElement.h"
#include "IndicatorSubElement.h"
#include "TextSubElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static TypeMapping::Registration headerViewRegistration{[] {
    TypeMapping::registerWidgetToElement<HeaderViewElement, QHeaderView>();
    TypeMapping::registerFallbackElement<HeaderViewElement,
                                         QStyle::ControlElement,
                                         QStyle::CE_Header,
                                         QStyle::CE_HeaderSection,
                                         QStyle::CE_HeaderLabel,
                                         QStyle::CE_HeaderEmptyArea>();
    TypeMapping::registerFallbackElement<HeaderViewElement, QStyle::PrimitiveElement, QStyle::PE_IndicatorHeaderArrow>();
    TypeMapping::registerFallbackElement<HeaderViewElement, QStyle::SubElement, QStyle::SE_HeaderLabel, QStyle::SE_HeaderArrow>();
    TypeMapping::
        registerFallbackElement<HeaderViewElement, QStyle::PixelMetric, QStyle::PM_HeaderMargin, QStyle::PM_HeaderGripMargin, QStyle::PM_HeaderMarkSize>();
    TypeMapping::registerFallbackElement<HeaderViewElement, QStyle::ContentsType, QStyle::CT_HeaderSection>();
}};

HeaderViewElement::HeaderViewElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
    , m_isHorizontal(false)
{
}

void HeaderViewElement::update(const QStyleOption *option)
{
    auto e = element();
    if (!e) {
        e = Union::Element::create();
        e->setType(ElementNames::HeaderViewDelegate);
        setElement(e);
    }

    auto headerOption = qstyleoption_cast<const QStyleOptionHeader *>(option);
    if (!headerOption) {
        return AbstractElement::update(option);
    }

    m_isHorizontal = (headerOption->orientation == Qt::Horizontal);
    m_hasText = !headerOption->text.isEmpty();
    m_hasIcon = !headerOption->icon.isNull();

    e->setHint(u"horizontal"_s, m_isHorizontal);
    e->setHint(u"vertical"_s, !m_isHorizontal);

    // Due to how Breeze style does this, these need to be inverted
    // to follow QtQuick style
    e->setHint(u"sort-ascending"_s, headerOption->sortIndicator == QStyleOptionHeader::SortDown);
    e->setHint(u"sort-descending"_s, headerOption->sortIndicator == QStyleOptionHeader::SortUp);

    withFirstChild<TextSubElement>(m_hasText, [&](auto element) {
        element->setText(headerOption->text);
    });

    withFirstChild<IconSubElement>(m_hasIcon, [&](auto element) {
        element->setIcon(headerOption->icon);
    });

    withFirstChild<IndicatorSubElement>(headerOption->sortIndicator != QStyleOptionHeader::None, [&](auto element) {
        switch (headerOption->sortIndicator) {
        case QStyleOptionHeader::SortUp:
            element->setIcon(style()->unionIcon(element->properties(), u"arrow-down-symbolic"_s));
            break;
        case QStyleOptionHeader::SortDown:
            element->setIcon(style()->unionIcon(element->properties(), u"arrow-up-symbolic"_s));
            break;
        default:
            break;
        }
    });

    AbstractElement::update(option);
}

bool HeaderViewElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    bool handled = false;
    std::visit(overloaded{[](std::nullopt_t) { },
                          [&](QStyle::ControlElement element) {
                              switch (element) {
                              case QStyle::CE_Header:
                                  drawBackground(painter);
                                  drawChildren(option, painter);
                                  handled = true;
                                  break;
                              case QStyle::CE_HeaderSection:
                                  drawBackground(painter);
                                  handled = true;
                                  break;
                              case QStyle::CE_HeaderLabel:
                                  // Headerlabel can be drawn anywhere in custom controls,
                                  // so rely on default behavior for them.
                                  style()->QCommonStyle::drawControl(QStyle::CE_HeaderLabel, option, painter, widget());
                                  handled = true;
                                  break;
                              case QStyle::CE_HeaderEmptyArea:
                                  drawBackground(painter);
                                  handled = true;
                                  break;
                              default:
                                  break;
                              }
                          },
                          [](QStyle::ComplexControl) { },
                          [&](QStyle::PrimitiveElement primitive) {
                              switch (primitive) {
                              case QStyle::PE_IndicatorHeaderArrow:
                                  if (auto indicator = firstChildOfType<IndicatorSubElement>()) {
                                      indicator->draw(option, painter, what);
                                      handled = true;
                                  }
                                  break;
                              default:
                                  break;
                              }
                          }},
               what);
    return handled;
}

std::optional<QRectF> HeaderViewElement::subElementRect([[maybe_unused]] const QStyleOption *option, QStyle::SubElement element) const
{
    QRectF r;
    switch (element) {
    case QStyle::SE_HeaderLabel:
        return visualRect(firstChildOfType<TextSubElement>());
        break;
    case QStyle::SE_HeaderArrow:
        return visualRect(firstChildOfType<IndicatorSubElement>());
        break;
    default:
        break;
    }

    auto boundingRect = rect();
    auto padding = propertyWrapper().padding();

    // Ensure we do not draw outside of the rectangle
    if (r.x() < boundingRect.x() + padding.left()) {
        r.setX(boundingRect.x() + padding.left());
    }

    if (r.width() > boundingRect.width() - padding.right()) {
        r.setWidth(boundingRect.width() - padding.right());
    }

    if (r.isValid()) {
        return UnionStyle::visualRect(direction(), rect(), r);
    } else {
        return std::nullopt;
    }
}

std::optional<QSizeF> HeaderViewElement::contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    auto headerOption = qstyleoption_cast<const QStyleOptionHeader *>(option);
    if (!headerOption) {
        return contentsSizeFromStyle;
    }
    // Copied from Breeze
    const qreal arrowWidth = subElementRect(option, QStyle::SE_HeaderArrow).value_or(QRectF()).width();
    const qreal space = propertyWrapper().width();

    const QSizeF textSize(m_hasText ? headerOption->fontMetrics.size(0, headerOption->text) : QSize());

    QSizeF iconSize;
    if (auto ic = firstChildOfType<IconSubElement>()) {
        iconSize = ic->propertyWrapper().size();
    }

    // contents width
    qreal contentsWidth(0);
    if (m_hasText) {
        contentsWidth += textSize.width();
    }
    if (m_hasIcon) {
        contentsWidth += iconSize.width();
        if (m_hasText) {
            contentsWidth += space;
        }
    }

    // contents height
    qreal contentsHeight(m_hasText ? textSize.height() : headerOption->fontMetrics.height());
    if (m_hasIcon) {
        contentsHeight = std::max(contentsHeight, iconSize.height());
    }

    if (m_isHorizontal && headerOption->sortIndicator != QStyleOptionHeader::None) {
        // also add space for sort indicator
        contentsWidth += arrowWidth + space;
        contentsHeight = std::max(contentsHeight, arrowWidth);
    }

    // update contents size, add margins and return
    const QSizeF size(contentsSizeFromStyle.expandedTo(QSize(contentsWidth, contentsHeight)));
    return AbstractElement::contentsSize(option, size, contentsType);
}

std::optional<qreal> HeaderViewElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_HeaderMargin:
    case QStyle::PM_HeaderGripMargin:
        return propertyWrapper().averagePadding();
    case QStyle::PM_HeaderMarkSize:
        if (auto icon = firstChildOfType<IconSubElement>()) {
            return icon->propertyWrapper().maximumDimension();
        }
        break;
    default:
        break;
    }
    return std::nullopt;
}
