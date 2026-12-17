// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "FrameElement.h"

#include <QAbstractScrollArea>
#include <QComboBox>
#include <QDockWidget>
#include <QLineEdit>
#include <QMenu>
#include <QStackedLayout>
#include <QTextBrowser>

#include "ShadowRenderer.h"
#include "SharedNames.h"

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static TypeMapping::Registration frameRegistration{[] {
    TypeMapping::registerWidgetToElement<FrameElement, QFrame>();
    TypeMapping::registerFallbackElement<FrameElement, QStyle::ControlElement, QStyle::CE_ShapedFrame, QStyle::CE_FocusFrame>();
    TypeMapping::registerFallbackElement<FrameElement, QStyle::PrimitiveElement, QStyle::PE_Frame, QStyle::PE_FrameWindow, QStyle::PE_FrameDockWidget>();
    TypeMapping::registerFallbackElement<FrameElement,
                                         QStyle::PixelMetric,
                                         QStyle::PM_DefaultFrameWidth,
                                         QStyle::PM_LayoutLeftMargin,
                                         QStyle::PM_LayoutRightMargin,
                                         QStyle::PM_LayoutTopMargin,
                                         QStyle::PM_LayoutBottomMargin,
                                         QStyle::PM_LayoutHorizontalSpacing,
                                         QStyle::PM_LayoutVerticalSpacing,
                                         QStyle::PM_ListViewIconSize,
                                         QStyle::PM_SmallIconSize>();
}};

FrameElement::FrameElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
}

void FrameElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    if (widget() && widget()->inherits("QComboBoxPrivateContainer")) {
        e->setType(ElementNames::Popup);
    } else {
        e->setType(ElementNames::Frame);
    }

    auto frameOption = qstyleoption_cast<const QStyleOptionFrame *>(option);
    if (!frameOption) {
        return AbstractElement::update(option);
    }

    m_frameShape = frameOption->frameShape;

    e->setHints(frameHintsFor(frameOption));

    auto w = widget();
    if (w) {
        if (w->inherits("KDEPrivate::KPageListView") || w->inherits("KDEPrivate::KPageTreeView")) {
            const bool reverseLayout(direction() == Qt::RightToLeft);
            if (reverseLayout) {
                e->setHint(u"panel-left"_s, false);
                e->setHint(u"panel-right"_s, true);
            } else {
                e->setHint(u"panel-left"_s, true);
                e->setHint(u"panel-right"_s, false);
            }
        }
    }

    e->setAttributes(frameAttributesFor(frameOption, widget()));

    AbstractElement::update(option);

    if (properties() && widget() && !m_shadowRenderer) {
        m_shadowRenderer = std::make_unique<ShadowRenderer>(properties());
    }
}

bool FrameElement::draw([[maybe_unused]] const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    // Application has requested to disable frames for this element
    if (widget()) {
        const auto forceFrame = widget()->property("_breeze_force_frame");
        if (forceFrame.isValid() && !forceFrame.toBool()) {
            return true;
        }
    }

    /* clang-format off */
    bool handled = false;
    std::visit(overloaded {
        [](std::nullopt_t) { },
        [](QStyle::ComplexControl) { },
        [&](QStyle::ControlElement controlElement) {
            if (controlElement != QStyle::CE_FocusFrame && controlElement != QStyle::CE_ShapedFrame) {
                return;
            }

            handled = true;

            switch (m_frameShape) {
            case QFrame::NoFrame:
                // Only draw background if we have autofillbackground set
                if (widget() && widget()->autoFillBackground()) {
                    drawBackground(painter, UnionPainter::Parts::PanelOnly);
                }
                break;
            // We always allow HLine/VLine
            case QFrame::HLine:
            case QFrame::VLine:
                drawBackground(painter);
                break;
            case QFrame::Box:
            case QFrame::Panel:
            case QFrame::WinPanel:
                drawBackground(painter);
                drawShadow();
                break;
            // Skip drawing frames for items that have framewidth of 0
            case QFrame::StyledPanel:
                if (!qFuzzyIsNull(frameWidth())) {
                    drawBackground(painter);
                }
                drawShadow();
                break;
            }
        },
        [&](QStyle::PrimitiveElement primitive) {
            switch (primitive) {
            case QStyle::PE_Frame:
            case QStyle::PE_FrameStatusBarItem:
            case QStyle::PE_FrameDefaultButton:
            case QStyle::PE_FrameGroupBox:
            case QStyle::PE_FrameLineEdit:
            case QStyle::PE_FrameMenu:
            case QStyle::PE_FrameTabWidget:
            case QStyle::PE_FrameButtonBevel:
            case QStyle::PE_FrameButtonTool:
            case QStyle::PE_FrameTabBarBase:
                drawBackground(painter, UnionPainter::Parts::FrameOnly);
                handled = true;
                break;
            case QStyle::PE_FrameWindow:
            case QStyle::PE_FrameDockWidget:
                drawBackground(painter, UnionPainter::Parts::FrameOnly);
                drawShadow();
                handled = true;
                break;
            case QStyle::PE_PanelLineEdit:
                drawBackground(painter);
                handled = true;
                break;
            case QStyle::PE_FrameFocusRect:
                // We dont want to draw this item when handling Frame elements,
                // as it adds glitchy looking frames around ItemViewItems.
                handled = true;
            default:
                break;
            }
        }
    }, what);
    return handled;
    /* clang-format on */
}

