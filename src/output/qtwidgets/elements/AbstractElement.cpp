// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#include "AbstractElement.h"

#include <QApplication>

#include <StyleRegistry.h>

#include "UnionGraphicsEffect.h"

#include "qtwidgets_logging.h"

using namespace Qt::StringLiterals;
using namespace Union::Widgets;
using namespace Union::Properties;

AbstractElement::AbstractElement(const UnionStyle *style, QWidget *widget)
    : QObject(nullptr)
    , m_style(style)
    , m_widget(widget)
{
}

const UnionStyle *AbstractElement::style() const
{
    return m_style;
}

QWidget *AbstractElement::widget() const
{
    return m_widget;
}

bool AbstractElement::isVisible() const
{
    if (m_explicitVisible) {
        return m_explicitVisible.value();
    }

    return propertyWrapper().isVisible();
}

bool AbstractElement::hasExplicitVisibility() const
{
    return m_explicitVisible.has_value();
}

void AbstractElement::setVisible(bool visible)
{
    if (m_explicitVisible == visible) {
        return;
    }

    m_explicitVisible = visible;
    m_layoutDirty = true;
}

void AbstractElement::resetVisible()
{
    m_explicitVisible = std::nullopt;
}

bool AbstractElement::isEnabled() const
{
    if (m_explicitEnabled) {
        return m_explicitEnabled.value();
    }

    if (widget()) {
        return widget()->isEnabled();
    }

    return true;
}

void AbstractElement::setEnabled(bool enabled)
{
    if (enabled == m_explicitEnabled) {
        return;
    }

    m_explicitEnabled = enabled;
    m_changed = true;
}

void AbstractElement::resetEnabled()
{
    if (m_explicitEnabled) {
        m_explicitEnabled = std::nullopt;
        m_changed = true;
    }
}

AbstractElement::AbstractElementFlags AbstractElement::flags() const
{
    return m_flags;
}

void AbstractElement::setFlags(AbstractElementFlags newFlags)
{
    m_flags = newFlags;
}

void AbstractElement::setFlag(AbstractElementFlag flag, bool apply)
{
    m_flags.setFlag(flag, apply);
}

bool AbstractElement::isFlagSet(AbstractElementFlag flag) const
{
    return m_flags.testFlag(flag);
}

Union::Element::Ptr AbstractElement::element() const
{
    return m_element;
}

Union::Element::Ptr AbstractElement::ensureElement()
{
    if (!m_element) {
        setElement(Union::Element::create());
    }
    return m_element;
}

AbstractElement::Ptr Union::Widgets::AbstractElement::parentElement() const
{
    if (auto parent = m_parentElement.lock()) {
        return parent;
    } else if (widget()) {
        auto parentWidget = widget()->parentWidget();
        auto parentElement = style()->element(parentWidget, nullptr);
        while (parentWidget && !parentElement) {
            parentWidget = parentWidget->parentWidget();
            parentElement = style()->element(parentWidget, nullptr);
        }

        if (parentElement) {
            return parentElement;
        }
    }

    return nullptr;
}

QList<AbstractElement::Ptr> AbstractElement::childElements() const
{
    return m_childElements;
}

void AbstractElement::addChildElement(const AbstractElement::Ptr &element)
{
    if (!element) {
        return;
    }

    m_childElements.append(element);
    element->setParentElement(shared_from_this());
    m_changed = true;
    m_layoutDirty = true;
}

void AbstractElement::removeChildElement(const AbstractElement::Ptr &element)
{
    if (!element) {
        return;
    }

    m_childElements.removeAll(element);
    element->setParentElement(nullptr);
    m_changed = true;
    m_layoutDirty = true;
}

StyleGroupWrapper AbstractElement::propertyWrapper() const
{
    if (!m_element && parentElement()) {
        return parentElement()->propertyWrapper();
    } else {
        return m_elementProperties;
    }
}

Union::StylePropertyGroupPtr AbstractElement::properties() const
{
    if (!m_element && parentElement()) {
        return parentElement()->properties();
    } else {
        return m_elementProperties.properties();
    }
}

QRectF AbstractElement::rect() const
{
    return m_rect;
}

void AbstractElement::setRect(const QRectF &newRect)
{
    if (newRect == m_rect) {
        return;
    }

    m_rect = newRect;

    if (!m_flags.testFlag(AbstractElementFlag::SubElement)) {
        m_layoutDirty = true;
        m_changed = true;
    }
}

Qt::LayoutDirection AbstractElement::direction() const
{
    return m_direction;
}

bool AbstractElement::isDirty() const
{
    return m_changed;
}

void AbstractElement::markDirty()
{
    m_changed = true;
}

void AbstractElement::markLayoutDirty()
{
    m_layoutDirty = true;
}

void AbstractElement::update(const QStyleOption *option)
{
    if (option && !m_flags.testFlag(AbstractElementFlag::SubElement)) {
        m_direction = option->direction;
        setRect(option->rect);

        if (m_element) {
            m_element->setStates(states(option));
        }
    }

    if (m_changed) {
        auto propertiesChanged = queryProperties();

        // Since the changes to this element may cause the style rules that apply
        // to a child element to change, we need to force all child elements and
        // child widgets with an element to be updated, regardless of if they
        // have any changes themselves.
        for (const auto &child : std::as_const(m_childElements)) {
            if (propertiesChanged) {
                child->markDirty();
            }
            child->update(option);
        }

        if (!propertiesChanged) {
            if (m_layoutDirty) {
                doLayout();
            }
            m_changed = false;
            return;
        }

        if (m_widget) {
            const auto children = m_widget->children();
            for (const auto &child : children) {
                if (auto element = style()->element(qobject_cast<QWidget *>(child), nullptr)) {
                    element->markDirty();
                }
            }
        }

        doLayout();

        if (m_widget) {
            auto effect = qobject_cast<UnionGraphicsEffect *>(m_widget->graphicsEffect());
            if (effect) {
                effect->setDrawRect(m_rect);
                effect->setProperties(m_elementProperties.properties());
            }
        }

        m_changed = false;
    }
}

