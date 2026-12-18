// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2025 Joshua Goins <josh@redstrate.com>
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#include "UnionStyle.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QFormLayout>
#include <QGraphicsView>
#include <QKeyEvent>
#include <QMainWindow>
#include <QMenu>
#include <QScrollBar>

#include <StyleRegistry.h>

#include "SharedNames.h"
#include "StyleUtils.h"
#include "UnionGraphicsEffect.h"

#include "elements/AbstractElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static Union::LruCache<QByteArray, std::shared_ptr<AbstractElement>> s_fallbackElementCache;

template<typename EnumType>
std::shared_ptr<AbstractElement> fallbackElement(const UnionStyle *style, int enumValue)
{
    auto metaEnum = QMetaEnum::fromType<EnumType>();
    auto key = metaEnum.valueToKey(enumValue);

    if (s_fallbackElementCache.contains(key)) {
        return s_fallbackElementCache.value(key).value();
    }

    auto element = TypeMapping::createFallbackElement<EnumType>(style, enumValue);
    if (element) {
        s_fallbackElementCache.insert(key, element);
        return element;
    }

    return nullptr;
}

UnionStyle::UnionStyle()
    : QCommonStyle()
    , m_dragFilter(std::make_unique<DragEventFilter>(this))
{
    qApp->installEventFilter(this);
    Union::StyleRegistry::instance()->load();
}

UnionStyle::~UnionStyle() noexcept
{
    s_fallbackElementCache.clear();
}

AbstractElement::Ptr UnionStyle::element(const QWidget *widget, const QStyleOption *option) const
{
    // Always use the widget if we have it.
    if (widget) {
        return m_elements.value(widget, nullptr);
    }

    // If we have neither widget nor option, we can't do anything useful here.
    if (!option) {
        return nullptr;
    }

    // We might be able to get the widget from the option instead, if so, use that.
    if (auto w = qobject_cast<QWidget *>(option->styleObject)) {
        return m_elements.value(w, nullptr);
    }

    return nullptr;
}

void UnionStyle::drawControl(QStyle::ControlElement controlElement, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    auto e = element(widget, option);
    if (!e) {
        e = fallbackElement<QStyle::ControlElement>(this, controlElement);
    }
    if (e) {
        e->update(option);
        if (e->draw(option, painter, {controlElement})) {
            return;
        } else {
            qCDebug(UNION_QTWIDGETS) << "Drawing" << controlElement << "not handled by" << e;
        }
    }

    switch (controlElement) {
    case CE_MenuEmptyArea:
    case CE_MenuVMargin:
    case CE_MenuHMargin:
        return;
        // Unimplemented
        // CE_MenuScroller
        // CE_MenuTearoff
        // CE_ColumnViewGrip
    default:
        QCommonStyle::drawControl(controlElement, option, painter, widget);
        break;
    }
}

void UnionStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const
{
    auto e = element(widget, option);
    if (!e) {
        e = fallbackElement<QStyle::ComplexControl>(this, control);
    }
    if (e) {
        e->update(option);
        if (e->draw(option, painter, {control})) {
            return;
        } else {
            qCDebug(UNION_QTWIDGETS) << "Drawing" << control << "not handled by" << e;
        }
    }

    QCommonStyle::drawComplexControl(control, option, painter, widget);
}

QStyle::SubControl
UnionStyle::hitTestComplexControl(ComplexControl control, const QStyleOptionComplex *option, const QPoint &point, const QWidget *widget) const
{
    switch (control) {
    // Make scrollbar behave like in QtQuick
    case CC_ScrollBar: {
        auto grooveRect = subControlRect(CC_ScrollBar, option, SC_ScrollBarGroove, widget);
        if (grooveRect.contains(point)) {
            const auto sliderRect = subControlRect(CC_ScrollBar, option, SC_ScrollBarSlider, widget);
            const auto precedes = [](const QStyleOptionComplex *option, QPoint point, const QRectF &rect) {
                if (option->state & QStyle::State_Horizontal) {
                    if (option->direction == Qt::LeftToRight) {
                        return point.x() < rect.right();
                    } else {
                        return point.x() > rect.x();
                    }
                } else {
                    return point.y() < rect.y();
                }
            };
            if (sliderRect.contains(point)) {
                return SC_ScrollBarSlider;
            } else if (precedes(option, point, sliderRect)) {
                return SC_ScrollBarSubPage;
            } else {
                return SC_ScrollBarAddPage;
            }
        }
        break;
    }
    default:
        break;
    }
    return QCommonStyle::hitTestComplexControl(control, option, point, widget);
}

