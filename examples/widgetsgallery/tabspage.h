// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2025 Martin Sh <hemisputnik@proton.me>

#pragma once

#include <QTabWidget>

#include "widgetpage.h"

class TabsPage : public WidgetPage
{
    Q_OBJECT

public:
    TabsPage(QWidget *parent = nullptr);

    QString title() override;

private:
    QTabWidget *m_mutableTabs = nullptr;
    QTabWidget *m_immutableTabs = nullptr;
};