void FrameElement::drawShadow() const
{
    if (m_shadowRenderer) {
        m_shadowRenderer->drawShadow(widget());
    }
}

QLayout *findParentLayout(const QWidget *widget)
{
    if (widget) {
        if (!widget->parentWidget()) {
            return nullptr;
        }

        auto layout = widget->parentWidget()->layout();
        if (!layout) {
            return nullptr;
        }

        if (layout->indexOf(const_cast<QWidget *>(widget)) > -1) {
            return layout;
        }

        QList<QObject *> children = layout->children();

        while (!children.isEmpty()) {
            layout = qobject_cast<QLayout *>(children.takeFirst());
            if (!layout) {
                continue;
            }

            if (layout->indexOf(const_cast<QWidget *>(widget)) > -1) {
                return layout;
            }
            children += layout->children();
        }
    }

    return nullptr;
}

std::optional<qreal> FrameElement::pixelMetric([[maybe_unused]] const QStyleOption *option, QStyle::PixelMetric pixelMetric) const
{
    switch (pixelMetric) {
    case QStyle::PM_DefaultFrameWidth:
        return frameWidth();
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
    case QStyle::PM_ListViewIconSize:
    case QStyle::PM_SmallIconSize:
        // TODO: Investigate if this needs an actual icon size
        return 0;
    case QStyle::PM_FocusFrameVMargin:
        return propertyWrapper().averageVPadding();
    case QStyle::PM_FocusFrameHMargin:
        return propertyWrapper().averageHPadding();
    default:
        break;
    }

    return std::nullopt;
}

std::optional<QRectF> FrameElement::subElementRect([[maybe_unused]] const QStyleOption *option, QStyle::SubElement element) const
{
    switch (element) {
    case QStyle::SE_FrameContents: {
        const auto r = style()->QCommonStyle::subElementRect(element, option, widget());
        return UnionStyle::visualRect(direction(), rect(), r.marginsRemoved(propertyWrapper().borderSize().toMargins()));
    }
    case QStyle::SE_ShapedFrameContents: {
        const auto r = style()->QCommonStyle::subElementRect(element, option, widget());
        return UnionStyle::visualRect(direction(), rect(), r.marginsRemoved(propertyWrapper().borderSize().toMargins()));
    }
    case QStyle::SE_FrameLayoutItem:
        return rect();
    default:
        break;
    }

    return std::nullopt;
}

