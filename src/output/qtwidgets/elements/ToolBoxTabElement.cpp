// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "ToolBoxTabElement.h"

#include <QToolBox>

#include "IconSubElement.h"
#include "TextSubElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration toolboxRegistration{[] {
    TypeMapping::registerWidgetToElement<ToolBoxTabElement, QToolBox>();
    TypeMapping::
        registerFallbackElement<ToolBoxTabElement, QStyle::ControlElement, QStyle::CE_ToolBoxTabShape, QStyle::CE_ToolBoxTabLabel, QStyle::CE_ToolBoxTab>();
    TypeMapping::registerFallbackElement<ToolBoxTabElement, QStyle::SubElement, QStyle::SE_ToolBoxTabContents>();
}};

ToolBoxTabElement::ToolBoxTabElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
    setFlag(AbstractElementFlag::DrawMnemonics);
}

void ToolBoxTabElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementString::Tab);
    if (const auto toolboxOption = qstyleoption_cast<const QStyleOptionToolBox *>(option)) {
        withFirstChild<IconSubElement>(!toolboxOption->icon.isNull(), [&](auto element) {
            element->setIcon(toolboxOption->icon);
        });
        withFirstChild<TextSubElement>(!toolboxOption->text.isEmpty(), [&](auto element) {
            element->setText(toolboxOption->text);
        });
    }
    AbstractElement::update(option);
}

bool ToolBoxTabElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    bool handled = false;
    std::visit(overloaded{[](std::nullopt_t) { },
                          [](QStyle::ComplexControl) { },
                          [&](QStyle::ControlElement controlElement) {
                              switch (controlElement) {
                              case QStyle::CE_ToolBoxTabShape:
                                  drawBackground(painter);
                                  handled = true;
                                  break;
                              case QStyle::CE_ToolBoxTabLabel:
                                  drawChildren(option, painter);
                                  handled = true;
                                  break;
                              case QStyle::CE_ToolBoxTab:
                                  drawBackground(painter);
                                  drawChildren(option, painter);
                                  handled = true;
                                  break;
                              default:
                                  break;
                              }
                          },
                          [](QStyle::PrimitiveElement) { }},
               what);
    return handled;
}

std::optional<QRectF> ToolBoxTabElement::subElementRect([[maybe_unused]] const QStyleOption *option, QStyle::SubElement element) const
{
    if (element == QStyle::SE_ToolBoxTabContents) {
        return rect();
    }
    return std::nullopt;
}
