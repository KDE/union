// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "TitleBarElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

TitleBarElement::TitleBarElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
    setFlag(AbstractElementFlag::DrawMnemonics);
}

void TitleBarElement::update(const QStyleOption *option)
{
    AbstractElement::update(option);
    if (const auto newOpt = qstyleoption_cast<const QStyleOptionTitleBar *>(option)) {
        m_titleBarOption = newOpt;
    }
    if (m_titleBarOption) {
        setIcon(m_titleBarOption->icon);
        setText(m_titleBarOption->text);
    }
    updateSubElementList();
    layout();
}

void TitleBarElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    Q_UNUSED(enums);
    if (!m_isValid || !m_titleBarOption) {
        return;
    }

    drawBackground(painter);
    if (!m_titleBarOption->text.isEmpty()
        && (m_titleBarOption->titleBarFlags.testFlag(Qt::WindowTitleHint) || m_titleBarOption->titleBarFlags.testFlag(Qt::WindowSystemMenuHint))) {
        drawText(painter);
    }
    if (!m_titleBarOption->icon.isNull()) {
        drawIconAtRect(painter, m_titleBarOption->icon, m_layoutMap[ElementString::Icon].rect);
    }
    if (m_titleBarOption->titleBarFlags.testFlag(Qt::WindowContextHelpButtonHint)) {
        const auto icon = queryIcon(u"help-contextual-symbolic"_s, {ElementString::TitleBar, ElementString::HelpButton});
        drawIconAtRect(painter, icon, m_layoutMap[ElementString::HelpButton].rect);
    }
    if (m_titleBarOption->titleBarFlags.testFlag(Qt::WindowMinimizeButtonHint)) {
        const auto icon = queryIcon(u"window-minimize-symbolic"_s, {ElementString::TitleBar, ElementString::MinimizeButton});
        drawIconAtRect(painter, icon, m_layoutMap[ElementString::MinimizeButton].rect);
    }
    if (m_titleBarOption->titleBarFlags.testFlag(Qt::WindowMaximizeButtonHint)) {
        const auto icon = queryIcon(u"window-maximize-symbolic"_s, {ElementString::TitleBar, ElementString::MaximizeButton});
        drawIconAtRect(painter, icon, m_layoutMap[ElementString::MaximizeButton].rect);
    }
    if (m_titleBarOption->titleBarFlags.testFlag(Qt::WindowCloseButtonHint)) {
        const auto icon = queryIcon(u"window-close-symbolic"_s, {ElementString::TitleBar, ElementString::CloseButton});
        drawIconAtRect(painter, icon, m_layoutMap[ElementString::CloseButton].rect);
    }
    if (m_titleBarOption->titleBarFlags.testFlag(Qt::WindowSystemMenuHint)) {
        const auto icon = queryIcon(u"application-menu-symbolic"_s, {ElementString::TitleBar, ElementString::SystemMenu});
        drawIconAtRect(painter, icon, m_layoutMap[ElementString::SystemMenu].rect);
    }
    if (m_titleBarOption->titleBarFlags.testFlag(Qt::WindowShadeButtonHint)) {
        const auto icon = queryIcon(u"window-shade-symbolic"_s, {ElementString::TitleBar, ElementString::ShadeButton});
        drawIconAtRect(painter, icon, m_layoutMap[ElementString::ShadeButton].rect);
    }
}

void TitleBarElement::updateSubElementList()
{
    if (!m_titleBarOption) {
        return;
    }
    m_subElementList.clear();
    if (!m_titleBarOption->text.isEmpty()
        && (m_titleBarOption->titleBarFlags.testFlag(Qt::WindowTitleHint) || m_titleBarOption->titleBarFlags.testFlag(Qt::WindowSystemMenuHint))) {
        m_subElementList.append(ElementString::Text);
    }
    if (!m_titleBarOption->icon.isNull()) {
        m_subElementList.append(ElementString::Icon);
    }
    if (m_titleBarOption->titleBarFlags.testFlag(Qt::WindowContextHelpButtonHint)) {
        m_subElementList.append(ElementString::HelpButton);
    }
    if (m_titleBarOption->titleBarFlags.testFlag(Qt::WindowMinimizeButtonHint)) {
        m_subElementList.append(ElementString::MinimizeButton);
    }
    if (m_titleBarOption->titleBarFlags.testFlag(Qt::WindowMaximizeButtonHint)) {
        m_subElementList.append(ElementString::MaximizeButton);
    }
    if (m_titleBarOption->titleBarFlags.testFlag(Qt::WindowCloseButtonHint)) {
        m_subElementList.append(ElementString::CloseButton);
    }
    if (m_titleBarOption->titleBarFlags.testFlag(Qt::WindowSystemMenuHint)) {
        m_subElementList.append(ElementString::SystemMenu);
    }
    if (m_titleBarOption->titleBarFlags.testFlag(Qt::WindowShadeButtonHint)) {
        m_subElementList.append(ElementString::ShadeButton);
    }
}