void UnionStyle::drawPrimitive(QStyle::PrimitiveElement primitive, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    auto e = element(widget, option);
    if (!e) {
        e = fallbackElement<QStyle::PrimitiveElement>(this, primitive);
    }
    if (e) {
        e->update(option);
        if (e->draw(option, painter, {primitive})) {
            return;
        } else {
            qCDebug(UNION_QTWIDGETS) << "Drawing" << primitive << "not handled by" << e;
        }
    }

    QIcon icon;
    // These primitives are just drawing icons inside a rectangle,
    // so always draw them.
    switch (primitive) {
    case QStyle::PE_IndicatorArrowDown:
        icon = standardIcon(SP_ArrowDown, option, widget);
        break;
    case QStyle::PE_IndicatorArrowLeft:
        icon = standardIcon(SP_ArrowLeft, option, widget);
        break;
    case QStyle::PE_IndicatorArrowRight:
        icon = standardIcon(SP_ArrowRight, option, widget);
        break;
    case QStyle::PE_IndicatorArrowUp:
        icon = standardIcon(SP_ArrowUp, option, widget);
        break;
    case QStyle::PE_IndicatorColumnViewArrow:
        icon = standardIcon(SP_ArrowForward, option, widget);
        break;
    case QStyle::PE_IndicatorMenuCheckMark:
    case QStyle::PE_IndicatorItemViewItemCheck:
        drawPrimitive(PE_IndicatorCheckBox, option, painter, widget);
        return;
    case QStyle::PE_IndicatorHeaderArrow:
        // Fallback
        if (option) {
            if (option->state.testFlags(State_UpArrow)) {
                drawPrimitive(PE_IndicatorArrowUp, option, painter, widget);
            } else if (option->state.testFlags(State_DownArrow)) {
                drawPrimitive(PE_IndicatorArrowDown, option, painter, widget);
            }
        }
        return;
    case QStyle::PE_IndicatorBranch: {
        // Fallback for items that do not provide enough context
        if (option && option->state.testFlag(QStyle::State_Children)) {
            icon = standardIcon(SP_ArrowForward, option, widget);
            if (option->state.testFlag(QStyle::State_Open)) {
                icon = standardIcon(SP_ArrowDown, option, widget);
            }
            const auto smallIconSize = pixelMetric(PM_SmallIconSize, option, widget);
            const auto iconSize = iconSizeForSize(QSize(smallIconSize, smallIconSize), icon);
            const auto arrowRect = centerRect(option->rect, iconSize.width(), iconSize.height());
            drawIcon(painter, arrowRect, icon, option->state.testFlag(QStyle::State_Enabled));
        }
        return;
    }
    default:
        break;
        // Unhandled:
        // QStyle::PE_PanelItemViewRow
        // QStyle::PE_IndicatorTabTear
        // QStyle::PE_IndicatorTabTearRight
        // QStyle::PE_IndicatorItemViewItemDrop
        // QStyle::PE_IndicatorDockWidgetResizeHandle
        // QStyle::PE_CustomBase
    }
    // Draw a plain icon
    if (!icon.isNull() && option) {
        drawIcon(painter, option->rect, icon, option->state.testFlag(QStyle::State_Enabled));
        return;
    }

    QCommonStyle::drawPrimitive(primitive, option, painter, widget);
}

void UnionStyle::drawIcon(QPainter *painter, const QRectF &rect, const QIcon &icon, bool enabled) const
{
    const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : qApp->devicePixelRatio();
    auto iconSize = rect.size();
    const QPixmap pixmap = icon.pixmap(iconSize.toSize(), dpr, enabled ? QIcon::Normal : QIcon::Disabled);
    painter->save();
    drawItemPixmap(painter, rect, Qt::AlignCenter, pixmap);
    painter->restore();
}

