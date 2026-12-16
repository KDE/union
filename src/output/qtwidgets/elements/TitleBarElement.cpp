// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "TitleBarElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration titlebarRegistration{[] {
    TypeMapping::registerFallbackElement<TitleBarElement, QStyle::ComplexControl, QStyle::CC_TitleBar>();
    TypeMapping::registerFallbackElement<TitleBarElement,
                                         QStyle::SubControl,
                                         QStyle::SC_TitleBarSysMenu,
                                         QStyle::SC_TitleBarMinButton,
                                         QStyle::SC_TitleBarMaxButton,
                                         QStyle::SC_TitleBarCloseButton,
                                         QStyle::SC_TitleBarNormalButton,
                                         QStyle::SC_TitleBarShadeButton,
                                         QStyle::SC_TitleBarUnshadeButton,
                                         QStyle::SC_TitleBarContextHelpButton,
                                         QStyle::SC_TitleBarLabel>();
    TypeMapping::registerFallbackElement<TitleBarElement,
                                         QStyle::PixelMetric,
                                         QStyle::PM_TitleBarHeight,
                                         QStyle::PM_TitleBarButtonSize,
                                         QStyle::PM_TitleBarButtonIconSize>();
    TypeMapping::registerFallbackElement<TitleBarElement,
                                         QStyle::StandardPixmap,
                                         QStyle::SP_TitleBarMenuButton,
                                         QStyle::SP_TitleBarMinButton,
                                         QStyle::SP_TitleBarMaxButton,
                                         QStyle::SP_TitleBarCloseButton,
                                         QStyle::SP_TitleBarNormalButton,
                                         QStyle::SP_TitleBarShadeButton,
                                         QStyle::SP_TitleBarUnshadeButton,
                                         QStyle::SP_TitleBarContextHelpButton>();
}};

TitleBarElement::TitleBarElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
    setFlag(AbstractElementFlag::DrawMnemonics);
}

void TitleBarElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementNames::TitleBar);

    if (const auto titleBarOption = qstyleoption_cast<const QStyleOptionTitleBar *>(option)) {
        Union::IdentifierList hints;
        if (titleBarOption->titleBarState & Qt::WindowMaximized) {
            hints.append(u"maximized"_s);
        }
        if (titleBarOption->titleBarState & Qt::WindowMinimized) {
            hints.append(u"minimized"_s);
        }
        e->setHints(hints);

        if (!m_icon) {
            m_icon = emplaceChildElement<IconSubElement>(style(), widget());
        }
        m_icon->setIcon(titleBarOption->icon);
        if (!m_text) {
            m_text = emplaceChildElement<TextSubElement>(style(), widget());
        }
        m_text->setText(titleBarOption->text);
        if (!m_normalButton) {
            m_normalButton = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::RestoreButton);
            m_normalButton->setIcon(standardPixmap(option, QStyle::SP_TitleBarNormalButton).value_or(QIcon()));
        }
        if (!m_helpButton) {
            m_helpButton = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::HelpButton);
            m_helpButton->setIcon(standardPixmap(option, QStyle::SP_TitleBarContextHelpButton).value_or(QIcon()));
        }
        if (!m_minimizeButton) {
            m_minimizeButton = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::MinimizeButton);
            m_minimizeButton->setIcon(standardPixmap(option, QStyle::SP_TitleBarMinButton).value_or(QIcon()));
        }
        if (!m_maximizeButton) {
            m_maximizeButton = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::MaximizeButton);
            m_maximizeButton->setIcon(standardPixmap(option, QStyle::SP_TitleBarMaxButton).value_or(QIcon()));
        }
        if (!m_closeButton) {
            m_closeButton = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::CloseButton);
            m_closeButton->setIcon(standardPixmap(option, QStyle::SP_TitleBarCloseButton).value_or(QIcon()));
        }
        if (!m_menuButton) {
            m_menuButton = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::SystemMenuButton);
            m_menuButton->setIcon(standardPixmap(option, QStyle::SP_TitleBarMenuButton).value_or(QIcon()));
        }
        if (!m_shadeButton) {
            m_shadeButton = emplaceChildElement<IndicatorSubElement>(style(), widget(), SubElementNames::ShadeButton);
            m_shadeButton->setIcon(standardPixmap(option, QStyle::SP_TitleBarShadeButton).value_or(QIcon()));
        }
    }
    AbstractElement::update(option);
}

