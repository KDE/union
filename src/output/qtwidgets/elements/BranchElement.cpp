// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "BranchElement.h"

#include <QApplication>

#include "IconSubElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static TypeMapping::Registration branchRegistration{[] {
    TypeMapping::registerFallbackElement<BranchElement, QStyle::PrimitiveElement, QStyle::PE_IndicatorBranch>();
}};

BranchElement::BranchElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void BranchElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setSubElement(SubElementNames::Branch);

    if (option) {
        m_hasChildren = option->state.testFlag(QStyle::State_Children);

        if (option->state.testFlag(QStyle::State_Item)) {
            m_itemIsOpen = false;
        }
        if (option->state.testFlag(QStyle::State_Open)) {
            m_itemIsOpen = true;
            e->setHint(u"expanded"_s);
        }
    }

    withFirstChild<IconSubElement>(m_hasChildren, [&](auto element) {
        if (m_hasChildren && option) {
            const auto arrowName = option->direction == Qt::RightToLeft ? u"arrow-left-symbolic"_s : u"arrow-right-symbolic"_s;
            const auto defaultIconName = m_itemIsOpen ? u"arrow-down-symbolic"_s : arrowName;
            element->setIcon(style()->unionIcon(properties(), defaultIconName));
        } else {
            element->setIcon(QIcon());
        }
    });

    AbstractElement::update(option);
}

bool BranchElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    // As this element is a subelement, we need a parent for proper context.
    // Otherwise rely on our fallback system.
    if (!parentElement()) {
        return false;
    }
    if (auto primitive = std::get_if<QStyle::PrimitiveElement>(&what); primitive && *primitive == QStyle::PE_IndicatorBranch && m_hasChildren) {
        drawChildren(option, painter);
        return true;
    }
    return false;
}

std::optional<qreal> BranchElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_SmallIconSize:
        if (auto icon = firstChildOfType<IconSubElement>()) {
            return icon->propertyWrapper().maximumDimension();
        }
        break;
    default:
        break;
    }
    return std::nullopt;
}
