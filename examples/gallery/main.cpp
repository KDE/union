// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2025 Arjen Hiemstra <ahiemstra@heimr.nl>

#include <QApplication>
#include <QCommandLineParser>
#include <QQmlApplicationEngine>

using namespace Qt::StringLiterals;

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setOrganizationDomain(u"org.kde.union"_s);
    app.setApplicationName(u"gallery"_s);

    QQmlApplicationEngine engine;
    engine.loadFromModule("org.kde.union.gallery", "Main");

    return app.exec();
}
