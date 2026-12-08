// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2025 Martin Sh <hemisputnik@proton.me>

#include "mainwindow.h"

#include <QApplication>
#include <QBoxLayout>
#include <QListView>
#include <QMenuBar>
#include <QStackedWidget>
#include <QStandardItemModel>

#include "buttonspage.h"
#include "checkablepage.h"
#include "listpage.h"
#include "numberpage.h"
#include "tabspage.h"
#include "textpage.h"
#include "widgetpage.h"

using namespace Qt::StringLiterals;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    resize(1280, 720);
    setWindowTitle(u"Union QtWidgets Gallery"_s);

    auto *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    auto *mainLayout = new QHBoxLayout();
    centralWidget->setLayout(mainLayout);

    QList<WidgetPage *> pages;
    pages.append(new ButtonsPage(this));
    pages.append(new TextPage(this));
    pages.append(new NumberPage(this));
    pages.append(new CheckablePage(this));
    pages.append(new ListPage(this));
    pages.append(new TabsPage(this));

    auto *tabModel = new QStandardItemModel(this);
    auto *contents = new QStackedWidget(this);

    for (auto *page : pages) {
        auto *item = new QStandardItem(page->title());
        item->setEditable(false);
        tabModel->appendRow(item);
        contents->addWidget(page);
    }

    auto *tabList = new QListView(this);
    tabList->setModel(tabModel);
    connect(tabList, &QListView::clicked, this, [contents](const QModelIndex &index) {
        contents->setCurrentIndex(index.row());
    });

    mainLayout->addWidget(tabList);
    mainLayout->addWidget(contents, 1);

    auto mb = menuBar();
    auto menu = mb->addMenu(u"&File"_s);
    menu->addAction(QIcon::fromTheme(u"document-open"_s), u"Open…"_s)->setEnabled(false);
    menu->addAction(QIcon::fromTheme(u"document-save"_s), u"Save"_s)->setEnabled(false);
    menu->addAction(u"Quit"_s, this, []() {
        qApp->quit();
    });

    menu = mb->addMenu(u"&Page"_s);
    menu->addAction(u"Buttons"_s, this, [contents]() {
        contents->setCurrentIndex(0);
    });
    menu->addAction(u"Text"_s, this, [contents]() {
        contents->setCurrentIndex(1);
    });
    menu->addAction(u"Numeric Editors"_s, this, [contents]() {
        contents->setCurrentIndex(2);
    });
    menu->addAction(u"Checkable"_s, this, [contents]() {
        contents->setCurrentIndex(3);
    });
    menu->addAction(u"Lists"_s, this, [contents]() {
        contents->setCurrentIndex(4);
    });
    menu->addAction(u"Tabs"_s, this, [contents]() {
        contents->setCurrentIndex(5);
    });

    menu = mb->addMenu(u"&Help"_s);
    menu->addAction(u"About"_s);
}

#include "moc_mainwindow.cpp"