Union::IdentifierVariantHash FrameElement::frameAttributesFor(const QStyleOptionFrame *frameOption, const QWidget *widget)
{
    Union::IdentifierVariantHash map;

    // For some reason both frame widget and styleoption can have frameshape,
    // and they can also differ. If we do not have a styleoption, rely on widget
    // information.
    QFrame::Shape shape;
    if (!frameOption) {
        if (const auto frame = qobject_cast<const QFrame *>(widget)) {
            shape = frame->frameShape();
        } else {
            return map;
        }
    } else {
        shape = frameOption->frameShape;
    }

    switch (shape) {
    case QFrame::NoFrame:
        map[u"shape"_s] = u"no-frame"_s;
        break;
    case QFrame::Box:
        map[u"shape"_s] = u"box"_s;
        break;
    case QFrame::Panel:
    case QFrame::WinPanel:
    case QFrame::StyledPanel:
        map[u"shape"_s] = u"panel"_s;
        break;
    case QFrame::HLine:
        map[u"shape"_s] = u"horizontal-line"_s;
        break;
    case QFrame::VLine:
        map[u"shape"_s] = u"vertical-line"_s;
        break;
    default:
        break;
    }

    return map;
}

Union::IdentifierList FrameElement::frameHintsFor(const QStyleOptionFrame *frameOption)
{
    Union::IdentifierList hints;
    if (frameOption) {
        if (frameOption->features.testFlag(QStyleOptionFrame::Flat)) {
            hints.append(u"flat"_s);
        }
        if (frameOption->features.testFlag(QStyleOptionFrame::Rounded)) {
            hints.append(u"rounded"_s);
        }
        // Some applications use the "_breeze_borders_sides" as a way to drive the Breeze application style,
        // keep it for backwards compatibility.
        if (frameOption->styleObject && frameOption->styleObject->property("_breeze_borders_sides").isValid()) {
            const auto edges = frameOption->styleObject->property("_breeze_borders_sides").value<Qt::Edges>();
            if (edges & Qt::LeftEdge) {
                hints.append(u"left-edge"_s);
            }
            if (edges & Qt::RightEdge) {
                hints.append(u"right-edge"_s);
            }
            if (edges & Qt::TopEdge) {
                hints.append(u"top-edge"_s);
            }
            if (edges & Qt::BottomEdge) {
                hints.append(u"bottom-edge"_s);
            }
        }
    }
    return hints;
}

qreal Union::Widgets::FrameElement::frameWidth() const
{
    // Use same heuristics for drawing frames as Breeze does.
    // TODO: We may want to expose this to the user somehow.
    auto w = widget();
    if (!w) {
        return 0;
    }
    const auto frameWidth = propertyWrapper().averageBorderSize();

    if (qobject_cast<const QMenu *>(w)) {
        return frameWidth;
    } else if (qobject_cast<const QLineEdit *>(w)) {
        return frameWidth;
    } else if (qobject_cast<const QComboBox *>(w)) {
        return frameWidth;
    }

    const auto forceFrame = w->property("_breeze_force_frame");
    if (forceFrame.isValid() && !forceFrame.toBool()) {
        return 0;
    }
    if ((forceFrame.isValid() && forceFrame.toBool()) || w->property("_breeze_borders_sides").isValid()) {
        return frameWidth;
    }

    if (qobject_cast<const QAbstractScrollArea *>(w)) {
        auto layout = findParentLayout(w);

        if (!layout) {
            if (w->parentWidget() && w->parentWidget()->layout()) {
                layout = w->parentWidget()->layout();
            }
        }

        if (layout) {
            if (layout->inherits("QDockWidgetLayout") || layout->inherits("QMainWindowLayout") || qobject_cast<const QStackedLayout *>(layout)) {
                return 0;
            }

            if (auto grid = qobject_cast<const QGridLayout *>(layout)) {
                if (grid->horizontalSpacing() > 0 || grid->verticalSpacing() > 0) {
                    return frameWidth;
                }
            }

            // Add frame when scroll area is in a layout with more than an item and the
            // layout has some spacing.
            if (layout->spacing() > 0 && layout->count() > 1) {
                return frameWidth;
            }
        }
    }

    if (qobject_cast<const QTabWidget *>(w) || qobject_cast<const QTextBrowser *>(w)) {
        return frameWidth;
    }

    if (w->inherits("QComboBoxPrivateContainer") || w->inherits("KCompletionBox")) {
        return frameWidth;
    }

    // fallback
    return 0;
}