void TitleBarElement::layout()
{
    m_elementList = prepareElements(option, widget(), {ElementString::TitleBar});

    if (!m_elementList.isEmpty()) {
        m_elementProperties = queryProperties(m_elementList);
        m_layoutMap = layoutMap(option, m_subElementList);
        m_isValid = true;
    } else {
        m_isValid = false;
        qCWarning(UNION_QTWIDGETS) << "Could not find elementlist for this element!";
    }
}

std::optional<QSizeF> TitleBarElement::contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    return contentsSizeFromStyle;
}

std::optional<QRectF> TitleBarElement::subControlRect(const QStyleOption *option, QStyle::SubControl subControl) const
{
    if (m_isValid) {
        switch (subControl) {
        case QStyle::SC_TitleBarSysMenu:
            return visualRect(m_layoutMap[ElementString::SystemMenu].rect);
        case QStyle::SC_TitleBarMinButton:
            return visualRect(m_layoutMap[ElementString::MinimizeButton].rect);
        case QStyle::SC_TitleBarMaxButton:
            return visualRect(m_layoutMap[ElementString::MaximizeButton].rect);
        case QStyle::SC_TitleBarCloseButton:
            return visualRect(m_layoutMap[ElementString::CloseButton].rect);
        case QStyle::SC_TitleBarNormalButton:
            return visualRect(m_layoutMap[ElementString::NormalButton].rect);
        case QStyle::SC_TitleBarShadeButton:
        case QStyle::SC_TitleBarUnshadeButton:
            return visualRect(m_layoutMap[ElementString::ShadeButton].rect);
        case QStyle::SC_TitleBarContextHelpButton:
            return visualRect(m_layoutMap[ElementString::HelpButton].rect);
        case QStyle::SC_TitleBarLabel:
            return visualRect(m_layoutMap[ElementString::Text].rect);
            break;
        default:
            break;
        }
        return std::nullopt;
    }
    return style()->subControlRect(QStyle::CC_TitleBar, qstyleoption_cast<const QStyleOptionComplex *>(option), subControl, widget());
}

qreal TitleBarElement::buttonWidth() const
{
    return querySize({ElementString::TitleBar, ElementString::NormalButton}).width();
}

QIcon TitleBarElement::queryIcon(const QString &defaultIconName, const QStringList &targetHierarchy) const
{
    auto props = queryProperties(prepareElements(option, widget(), targetHierarchy));
    return style()->unionIcon(props, defaultIconName);
}

Union::IdentifierList TitleBarElement::elementHints() const
{
    Union::IdentifierList hints;
    if (!m_titleBarOption) {
        return hints;
    }
    if (m_titleBarOption->titleBarState & Qt::WindowMaximized) {
        hints.append(u"maximized"_s);
    }
    if (m_titleBarOption->titleBarState & Qt::WindowMinimized) {
        hints.append(u"minimized"_s);
    }
    return hints;
}

std::optional<qreal> TitleBarElement::pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_TitleBarHeight:
        return height();
    case QStyle::PM_TitleBarButtonSize:
        return buttonWidth();
    case QStyle::PM_TitleBarButtonIconSize:
        return iconSize().width();
    default:
        break;
    }
    return std::nullopt;
}

QString TitleBarElement::fallbackElementName([[maybe_unused]] const QStyleOption *opt) const
{
    return ElementString::TitleBar;
}
