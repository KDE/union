// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#include "MainWindowElement.h"

#include <QLayout>
#include <QMainWindow>
#include <QToolBar>

#include <StyleRegistry.h>

using namespace Qt::StringLiterals;
using namespace Union::Widgets;

static TypeMapping::Registration mainWindowRegistration{[] {
    TypeMapping::registerWidgetToElement<MainWindowElement, QMainWindow>();
    TypeMapping::registerFallbackElement<MainWindowElement, QStyle::StyleHint, QStyle::SH_Widget_ShareActivation>();
}};

MainWindowElement::MainWindowElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
    if (widget) {
        widget->installEventFilter(this);
    }
}

void MainWindowElement::update(const QStyleOption *option)
{
    auto e = ensureElement();
    e->setType(ElementNames::ApplicationWindow);

    e->setElementNamespace(StyleRegistry::applicationId());

    if (auto mw = qobject_cast<QMainWindow *>(widget())) {
        e->setHint(u"inactive"_s, !mw->isActiveWindow());

        bool topToolBarFound = false;
        auto l = mw->layout();
        for (int i = 0; i < l->count(); ++i) {
            auto item = l->itemAt(i);

            auto toolBar = qobject_cast<QToolBar *>(item->widget());
            if (toolBar && mw->toolBarArea(toolBar) == Qt::TopToolBarArea) {
                topToolBarFound = true;
            }
        }
        e->setHint(u"without-toolbar"_s, !topToolBarFound);
    }

    AbstractElement::update(option);
}

std::optional<int> MainWindowElement::styleHint([[maybe_unused]] const QStyleOption *option, QStyle::StyleHint styleHint) const
{
    if (styleHint == QStyle::SH_Widget_ShareActivation) {
        return false;
    }

    return std::nullopt;
}

bool MainWindowElement::eventFilter(QObject *target, QEvent *event)
{
    if (event->type() == QEvent::WindowActivate || event->type() == QEvent::WindowDeactivate) {
        update(nullptr);
    }

    return AbstractElement::eventFilter(target, event);
}
