// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "LabelElement.h"

#include <QLabel>

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration labelRegistration{[] {
    TypeMapping::registerWidgetToElement<LabelElement, QLabel>();
}};

LabelElement::LabelElement(const UnionStyle *style, QWidget *widget)
    : FrameElement(style, widget)
{
}

void LabelElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementString::Label);

    AbstractElement::update(option);
}
