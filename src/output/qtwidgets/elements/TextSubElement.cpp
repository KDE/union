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
    // TODO: fix the change guard so that the layout can be switched
    // without updating all properties
    if (parentElement()) {
        parentElement()->markDirty();
        parentElement()->markLayoutDirty();
    }
}

void TextSubElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setSubElement(m_subElement);

    if (!option) {
        return AbstractElement::update(option);
    }

    m_direction = option->direction;
    if (option->palette.resolveMask() != 0) {
        m_color = option->palette.text().color();
    } else {
        m_color = QColor{};
    }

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
    auto text = m_text;
    auto font = safePropertyLookup(properties(), painter->font(), &StylePropertyGroup::text, &TextPropertyGroup::font, &FontPropertyGroup::toQFont);
    textFlags = propertyWrapper().textFlags(m_direction);
    if (isFlagSet(AbstractElementFlag::DrawMnemonics)) {
        textFlags |= Qt::TextHideMnemonic;
    }

    // Ensure we always make room to draw the text
    auto r = rect();
    if (option) {
        const auto textSize = option->fontMetrics.size(textFlags, text);
        const auto elide = safePropertyLookup(properties(), TextElide::None, &StylePropertyGroup::text, &TextPropertyGroup::elide);
        const auto hasMnemonic = isFlagSet(AbstractElementFlag::DrawMnemonics) ? Qt::TextShowMnemonic : 0;
        if (textSize.height() > rect().height()) {
            r = centerRect(rect(), rect().width(), textSize.height());
        }
        text = option->fontMetrics.elidedText(text, toQtElideMode(elide), r.width(), hasMnemonic);
    }

    auto color =
        m_color.isValid() ? m_color : safePropertyLookup(properties(), Union::Color{}, &StylePropertyGroup::display, &DisplayPropertyGroup::color).toQColor();
    if (!color.isValid() && option) {
        // If we don't have an explicit text color and also not a valid color
        // from the style, fall back to using palette text color.
        color = option->palette.text().color();
    }

    painter->save();
    painter->setPen(color);
    painter->setFont(font);
    // We handle disabled/enabled colors for text in CSS, we don't want the
    // drawing to do anything with it.
    style()->drawItemText(painter, r.toRect(), textFlags, QPalette{}, true, text);
    painter->restore();

    return true;
}