bool TitleBarElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    const auto titleBarOption = qstyleoption_cast<const QStyleOptionTitleBar *>(option);
    if (!titleBarOption) {
        return false;
    }

    auto handled = false;

    std::visit(overloaded{[](std::nullopt_t) { },
                          [](QStyle::ControlElement) { },
                          [&](QStyle::ComplexControl cc) {
                              if (cc != QStyle::CC_TitleBar) {
                                  return;
                              }
                              drawBackground(painter);

                              if (m_text && !titleBarOption->text.isEmpty()
                                  && (titleBarOption->titleBarFlags.testFlag(Qt::WindowTitleHint)
                                      || titleBarOption->titleBarFlags.testFlag(Qt::WindowSystemMenuHint))) {
                                  m_text->draw(option, painter, std::nullopt);
                              }
                              if (m_icon && !titleBarOption->icon.isNull()) {
                                  m_icon->draw(option, painter, std::nullopt);
                              }
                              if (m_helpButton && titleBarOption->titleBarFlags.testFlag(Qt::WindowContextHelpButtonHint)) {
                                  m_helpButton->draw(option, painter);
                              }
                              if (m_minimizeButton && titleBarOption->titleBarFlags.testFlag(Qt::WindowMinimizeButtonHint)) {
                                  m_minimizeButton->draw(option, painter);
                              }
                              if (m_maximizeButton && titleBarOption->titleBarFlags.testFlag(Qt::WindowMaximizeButtonHint)) {
                                  m_maximizeButton->draw(option, painter);
                              }
                              if (m_closeButton && titleBarOption->titleBarFlags.testFlag(Qt::WindowCloseButtonHint)) {
                                  m_closeButton->draw(option, painter);
                              }
                              if (m_menuButton && titleBarOption->titleBarFlags.testFlag(Qt::WindowSystemMenuHint)) {
                                  m_menuButton->draw(option, painter);
                              }
                              if (m_shadeButton && titleBarOption->titleBarFlags.testFlag(Qt::WindowShadeButtonHint)) {
                                  m_shadeButton->draw(option, painter);
                              }
                              handled = true;
                          },
                          [](QStyle::PrimitiveElement) { }},
               what);
    return handled;
}

std::optional<QSizeF> TitleBarElement::contentsSize([[maybe_unused]] const QStyleOption *option,
                                                    QSizeF contentsSizeFromStyle,
                                                    [[maybe_unused]] QStyle::ContentsType contentsType) const
{
    return contentsSizeFromStyle;
}

std::optional<QRectF> TitleBarElement::subControlRect(const QStyleOption *option, QStyle::SubControl subControl) const
{
    switch (subControl) {
    case QStyle::SC_TitleBarSysMenu:
        return visualRect(m_menuButton);
    case QStyle::SC_TitleBarMinButton:
        return visualRect(m_minimizeButton);
    case QStyle::SC_TitleBarMaxButton:
        return visualRect(m_maximizeButton);
    case QStyle::SC_TitleBarCloseButton:
        return visualRect(m_closeButton);
    case QStyle::SC_TitleBarNormalButton:
        return visualRect(m_normalButton);
    case QStyle::SC_TitleBarShadeButton:
    case QStyle::SC_TitleBarUnshadeButton:
        return visualRect(m_shadeButton);
    case QStyle::SC_TitleBarContextHelpButton:
        return visualRect(m_helpButton);
    case QStyle::SC_TitleBarLabel:
        return visualRect(m_text);
        break;
    default:
        break;
    }
    return style()->subControlRect(QStyle::CC_TitleBar, qstyleoption_cast<const QStyleOptionComplex *>(option), subControl, widget());
}

std::optional<qreal> TitleBarElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_TitleBarHeight:
        return propertyWrapper().height();
    case QStyle::PM_TitleBarButtonSize:
        if (m_normalButton) {
            return m_normalButton->propertyWrapper().width();
        }
        break;
    case QStyle::PM_TitleBarButtonIconSize:
        if (m_icon) {
            return m_icon->propertyWrapper().width();
        }
        break;
    default:
        break;
    }
    return std::nullopt;
}

std::optional<QIcon> TitleBarElement::standardPixmap([[maybe_unused]] const QStyleOption *option, QStyle::StandardPixmap pixmap) const
{
    switch (pixmap) {
    case QStyle::SP_TitleBarMenuButton:
        if (m_menuButton) {
            return style()->unionIcon(m_menuButton->properties(), u"application-menu-symbolic"_s);
        }
    case QStyle::SP_TitleBarMinButton:
        if (m_minimizeButton) {
            return style()->unionIcon(m_minimizeButton->properties(), u"window-minimize-symbolic"_s);
        }
    case QStyle::SP_TitleBarMaxButton:
        if (m_maximizeButton) {
            return style()->unionIcon(m_maximizeButton->properties(), u"window-maximize-symbolic"_s);
        }
    case QStyle::SP_TitleBarCloseButton:
        if (m_closeButton) {
            return style()->unionIcon(m_closeButton->properties(), u"window-close-symbolic"_s);
        }
    case QStyle::SP_TitleBarNormalButton:
        if (m_normalButton) {
            return style()->unionIcon(m_normalButton->properties(), u"window-restore-symbolic"_s);
        }
    case QStyle::SP_TitleBarShadeButton:
    case QStyle::SP_TitleBarUnshadeButton:
        if (m_shadeButton) {
            return style()->unionIcon(m_shadeButton->properties(), u"window-shade-symbolic"_s);
        }
    case QStyle::SP_TitleBarContextHelpButton:
        if (m_helpButton) {
            return style()->unionIcon(m_helpButton->properties(), u"help-contextual-symbolic"_s);
        }
    default:
        break;
    }
    return std::nullopt;
}
