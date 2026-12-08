// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2025 Martin Sh <hemisputnik@proton.me>

#include "tabspage.h"

#include <QBoxLayout>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>

using namespace Qt::StringLiterals;

TabsPage::TabsPage(QWidget *parent)
    : WidgetPage(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    auto directionCombo = new QComboBox{this};
    directionCombo->addItem(u"Top"_s, QTabWidget::TabPosition::North);
    directionCombo->addItem(u"Bottom"_s, QTabWidget::TabPosition::South);
    directionCombo->addItem(u"Left"_s, QTabWidget::TabPosition::West);
    directionCombo->addItem(u"Right"_s, QTabWidget::TabPosition::East);

    connect(directionCombo, &QComboBox::currentIndexChanged, this, [this, directionCombo]() {
        m_mutableTabs->setTabPosition(directionCombo->currentData().value<QTabWidget::TabPosition>());
        m_immutableTabs->setTabPosition(directionCombo->currentData().value<QTabWidget::TabPosition>());
    });

    layout->addWidget(directionCombo);

    m_mutableTabs = new QTabWidget(this);
    m_mutableTabs->addTab(new QLabel(u"One day"_s), QIcon::fromTheme(QStringLiteral("document-save")), QStringLiteral("Tab 1"));
    m_mutableTabs->addTab(new QLabel(u"I went to the park"_s), QIcon::fromTheme(QStringLiteral("document-save")), QStringLiteral("Tab 2"));
    m_mutableTabs->addTab(new QLabel(u"The park had"_s), QStringLiteral("Tab 3"));
    m_mutableTabs->addTab(new QLabel(u"Many pine trees"_s), QStringLiteral("Tab 4"));
    m_mutableTabs->setTabsClosable(true);
    m_mutableTabs->setMovable(true);
    m_mutableTabs->setTabBarAutoHide(true);
    // m_mutableTabs->setUsesScrollButtons(true);

    auto newTabButton = new QPushButton(QIcon::fromTheme(u"tab-new-symbolic"_s), u"New Tab"_s, m_mutableTabs);
    connect(newTabButton, &QPushButton::clicked, this, [this]() {
        m_mutableTabs->addTab(new QLabel(u"New Tab"_s), u"New Tab"_s);
        m_immutableTabs->addTab(new QLabel(u"New Tab"_s), u"New Tab"_s);
    });
    m_mutableTabs->setCornerWidget(newTabButton);

    connect(m_mutableTabs, &QTabWidget::tabCloseRequested, this, [this](int index) {
        m_mutableTabs->removeTab(index);
    });

    layout->addWidget(m_mutableTabs);

    m_immutableTabs = new QTabWidget(this);
    m_immutableTabs->addTab(new QLabel(QStringLiteral("One day")), QIcon::fromTheme(QStringLiteral("document-save")), QStringLiteral("Tab 1"));
    m_immutableTabs->addTab(new QLabel(QStringLiteral("I went to the park")), QIcon::fromTheme(QStringLiteral("document-save")), QStringLiteral("Tab 2"));
    m_immutableTabs->addTab(new QLabel(QStringLiteral("The park had")), QStringLiteral("Tab 3"));
    m_immutableTabs->addTab(new QLabel(QStringLiteral("Many pine trees")), QStringLiteral("Tab 4"));
    m_immutableTabs->setTabsClosable(false);
    m_immutableTabs->setMovable(false);
    m_immutableTabs->setDocumentMode(true);
    m_immutableTabs->tabBar()->setExpanding(true);
    layout->addWidget(m_immutableTabs);

    layout->addStretch(1);
}

QString TabsPage::title()
{
    return QStringLiteral("Tabs");
}

#include "moc_tabspage.cpp"
