// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "BranchElement.h"

#include "IconSubElement.h"
#include <QApplication>

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static OptionToElementRegistration<BranchElement, QStyleOption::SO_Default, QStyleOption::SO_ViewItem> branchOptionRegistration;

BranchElement::BranchElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void BranchElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementString::Branch);
    Union::IdentifierList elementHints;

    if (option) {
        m_hasChildren = option->state.testFlag(QStyle::State_Children);

        if (option->state.testFlag(QStyle::State_Item)) {
            m_itemIsOpen = false;
        }
        if (option->state.testFlag(QStyle::State_Open)) {
            m_itemIsOpen = true;
            elementHints.append(u"expanded"_s);
        }
    }
    e->setHints(elementHints);

    withFirstChild<IconSubElement>(m_hasChildren, [&](auto element) {
        if (m_hasChildren) {
            const auto arrowName = option->direction == Qt::RightToLeft ? u"arrow-left-symbolic"_s : u"arrow-right-symbolic"_s;
            const auto defaultIconName = m_itemIsOpen ? u"arrow-down-symbolic"_s : arrowName;
            element->setIcon(style()->unionIcon(properties(), defaultIconName));
        } else {
            element->setIcon(QIcon());
        }
    });

    AbstractElement::update(option);
}

void BranchElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    std::visit(overloaded{[](std::nullopt_t) { },
                          [](QStyle::ControlElement) { },
                          [](QStyle::ComplexControl) { },
                          [&](QStyle::PrimitiveElement primitive) {
                              switch (primitive) {
                              case QStyle::PE_IndicatorBranch: {
                                  if (m_hasChildren) {
                                      //   drawBackground(painter);
                                      drawChildren(option, painter);
                                  }
                              }
                              default:
                                  break;
                              }
                          }},
               what);
}