QSize UnionStyle::sizeFromContents(QStyle::ContentsType contentsType, const QStyleOption *option, const QSize &contentsSize, const QWidget *widget) const
{
    auto e = element(widget, option);
    if (!e) {
        e = fallbackElement<QStyle::ContentsType>(this, contentsType);
    }
    if (e) {
        e->update(option);
        if (auto size = e->contentsSize(option, contentsSize, contentsType); size) {
            return size->toSize();
        } else {
            qCDebug(UNION_QTWIDGETS) << "ContentType" << contentsType << "not handled by element" << e;
        }
    }

    // Unhandled
    // QStyle::CT_DialogButtons:
    // QStyle::CT_MdiControls:
    // QStyle::CT_CustomBase:
    return QCommonStyle::sizeFromContents(contentsType, option, contentsSize, widget);
}

QRect UnionStyle::subElementRect(QStyle::SubElement subElement, const QStyleOption *option, const QWidget *widget) const
{
    auto e = element(widget, option);
    if (e) {
        e->update(option);
        if (auto rect = e->subElementRect(option, subElement); rect) {
            return rect->toRect();
        } else {
            qCDebug(UNION_QTWIDGETS) << "SubElement" << subElement << "not handled by element" << e;
        }
    }

    return QCommonStyle::subElementRect(subElement, option, widget);
}

QRect UnionStyle::subControlRect(ComplexControl complexControl, const QStyleOptionComplex *option, SubControl subControl, const QWidget *widget) const
{
    auto e = element(widget, option);
    if (e) {
        e->update(option);
        if (auto rect = e->subControlRect(option, subControl); rect) {
            return rect->toRect();
        } else {
            qCDebug(UNION_QTWIDGETS) << "SubControl" << subControl << "not handled by element" << e;
        }
    }

    // TODO: Leave Dial and MDIControls to QCommonStyle for now
    return QCommonStyle::subControlRect(complexControl, option, subControl, widget);
}

int UnionStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const
{
    auto e = element(widget, option);
    if (e) {
        if (!e->element()) {
            e->update(option);
        }
        if (auto value = e->pixelMetric(option, metric); value) {
            return *value;
        } else {
            qCDebug(UNION_QTWIDGETS) << "Pixel metric" << metric << "not handled by element" << e;
        }
    }

    // Unimplemented, use QCommonStyle for now
    // QStyle::PM_MenuScrollerHeight
    // QStyle::PM_SpinBoxSliderHeight
    // QStyle::PM_ScrollView_ScrollBarSpacing
    // QStyle::PM_MdiSubWindowFrameWidth
    // QStyle::PM_MaximumDragDistance
    // QStyle::PM_SliderTickmarkOffset
    // QStyle::PM_SliderSpaceAvailable
    // QStyle::PM_DockWidgetHandleExtent
    // QStyle::PM_TabBarTabOverlap
    // QStyle::PM_TabBarBaseOverlap
    // QStyle::PM_MenuTearoffHeight
    // QStyle::PM_DialogButtonsSeparator // Deprecated
    // QStyle::PM_DialogButtonsButtonWidth // Deprecated
    // QStyle::PM_DialogButtonsButtonHeight // Deprecated
    // QStyle::PM_MdiSubWindowMinimizedWidth
    // QStyle::PM_DockWidgetTitleMargin
    // QStyle::PM_DockWidgetTitleBarButtonMargin
    // QStyle::PM_SubMenuOverlap
    // QStyle::PM_CustomBase
    // QStyle::PM_LayoutHorizontalSpacing
    // QStyle::PM_LayoutVerticalSpacing
    // QStyle::PM_LayoutLeftMargin
    // QStyle::PM_LayoutTopMargin
    // QStyle::PM_LayoutRightMargin
    // QStyle::PM_LayoutBottomMargin
    // Overrides
    switch (metric) {
        // If no QStyleOption is provided, return 1 so that we do not
        // take extra space when there is no need, but we have click area for the mouse.
    case QStyle::PM_DockWidgetSeparatorExtent:
        return 1;
    // Don't shift button text when sunken
    case QStyle::PM_TabBarTabShiftHorizontal:
    case QStyle::PM_TabBarTabShiftVertical:
    case QStyle::PM_ButtonShiftHorizontal:
    case QStyle::PM_ButtonShiftVertical:
    case QStyle::PM_TabBar_ScrollButtonOverlap:
    // Don't allow overlap
    case QStyle::PM_ScrollView_ScrollBarOverlap:
    case QStyle::PM_MenuBarPanelWidth:
        return 0;
    default:
        break;
    }
    return QCommonStyle::pixelMetric(metric, option, widget);
}

