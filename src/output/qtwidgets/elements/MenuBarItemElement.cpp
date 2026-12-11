// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "MenuBarItemElement.h"

#include "IconSubElement.h"
#include "TextSubElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration menuBarItemRegistration{[] {
    TypeMapping::registerFallbackElement<MenuBarItemElement, QStyle::ControlElement, QStyle::CE_MenuBarItem>();
    TypeMapping::registerFallbackElement<MenuBarItemElement, QStyle::ContentsType, QStyle::CT_MenuBarItem>();
}};

MenuBarItemElement::MenuBarItemElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void MenuBarItemElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementString::MenuBarItem);

    auto menuItemOption = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
    if (menuItemOption) {
        withFirstChild<TextSubElement>(!menuItemOption->text.isEmpty(), [&](auto element) {
            element->setText(menuItemOption->text);
        });

        withFirstChild<IconSubElement>(!menuItemOption->icon.isNull(), [&](auto element) {
            element->setIcon(menuItemOption->icon);
        });
    }

    AbstractElement::update(option);
}

bool MenuBarItemElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    if (auto controlElement = std::get_if<QStyle::ControlElement>(&what); *controlElement == QStyle::CE_MenuBarItem) {
        drawBackground(painter);
        drawChildren(option, painter, what);
        return true;
    }

    return false;
}
