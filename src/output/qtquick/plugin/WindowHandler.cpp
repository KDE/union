// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#include "WindowHandler.h"

#include <QQuickRenderControl>

#include <StyleRegistry.h>

#include "QuickElement.h"

using namespace Union::Quick;
using namespace Qt::StringLiterals;

class WindowInactiveHint : public ElementHint
{
    Q_OBJECT

public:
    WindowInactiveHint(QWindow *window, QObject *parent)
        : ElementHint(parent)
        , m_window(window)
    {
        setName(u"inactive"_s);
        m_window->installEventFilter(this);
        setWhen(!m_window->isActive());
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        // Apparently the actual window being activated/deactivated doesn't get
        // the activated/deactivated events, so instead use FocusIn/FocusOut
        // that seem to correspond to the same.
        if (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut) {
            setWhen(!m_window->isActive());
        }

        return ElementHint::eventFilter(watched, event);
    }

private:
    QWindow *m_window;
};

WindowHandler::WindowHandler()
    : QObject(nullptr)
{
}

WindowHandler::~WindowHandler() = default;

void WindowHandler::initialize()
{
}

void WindowHandler::addWindow(QQuickWindow *window)
{
    if (!window) {
        return;
    }

    if (m_windows.contains(window)) {
        return;
    }

    auto renderWindow = QQuickRenderControl::renderWindowFor(window);
    if (!renderWindow) {
        renderWindow = window;
    }

    // If the window is part of a QQuickWidget, we want the parent window of the
    // widget. If the parent window isn't properly initialized yet, we end up
    // with the incorrect render window, so skip initialization and hope another
    // element initializes things at the correct time.
    if (renderWindow->inherits("QQuickWidgetOffscreenWindow")) {
        return;
    }

    WindowData data;
    data.quickWindow = window;
    data.renderWindow = renderWindow;

    // Add an "inactive" hint to the window, that can be used by styles to
    // change appearance whenever the window becomes inactive.
    //
    // TODO: This should be handled by media queries rather than a hint.
    bool created = false;
    auto element = qobject_cast<QuickElement *>(qmlAttachedPropertiesObject<QuickElement>(window, false));
    if (!element) {
        created = true;
        element = qobject_cast<QuickElement *>(qmlAttachedPropertiesObject<QuickElement>(window));
    }
    // Windows are basically the root elements of our applications. Ensure we
    // set the right namespace on them for application specific styling to work.
    element->setElementNamespace(StyleRegistry::applicationId());

    data.inactiveHint = new WindowInactiveHint(data.renderWindow, element);
    QQmlListReference(element, "hints").append(data.inactiveHint);

    // Ensure componentCompleted() is called when a new element was created for
    // the window. QML apparently does not ensure this itself so we end up with
    // partially initialized Elements that don't work correctly if we do not do
    // this.
    if (created) {
        element->componentComplete();
    }

    connect(window, &QQuickWindow::destroyed, this, &WindowHandler::removeWindow);

    m_windows.insert(window, std::move(data));
}

void WindowHandler::removeWindow(QObject *window)
{
    m_windows.remove(window);
}

void WindowHandler::startSystemMove(QQuickItem *item)
{
    if (!item) {
        return;
    }

    auto quickWindow = item->window();
    if (!quickWindow) {
        return;
    }

    auto renderWindow = QQuickRenderControl::renderWindowFor(quickWindow);
    if (!renderWindow) {
        renderWindow = quickWindow;
    }

    renderWindow->startSystemMove();
}

std::shared_ptr<WindowHandler> Union::Quick::WindowHandler::instance()
{
    static std::shared_ptr<WindowHandler> inst = std::make_shared<WindowHandler>();
    return inst;
}

#include "WindowHandler.moc"