QIcon UnionStyle::standardIcon(QStyle::StandardPixmap pixmap, const QStyleOption *option, const QWidget *widget) const
{
    auto e = element(widget, option);
    if (!e) {
        e = fallbackElement<QStyle::StandardPixmap>(this, pixmap);
    }
    if (e) {
        e->update(option);
        if (auto p = e->standardPixmap(option, pixmap); p) {
            return *p;
        } else {
            qCDebug(UNION_QTWIDGETS) << "StandardPixmap" << pixmap << "not handled by element" << e;
        }
    }

    Qt::LayoutDirection direction = qApp->layoutDirection();
    if (option) {
        direction = option->direction;
    }
    auto name = standardPixmapToIconName(pixmap, direction);
    if (!name.isEmpty()) {
        return QIcon::fromTheme(name);
    }
    return QCommonStyle::standardIcon(pixmap, option, widget);
}

// Copied from Breeze.
// TODO: Make these adjustable!
int UnionStyle::styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget, QStyleHintReturn *returnData) const
{
    // Style hints we always want to handle globally
    switch (hint) {
    case QStyle::SH_Widget_ShareActivation:
        // If we don't handle this first, we end up in an infinite recursion as QtWidgets
        // helpfully requests this StyleHint whenever a window gets a child added,
        // including children that are not widgets, so we end up in an infinite
        // recursion when creating an element for a window.
        // I also have no idea what this is actually meant to do so we just return
        // the hardcoded default that QCommonStyle also has.
        return false;
    case QStyle::SH_ToolTip_WakeUpDelay:
        return QCommonStyle::styleHint(hint, option, widget, returnData);
    case QStyle::SH_UnderlineShortcut:
        return false;
    default:
        break;
    }

    auto e = element(widget, option);
    if (e) {
        if (!e->element()) {
            e->update(option);
        }
        if (auto h = e->styleHint(option, hint); h) {
            return h.value();
        } else {
            qCDebug(UNION_QTWIDGETS) << "StyleHint" << hint << "not handled by element" << e;
        }
    }

    switch (hint) {
    case SH_RubberBand_Mask: {
        if (auto mask = qstyleoption_cast<QStyleHintReturnMask *>(returnData)) {
            mask->region = option->rect;

            /*
             * need to check on widget before removing inner region
             * in order to still preserve rubberband in MainWindow and QGraphicsView
             * in QMainWindow because it looks better
             * in QGraphicsView because the painting fails completely otherwise
             */
            if (widget
                && (qobject_cast<const QAbstractItemView *>(widget->parent()) || qobject_cast<const QGraphicsView *>(widget->parent())
                    || qobject_cast<const QMainWindow *>(widget->parent()))) {
                return true;
            }

            // also check if widget's parent is some itemView viewport
            if (widget && widget->parent() && qobject_cast<const QAbstractItemView *>(widget->parent()->parent())
                && qobject_cast<const QAbstractItemView *>(widget->parent()->parent())->viewport() == widget->parent()) {
                return true;
            }

            // mask out center
            mask->region -= option->rect.adjusted(1, 1, -1, -1);

            return true;
        }
        return false;
    }
    case SH_ComboBox_ListMouseTracking:
        return true;
    case SH_MenuBar_MouseTracking:
        return true;
    case SH_Menu_Scrollable:
        return true;
    case SH_Menu_MouseTracking:
        return true;
    case SH_Menu_SubMenuPopupDelay:
        return 150;
    case SH_Menu_SloppySubMenus:
        return true;
    case SH_Menu_SupportsSections:
        return true;
    case SH_Widget_Animation_Duration:
        // 0 when the animation speed is set to instantaneous, which turns the animations off.
        return qRound(150 * Union::StyleRegistry::instance()->platform()->animationSpeedMultiplier());
    case SH_DialogButtonBox_ButtonsHaveIcons:
        return true;
    case SH_GroupBox_TextLabelVerticalAlignment:
        return Qt::AlignVCenter;
    case SH_ToolBox_SelectedPageTitleBold:
        return false;
    case SH_ScrollBar_MiddleClickAbsolutePosition:
        return true;
    case SH_ScrollView_FrameOnlyAroundContents:
        return false;
    case SH_MessageBox_TextInteractionFlags:
        return Qt::TextSelectableByMouse | Qt::LinksAccessibleByMouse;
    case SH_ProgressDialog_CenterCancelButton:
        return false;
    case SH_MessageBox_CenterButtons:
        return false;
    case SH_FocusFrame_AboveWidget:
        return true;
    case SH_FocusFrame_Mask:
        return false;
    case SH_RequestSoftwareInputPanel:
        return RSIP_OnMouseClick;
    case SH_TitleBar_NoBorder:
        return true;
    case SH_DockWidget_ButtonsHaveFrame:
        return false;
    case SH_ScrollBar_LeftClickAbsolutePosition:
        return true;
    case SH_UnderlineShortcut:
        return m_showMnemonics;
    case SH_FormLayoutFormAlignment:
        return Qt::AlignLeft | Qt::AlignTop;
    case SH_FormLayoutLabelAlignment:
        return Qt::AlignRight;
    case SH_FormLayoutFieldGrowthPolicy:
        return QFormLayout::ExpandingFieldsGrow;
    case SH_FormLayoutWrapPolicy:
        return QFormLayout::DontWrapRows;
    default:
        return QCommonStyle::styleHint(hint, option, widget, returnData);
    }
}