bool AbstractElement::draw([[maybe_unused]] const QStyleOption *option, [[maybe_unused]] QPainter *painter, [[maybe_unused]] DrawVariant what) const
{
    return false;
}

std::optional<QSizeF> AbstractElement::contentsSize([[maybe_unused]] const QStyleOption *option,
                                                    QSizeF contentsSizeFromStyle,
                                                    [[maybe_unused]] QStyle::ContentsType contentsType) const
{
    return m_elementProperties.adjustSize(contentsSizeFromStyle, m_flags.testFlag(AbstractElementFlag::ContentsSizeIncludesAveragePadding));
}

std::optional<QRectF> AbstractElement::subElementRect([[maybe_unused]] const QStyleOption *option, [[maybe_unused]] QStyle::SubElement element) const
{
    return std::nullopt;
}

std::optional<QRectF> AbstractElement::subControlRect([[maybe_unused]] const QStyleOption *option, [[maybe_unused]] QStyle::SubControl subControl) const
{
    return std::nullopt;
}

std::optional<qreal> AbstractElement::pixelMetric([[maybe_unused]] const QStyleOption *option, [[maybe_unused]] QStyle::PixelMetric pixelMetric) const
{
    return std::nullopt;
}

std::optional<int> AbstractElement::styleHint([[maybe_unused]] const QStyleOption *option, [[maybe_unused]] QStyle::StyleHint styleHint) const
{
    return std::nullopt;
}

std::optional<QIcon> AbstractElement::standardPixmap([[maybe_unused]] const QStyleOption *option, [[maybe_unused]] QStyle::StandardPixmap pixmap) const
{
    return std::nullopt;
}

bool AbstractElement::eventFilter(QObject *target, QEvent *event)
{
    if (event->type() == ElementChangedEvent::s_type) {
        m_changed = true;
    }

    return QObject::eventFilter(target, event);
}

bool AbstractElement::queryProperties()
{
    if (!m_changed) {
        return false;
    }

    ElementQuery query(StyleRegistry::instance()->defaultStyle());

    Union::ElementList elements;
    if (m_element) {
        elements.append(m_element);
    }

    auto parent = parentElement();
    while (parent) {
        if (parent->element()) {
            elements.prepend(parent->element());
        }
        parent = parent->parentElement();
    }

    if (elements.isEmpty()) {
        return false;
    }

    query.setElements(elements);
    query.execute();

    if (query.properties() != m_elementProperties.properties()) {
        m_elementProperties = query.properties();
        return true;
    } else {
        return false;
    }
}

void AbstractElement::setElement(const Union::Element::Ptr &element)
{
    if (element == m_element) {
        return;
    }

    if (m_element) {
        m_element->removeEventFilter(this);
    }

    m_element = element;
    if (m_element) {
        m_element->installEventFilter(this);
    }

    m_changed = true;
    m_layoutDirty = true;
}

void AbstractElement::setParentElement(const AbstractElement::Ptr &newParentElement)
{
    if (newParentElement == m_parentElement.lock()) {
        return;
    }

    m_parentElement = newParentElement;
    m_changed = true;
}

void AbstractElement::drawBackground(QPainter *painter, UnionPainter::Parts parts) const
{
    if (!isVisible()) {
        return;
    }

    UnionPainter unionPainter(painter, m_elementProperties.properties());
    unionPainter.setParts(parts);
    unionPainter.setRect(m_rect);
    unionPainter.draw();
}

QRectF AbstractElement::visualRect(const std::shared_ptr<AbstractElement> &childElement) const
{
    if (!childElement) {
        return {};
    }

    return UnionStyle::visualRect(m_direction, m_rect, childElement->rect());
}

Union::Element::States AbstractElement::states(const QStyleOption *option) const
{
    Union::Element::States states;
    if (option) {
        auto state = option->state;
        states.setFlag(Element::State::Hovered, state.testFlag(QStyle::State_MouseOver));
        states.setFlag(Element::State::ActiveFocus, state.testFlag(QStyle::State_HasFocus));
        states.setFlag(Element::State::VisualFocus, state.testFlag(QStyle::State_KeyboardFocusChange) && state.testFlag(QStyle::State_HasFocus));
        states.setFlag(Element::State::Pressed, state.testFlag(QStyle::State_Sunken));
        states.setFlag(Element::State::Checked, state.testFlag(QStyle::State_On));

        if (state.testFlag(QStyle::State_Raised)) {
            states.setFlag(Element::State::Pressed, false);
        }

        if (state.testFlag(QStyle::State_Off)) {
            states.setFlag(Union::Element::State::Checked, false);
        }
    }

    // State_Enabled of StyleOption is unreliable, instead read the enabled
    // state from the widget, unless explicitly set.
    states.setFlag(Union::Element::State::Disabled, !isEnabled());

    return states;
}

const WidgetsLayouter &AbstractElement::layout() const
{
    return m_layout;
}

void AbstractElement::doLayout()
{
    if (m_flags.testFlag(AbstractElementFlag::SubElement)) {
        return;
    }

    if (!m_layoutDirty) {
        return;
    }

    m_layout.update(this);
    m_layoutDirty = false;
}
