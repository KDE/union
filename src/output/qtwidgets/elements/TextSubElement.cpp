// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#include "TextSubElement.h"

using namespace Union::Widgets;
using namespace Union::Properties;

TextSubElement::TextSubElement(const UnionStyle *style, QWidget *widget, const QString &subElement)
    : AbstractElement(style, widget)
    , m_subElement(subElement)
{
    setFlag(AbstractElementFlag::SubElement);
    setFlag(AbstractElementFlag::DrawMnemonics);
}

QString TextSubElement::text() const
{
    return m_text;
}

void TextSubElement::setText(const QString &text)
{
    if (text == m_text) {
        return;
    }

    m_text = text;
    markDirty();
}

void TextSubElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setSubElement(m_subElement);

    if (!option) {
        return AbstractElement::update(option);
    }

    m_enabled = option->state.testFlag(QStyle::State_Enabled);
    auto unionColor = safePropertyLookup(properties(), Union::Color{}, &StylePropertyGroup::display, &DisplayPropertyGroup::color);
    m_color = unionColor.toQColor();
    if (option->palette.resolveMask() <= 0) {
        m_color = option->palette.text().color();
    }

    m_direction = option->direction;

    AbstractElement::update(option);
}

bool TextSubElement::draw(const QStyleOption *option, QPainter *painter, [[maybe_unused]] DrawVariant what) const
{
    if (m_text.isEmpty()) {
        return true;
    }

    int textFlags = 0;
    auto horizontalAlign =
        safePropertyLookup(properties(), Union::Properties::HorizontalTextAlignment::Start, &StylePropertyGroup::text, &TextPropertyGroup::horizontalAlignment);
    textFlags |= int(horizontalAlign);
    auto verticalAlign =
        safePropertyLookup(properties(), Union::Properties::VerticalTextAlignment::Middle, &StylePropertyGroup::text, &TextPropertyGroup::verticalAlignment);
    textFlags |= int(verticalAlign);

    auto font = safePropertyLookup(properties(), painter->font(), &StylePropertyGroup::text, &TextPropertyGroup::font, &FontPropertyGroup::toQFont);
    textFlags = propertyWrapper().textFlags(m_direction);
    if (isFlagSet(AbstractElementFlag::DrawMnemonics)) {
        textFlags |= Qt::TextHideMnemonic;
    }

    // Ensure we always make room to draw the text
    auto r = rect();
    if (option) {
        auto textSize = option->fontMetrics.size(textFlags, m_text);
        if (textSize.height() > rect().height()) {
            r = centerRect(rect(), rect().width(), textSize.height());
        }
    }

    painter->save();
    painter->setPen(m_color);
    painter->setFont(font);
    style()->drawItemText(painter, r.toRect(), textFlags, QPalette{}, m_enabled, m_text);
    painter->restore();

    return true;
}