void UnionStyle::polish(QWidget *widget)
{
    m_dragFilter->installWidget(widget);

    if (widget) {
        // enable mouse over effects for all necessary widgets
        widget->setAttribute(Qt::WA_Hover);

        auto createAndSetElement = [this](QWidget *widget) {
            auto element = TypeMapping::createElementForWidget(this, widget);
            m_elements.insert(widget, element);
            connect(widget, &QWidget::destroyed, this, [this, widget]() {
                m_elements.remove(widget);
            });
            return element;
        };

        // Special case tab close buttons so they are handled by the tabbar instead of a separate element.
        if (widget->inherits("CloseButton") && widget->parentWidget() && widget->parentWidget()->inherits("QTabBar")) {
            auto e = element(widget->parentWidget(), nullptr);
            if (!e) {
                e = createAndSetElement(widget->parentWidget());
            }
            m_elements.insert(widget, e);
        }

        auto e = element(widget, nullptr);
        if (!e) {
            e = createAndSetElement(widget);
        }

        if (e && qobject_cast<QMainWindow *>(widget)) {
            // QMainWindow is a bit special and will not really get any other
            // calls from QStyle, so we update it here.
            e->update(nullptr);
        }

        if (widget->inherits("QComboBoxPrivateContainer")) {
            widget->setAttribute(Qt::WA_TranslucentBackground);
        }
        // Used to avoid korners bug, as the setAutoFillBackground is not rounded,
        // but the frame around it may be rounded.
        if (widget->parent()) {
            // Do not draw unnecessary background for QComboBoxListView
            if (widget->parent()->inherits("QComboBoxListView")) {
                widget->setAttribute(Qt::WA_TranslucentBackground);
                widget->setAutoFillBackground(false);
            }
        }

        // Avoid korners bug with spinboxes
        if (auto spinBox = qobject_cast<QAbstractSpinBox *>(widget)) {
            spinBox->setAutoFillBackground(false);
        }
    }
    if (qobject_cast<QScrollBar *>(widget)) {
        // remove opaque painting for scrollbars
        widget->setAttribute(Qt::WA_OpaquePaintEvent, false);
    }
    if (qobject_cast<QMenu *>(widget)) {
        widget->setAttribute(Qt::WA_TranslucentBackground);
    }

    QCommonStyle::polish(widget);
}

void UnionStyle::unpolish(QWidget *widget)
{
    m_dragFilter->uninstallWidget(widget);
    m_elements.remove(widget);
    QCommonStyle::unpolish(widget);
}

void UnionStyle::drawItemPixmap(QPainter *painter, const QRectF &rect, Qt::Alignment alignment, const QPixmap &pixmap) const
{
    // Try to align to physical pixels.
    auto dpr = pixmap.devicePixelRatio();
    QRectF pixmapRect = QRectF{rect.topLeft() * dpr, rect.size() * dpr}.toRect();
    QRectF aligned = alignedRect(alignment, pixmap.size(), pixmapRect).toRect();
    pixmapRect = aligned.intersected(pixmapRect);
    auto sourceRect = pixmapRect.translated(-aligned.topLeft());
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->drawPixmap({pixmapRect.topLeft() / dpr, pixmapRect.size() / dpr}, pixmap, sourceRect);
}

