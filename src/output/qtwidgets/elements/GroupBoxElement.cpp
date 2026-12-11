// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "GroupBoxElement.h"

#include <QGroupBox>

#include "IndicatorSubElement.h"
#include "TextSubElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static TypeMapping::Registration groupBoxRegistration{[] {
    TypeMapping::registerWidgetToElement<GroupBoxElement, QGroupBox>();
    TypeMapping::registerFallbackElement<GroupBoxElement, QStyle::ComplexControl, QStyle::CC_GroupBox>();
    TypeMapping::registerFallbackElement<GroupBoxElement, QStyle::PrimitiveElement, QStyle::PE_FrameGroupBox>();
    TypeMapping::registerFallbackElement<GroupBoxElement,
                                         QStyle::SubControl,
                                         QStyle::SC_GroupBoxLabel,
                                         QStyle::SC_GroupBoxContents,
                                         QStyle::SC_GroupBoxCheckBox,
                                         QStyle::SC_GroupBoxFrame>();
    TypeMapping::registerFallbackElement<GroupBoxElement, QStyle::ContentsType, QStyle::CT_GroupBox>();
}};

GroupBoxElement::GroupBoxElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void GroupBoxElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType({ElementString::GroupBox});

    const auto groupOption = qstyleoption_cast<const QStyleOptionGroupBox *>(option);
    if (!groupOption) {
        return AbstractElement::update(option);
    }

    e->setHint(u"flat"_s, groupOption->features.testFlag(QStyleOptionFrame::Flat));
    e->setHint(u"rounded"_s, groupOption->features.testFlag(QStyleOptionFrame::Rounded));

    // This info is only in the widget itself
    m_isCheckable = widget() ? qobject_cast<const QGroupBox *>(widget())->isCheckable() : false;
    withFirstChild<IndicatorSubElement>(m_isCheckable, [](auto) { });

    auto hasText = !groupOption->text.isEmpty() && groupOption->subControls & QStyle::SC_GroupBoxLabel;
    withFirstChild<TextSubElement>(hasText, [&](auto element) {
        element->setText(groupOption->text);
    });

    AbstractElement::update(option);
}

bool GroupBoxElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    /* clang-format off */
    bool handled = false;
    std::visit(overloaded{//
        [](std::nullopt_t) { },
        [](QStyle::ControlElement) { },
        [&](QStyle::ComplexControl cc) {
            switch (cc){
            case QStyle::CC_GroupBox:
                drawBackground(painter);
                drawChildren(option, painter);
                handled = true;
                break;
            default:
                break;
            }
        },
        [&](QStyle::PrimitiveElement primitive) {
            switch (primitive) {
            case QStyle::PE_FrameGroupBox:
                drawBackground(painter, UnionPainter::Parts::FrameOnly);
                handled = true;
            default:
                break;
            }
        }
    }, what);
    return handled;
    /* clang-format on */
}

std::optional<QRectF> GroupBoxElement::subControlRect([[maybe_unused]] const QStyleOption *option, QStyle::SubControl subControl) const
{
    switch (subControl) {
    case QStyle::SC_GroupBoxLabel: {
        if (auto f = firstChildOfType<TextSubElement>()) {
            return f->rect();
        }
        break;
    }
    case QStyle::SC_GroupBoxContents: {
        auto textRect = QRectF();
        if (auto f = firstChildOfType<TextSubElement>()) {
            textRect = f->rect();
        }
        QMarginsF pad = propertyWrapper().padding();
        QRectF frameRect = rect();
        frameRect = frameRect.adjusted(0, textRect.height(), 0, 0);
        frameRect.adjust(0, 0, 0, -pad.bottom());
        // const int fontMetricsHeight = hasText() ? 0 : m_groupBoxOption->fontMetrics.height();
        int indicatorHeight = 0;
        if (m_isCheckable && firstChildOfType<IndicatorSubElement>()) {
            indicatorHeight = firstChildOfType<IndicatorSubElement>()->rect().height();
        }
        const int topMargin = indicatorHeight; // std::max(indicatorHeight, fontMetricsHeight);
        return frameRect.adjusted(pad.left(), pad.top() + topMargin, -pad.bottom(), -pad.right());
    }
    case QStyle::SC_GroupBoxCheckBox: {
        if (m_isCheckable && firstChildOfType<IndicatorSubElement>()) {
            return firstChildOfType<IndicatorSubElement>()->rect();
        } else {
            return QRectF{};
        }
        // TODO: Fix checkable indicators
        // const auto checkItem = m_layoutMap[ElementString::Icon];
        // const auto textItem = m_layoutMap[ElementString::Text];
        // finalRect = checkItem.rect;
        // // Ensure we align on the same level as text
        // if (checkItem.verticalAlignment == textItem.verticalAlignment) {
        //     finalRect.moveCenter(QPointF(finalRect.center().x(), textItem.rect.center().y()));
        // }
        // break;
    }
    case QStyle::SC_GroupBoxFrame: {
        return rect();
    }
    default:
        break;
    }

    return std::nullopt;
}

std::optional<int> GroupBoxElement::styleHint([[maybe_unused]] const QStyleOption *option, QStyle::StyleHint styleHint) const
{
    switch (styleHint) {
    case QStyle::SH_GroupBox_TextLabelColor:
    case QStyle::SH_GroupBox_TextLabelVerticalAlignment:
        return 0;
    default:
        break;
    }

    return std::nullopt;
}

std::optional<qreal> GroupBoxElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric metric) const
{
    switch (metric) {
    case QStyle::PM_LayoutLeftMargin:
        return propertyWrapper().padding().left();
    case QStyle::PM_LayoutRightMargin:
        return propertyWrapper().padding().right();
    case QStyle::PM_LayoutTopMargin:
        return propertyWrapper().padding().top();
    case QStyle::PM_LayoutBottomMargin:
        return propertyWrapper().padding().bottom();
    case QStyle::PM_LayoutHorizontalSpacing:
    case QStyle::PM_LayoutVerticalSpacing:
        return propertyWrapper().spacing();
    // case QStyle::PM_IndicatorWidth:
    //     if (m_isCheckable) {
    //         return firstChildOfType<IndicatorSubElement>()->rect().width();
    //     } else {
    //         return 0;
    //     }
    // case QStyle::PM_IndicatorHeight:
    //     if (m_isCheckable) {
    //         return firstChildOfType<IndicatorSubElement>()->rect().height();
    //     } else {
    //         return 0;
    //     }
    case QStyle::PM_CheckBoxLabelSpacing:
        return propertyWrapper().spacing();
    default:
        break;
    }

    return std::nullopt;
}