void UnionStyle::drawItemPixmap(QPainter *painter, const QRect &rect, int alignmentInt, const QPixmap &pixmap) const
{
    Qt::Alignment alignment{alignmentInt};
    // It would be more correct to use QStyleOption::direction, but we don't have that here.
    alignment = visualAlignment(QGuiApplication::layoutDirection(), alignment);
    drawItemPixmap(painter, QRectF{rect}, alignment, pixmap);
}

void UnionStyle::drawItemText(QPainter *painter,
                              const QRect &rect,
                              int flags,
                              const QPalette &pal,
                              bool enabled,
                              const QString &text,
                              QPalette::ColorRole textRole) const
{
    // Only toggle mnemonics for items that have it explicitly flagged
    auto flagControl = QFlags<Qt::TextFlag>(flags);
    if (flagControl.testFlag(Qt::TextHideMnemonic)) {
        if (m_showMnemonics) {
            flagControl.setFlag(Qt::TextHideMnemonic, false);
            flagControl.setFlag(Qt::TextShowMnemonic);
        }
    } else if (flagControl.testFlag(Qt::TextShowMnemonic)) {
        if (!m_showMnemonics) {
            flagControl.setFlag(Qt::TextShowMnemonic, false);
            flagControl.setFlag(Qt::TextHideMnemonic);
        }
    }
    QCommonStyle::drawItemText(painter, rect, flagControl, pal, enabled, text, textRole);
}

void UnionStyle::setMnemonics(bool enabled)
{
    if (m_showMnemonics != enabled) {
        m_showMnemonics = enabled;
        const auto widgets = qApp->topLevelWidgets();
        for (QWidget *widget : widgets) {
            widget->update();
        }
    }
}

bool UnionStyle::eventFilter(QObject *object, QEvent *event)
{
    switch (event->type()) {
    case QEvent::KeyPress:
        if (static_cast<QKeyEvent *>(event)->key() == Qt::Key_Alt) {
            setMnemonics(true);
        }
        break;

    case QEvent::KeyRelease:
        if (static_cast<QKeyEvent *>(event)->key() == Qt::Key_Alt) {
            setMnemonics(false);
        }
        break;

    case QEvent::ApplicationStateChange:
        setMnemonics(false);
        break;

    default:
        break;
    }
    return QCommonStyle::eventFilter(object, event);
}

QIcon UnionStyle::unionIcon(const Union::StylePropertyGroupPtr &properties, const QString &defaultName) const
{
    auto name = safePropertyLookup(properties, defaultName, &StylePropertyGroup::icon, &IconPropertyGroup::name);
    if (!name.isEmpty()) {
        QColor color = safePropertyLookup(properties, Union::Color{}, &StylePropertyGroup::display, &DisplayPropertyGroup::color).toQColor();
        if (!color.isValid()) {
            color = standardPalette().text().color();
        }
        return Union::StyleRegistry::instance()->platform()->platformIcon(name, color);
    }
    return QIcon::fromTheme(defaultName);
}

QString UnionStyle::standardPixmapToIconName(QStyle::StandardPixmap pixmap, Qt::LayoutDirection direction)
{
    static const QHash<QStyle::StandardPixmap, QString> hashMap{
        {QStyle::SP_MessageBoxInformation, u"dialog-information"_s},
        {QStyle::SP_MessageBoxWarning, u"dialog-warning"_s},
        {QStyle::SP_MessageBoxCritical, u"dialog-error"_s},
        {QStyle::SP_MessageBoxQuestion, u"dialog-question"_s},
        {QStyle::SP_DesktopIcon, u"desktop"_s},
        {QStyle::SP_TrashIcon, u"user-trash"_s},
        {QStyle::SP_ComputerIcon, u"computer"_s},
        {QStyle::SP_DriveFDIcon, u"media-floppy"_s},
        {QStyle::SP_DriveHDIcon, u"drive-harddisk"_s},
        {QStyle::SP_DriveCDIcon, u"drive-optical"_s},
        {QStyle::SP_DriveDVDIcon, u"drive-optical"_s},
        {QStyle::SP_DriveNetIcon, u"folder-network"_s},
        {QStyle::SP_DirOpenIcon, u"folder-open"_s},
        {QStyle::SP_DirLinkOpenIcon, u"folder-open"_s},
        {QStyle::SP_DirIcon, u"folder"_s},
        {QStyle::SP_DirLinkIcon, u"folder"_s},
        {QStyle::SP_DirClosedIcon, u"folder"_s},
        {QStyle::SP_FileIcon, u"text-plain"_s},
        {QStyle::SP_FileLinkIcon, u"text-plain"_s},
        {QStyle::SP_FileDialogToParent, u"go-parent-folder"_s},
        {QStyle::SP_FileDialogNewFolder, u"folder-add"_s},
        {QStyle::SP_FileDialogDetailedView, u"view-list-details"_s},
        {QStyle::SP_FileDialogInfoView, u"info"_s},
        {QStyle::SP_FileDialogContentsView, u"contents"_s},
        {QStyle::SP_FileDialogListView, u"view-list-details"_s},
        {QStyle::SP_DialogYesToAllButton, u"dialog-ok"_s},
        {QStyle::SP_DialogOkButton, u"dialog-ok"_s},
        {QStyle::SP_DialogNoToAllButton, u"dialog-cancel"_s},
        {QStyle::SP_DialogNoButton, u"dialog-cancel"_s},
        {QStyle::SP_DialogCancelButton, u"dialog-cancel"_s},
        {QStyle::SP_DialogDiscardButton, u"dialog-cancel"_s},
        {QStyle::SP_DialogIgnoreButton, u"dialog-cancel"_s},
        {QStyle::SP_DialogHelpButton, u"help-contextual"_s},
        {QStyle::SP_DialogOpenButton, u"document-open"_s},
        {QStyle::SP_DialogSaveButton, u"document-save"_s},
        {QStyle::SP_DialogCloseButton, u"dialog-close"_s},
        {QStyle::SP_DialogYesButton, u"dialog-ok-apply"_s},
        {QStyle::SP_DialogApplyButton, u"dialog-ok-apply"_s},
        {QStyle::SP_DialogRetryButton, u"chronometer-reset"_s},
        {QStyle::SP_BrowserReload, u"chronometer-reset"_s},
        {QStyle::SP_DialogResetButton, u"chronometer-reset"_s},
        {QStyle::SP_RestoreDefaultsButton, u"chronometer-reset"_s},
        {QStyle::SP_ArrowUp, u"arrow-up-symbolic"_s},
        {QStyle::SP_ArrowDown, u"arrow-down-symbolic"_s},
        {QStyle::SP_ArrowLeft, u"arrow-left-symbolic"_s},
        {QStyle::SP_ArrowRight, u"arrow-right-symbolic"_s},
        {QStyle::SP_DirHomeIcon, u"home"_s},
        {QStyle::SP_MediaPlay, u"media-playback-start"_s},
        {QStyle::SP_DialogAbortButton, u"process-stop"_s},
        {QStyle::SP_BrowserStop, u"process-stop"_s},
        {QStyle::SP_MediaStop, u"media-playback-stop"_s},
        {QStyle::SP_MediaPause, u"media-playback-pause"_s},
        {QStyle::SP_MediaSkipForward, u"media-skip-forward"_s},
        {QStyle::SP_MediaSkipBackward, u"media-skip-backward"_s},
        {QStyle::SP_MediaSeekForward, u"media-seek-forward"_s},
        {QStyle::SP_MediaSeekBackward, u"media-seek-backward"_s},
        {QStyle::SP_MediaVolume, u"player-volume"_s},
        {QStyle::SP_MediaVolumeMuted, u"player-volume-muted"_s},
        {QStyle::SP_LineEditClearButton, u"edit-clear"_s},
        {QStyle::SP_DialogSaveAllButton, u"document-save-all"_s},
        {QStyle::SP_FileDialogStart, direction == Qt::LayoutDirection::RightToLeft ? u"arrow-left-symbolic"_s : u"arrow-right-symbolic"_s},
        {QStyle::SP_ArrowForward, direction == Qt::LayoutDirection::RightToLeft ? u"arrow-left-symbolic"_s : u"arrow-right-symbolic"_s},
        {QStyle::SP_ArrowBack, direction == Qt::LayoutDirection::RightToLeft ? u"arrow-right-symbolic"_s : u"arrow-left-symbolic"_s},
        {QStyle::SP_FileDialogBack, direction == Qt::LayoutDirection::RightToLeft ? u"arrow-right-symbolic"_s : u"arrow-left-symbolic"_s},
        {QStyle::SP_FileDialogEnd, direction == Qt::LayoutDirection::RightToLeft ? u"arrow-right-symbolic"_s : u"arrow-left-symbolic"_s},
    };
    return hashMap.value(pixmap, QString{});
}
