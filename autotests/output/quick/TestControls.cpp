// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>
// SPDX-FileCopyrightText: 2026 Eike Hein <hein@kde.org>

#include <QtTest>

#include <QQmlComponent>
#include <QQmlEngine>
#include <QStandardItemModel>

#include <memory>

#include <Style.h>
#include <StyleLoader.h>
#include <StyleRegistry.h>

#include "QuickElement.h"

using namespace Qt::StringLiterals;

class TestStyleLoader : public Union::StyleLoader
{
public:
    bool load([[maybe_unused]] std::shared_ptr<Union::Style> theme) override
    {
        return true;
    }
};

class TestControls : public QObject
{
    Q_OBJECT

    QQmlEngine m_engine;

private Q_SLOTS:
    void initTestCase()
    {
        qputenv("UNION_DISABLE_INPUT_PLUGINS", "1");
        qputenv("UNION_STYLE_NAME", "test");

        Union::StyleRegistry::instance()->load();

        auto testStyle = Union::Style::create(std::filesystem::path("test"), std::make_unique<TestStyleLoader>());
        Union::StyleRegistry::instance()->addStyle(testStyle);
    }

    void testFeedbackHints_data()
    {
        QTest::addColumn<QString>("control");

        QTest::addRow("TextField") << u"TextField"_s;
        QTest::addRow("TextArea") << u"TextArea"_s;
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
        QTest::addRow("SearchField") << u"SearchField"_s;
#endif
        QTest::addRow("SpinBox") << u"SpinBox"_s;
#if QT_VERSION >= QT_VERSION_CHECK(6, 11, 0)
        QTest::addRow("DoubleSpinBox") << u"DoubleSpinBox"_s;
#endif
        QTest::addRow("ComboBox") << u"ComboBox"_s;
    }

    void testFeedbackHints()
    {
        QFETCH(QString, control);

        QQmlComponent component(&m_engine);
        component.setData((u"import org.kde.union\n" + control + u" {}\n").toUtf8(), QUrl{});

        std::unique_ptr<QObject> instance{component.create()};
        QVERIFY2(instance, qPrintable(component.errorString()));

        auto element = qobject_cast<Union::Quick::QuickElement *>(qmlAttachedPropertiesObject<Union::Quick::QuickElement>(instance.get()));
        QVERIFY(element);

        for (const auto &name : {u"positive"_s, u"negative"_s}) {
            auto hint = element->hint(name);
            QVERIFY(hint);
            QVERIFY(!hint->property("when").toBool());
            QVERIFY(!element->activeHints().contains(name));

            QVERIFY(hint->setProperty("when", true));
            QTRY_VERIFY(element->activeHints().contains(name));

            QVERIFY(hint->setProperty("when", false));
            QTRY_VERIFY(!element->activeHints().contains(name));
        }
    }

    void testControls_data()
    {
        QTest::addColumn<QString>("control");
        QTest::addColumn<QVariantMap>("initialProperties");

        QTest::addRow("AbstractButton") << "AbstractButton" << QVariantMap{};
        QTest::addRow("ActionGroup") << "ActionGroup" << QVariantMap{};
        QTest::addRow("Action") << "Action" << QVariantMap{};
        QTest::addRow("ApplicationWindow") << "ApplicationWindow" << QVariantMap{};
        QTest::addRow("BusyIndicator") << "BusyIndicator" << QVariantMap{};
        QTest::addRow("Button") << "Button" << QVariantMap{};
        QTest::addRow("CheckBox") << "CheckBox" << QVariantMap{};
        QTest::addRow("CheckDelegate") << "CheckDelegate" << QVariantMap{};
        QTest::addRow("ComboBox") << "ComboBox" << QVariantMap{};
        QTest::addRow("Container") << "Container" << QVariantMap{};
        QTest::addRow("Control") << "Control" << QVariantMap{};
        QTest::addRow("DayOfWeekRow") << "DayOfWeekRow" << QVariantMap{};
        QTest::addRow("DelayButton") << "DelayButton" << QVariantMap{};
        QTest::addRow("DialogButtonBox") << "DialogButtonBox" << QVariantMap{};
        QTest::addRow("Dial") << "Dial" << QVariantMap{};
        QTest::addRow("Dialog") << "Dialog" << QVariantMap{};
#if QT_VERSION >= QT_VERSION_CHECK(6, 11, 0)
        QTest::addRow("DoubleSpinBox") << "DoubleSpinBox" << QVariantMap{};
#endif
        QTest::addRow("Drawer") << "Drawer" << QVariantMap{};
        QTest::addRow("Frame") << "Frame" << QVariantMap{};
        QTest::addRow("GroupBox") << "GroupBox" << QVariantMap{};
        QTest::addRow("HorizontalHeaderView") << "HorizontalHeaderView" << QVariantMap{};
        QTest::addRow("ItemDelegate") << "ItemDelegate" << QVariantMap{};
        QTest::addRow("Label") << "Label" << QVariantMap{};
        QTest::addRow("MenuBarItem") << "MenuBarItem" << QVariantMap{};
        QTest::addRow("MenuBar") << "MenuBar" << QVariantMap{};
        QTest::addRow("MenuItem") << "MenuItem" << QVariantMap{};
        QTest::addRow("Menu") << "Menu" << QVariantMap{};
        QTest::addRow("MenuSeparator") << "MenuSeparator" << QVariantMap{};
        QTest::addRow("MonthGrid") << "MonthGrid" << QVariantMap{};
        QTest::addRow("PageIndicator") << "PageIndicator" << QVariantMap{};
        QTest::addRow("Page") << "Page" << QVariantMap{};
        QTest::addRow("Pane") << "Pane" << QVariantMap{};
        QTest::addRow("Popup") << "Popup" << QVariantMap{};
        QTest::addRow("ProgressBar") << "ProgressBar" << QVariantMap{};
        QTest::addRow("RadioButton") << "RadioButton" << QVariantMap{};
        QTest::addRow("RadioDelegate") << "RadioDelegate" << QVariantMap{};
        QTest::addRow("RangeSlider") << "RangeSlider" << QVariantMap{};
        QTest::addRow("RoundButton") << "RoundButton" << QVariantMap{};
        QTest::addRow("ScrollBar") << "ScrollBar" << QVariantMap{};
        QTest::addRow("ScrollIndicator") << "ScrollIndicator" << QVariantMap{};
        QTest::addRow("ScrollView") << "ScrollView" << QVariantMap{};
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
        QTest::addRow("SearchField") << "SearchField" << QVariantMap{};
#endif
        QTest::addRow("SelectionRectangle") << "SelectionRectangle" << QVariantMap{};
        QTest::addRow("Slider") << "Slider" << QVariantMap{};
        QTest::addRow("SpinBox") << "SpinBox" << QVariantMap{};
        QTest::addRow("SplitView") << "SplitView" << QVariantMap{};
        QTest::addRow("StackView") << "StackView" << QVariantMap{};
        QTest::addRow("SwipeDelegate") << "SwipeDelegate" << QVariantMap{};
        QTest::addRow("SwipeView") << "SwipeView" << QVariantMap{};
        QTest::addRow("SwitchDelegate") << "SwitchDelegate" << QVariantMap{};
        QTest::addRow("Switch") << "Switch" << QVariantMap{};
        QTest::addRow("TabBar") << "TabBar" << QVariantMap{};
        QTest::addRow("TabButton") << "TabButton" << QVariantMap{};
        QTest::addRow("TextArea") << "TextArea" << QVariantMap{};
        QTest::addRow("TextField") << "TextField" << QVariantMap{};
        QTest::addRow("ToolBar") << "ToolBar" << QVariantMap{};
        QTest::addRow("ToolButton") << "ToolButton" << QVariantMap{};
        QTest::addRow("ToolSeparator") << "ToolSeparator" << QVariantMap{};
        QTest::addRow("ToolTip") << "ToolTip" << QVariantMap{};
        QTest::addRow("Tumbler") << "Tumbler" << QVariantMap{};
        QTest::addRow("VerticalHeaderView") << "VerticalHeaderView" << QVariantMap{};
        QTest::addRow("WeekNumberColumn") << "WeekNumberColumn" << QVariantMap{};

        // These have required properties and thus require initial properties
        // auto testModel = new QStandardItemModel{};
        QTest::addRow("TableViewDelegate") << "TableViewDelegate"
                                           << QVariantMap{
                                                  {u"row"_s, 0},
                                                  {u"column"_s, 0},
                                                  {u"selected"_s, false},
                                                  {u"current"_s, false},
                                                  {u"editing"_s, false},
                                                  {u"model"_s, QVariantMap{}},
                                                  {u"tableView"_s, QVariant::fromValue(nullptr)},
                                              };
        QTest::addRow("TreeViewDelegate") << "TreeViewDelegate"
                                          << QVariantMap{
                                                 {u"row"_s, 0},
                                                 {u"depth"_s, 0},
                                                 {u"selected"_s, false},
                                                 {u"current"_s, false},
                                                 {u"editing"_s, false},
                                                 {u"expanded"_s, false},
                                                 {u"hasChildren"_s, false},
                                                 {u"isTreeNode"_s, false},
                                                 {u"model"_s, QVariantMap{}},
                                                 {u"treeView"_s, QVariant::fromValue(nullptr)},
                                             };

#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
        QTest::addRow("HorizontalHeaderViewDelegate") << "HorizontalHeaderViewDelegate"
                                                      << QVariantMap{{u"headerView"_s, QVariant::fromValue(nullptr)},
                                                                     {u"column"_s, 0},
                                                                     {u"row"_s, 0},
                                                                     {u"selected"_s, false},
                                                                     {u"current"_s, false},
                                                                     {u"editing"_s, false},
                                                                     {u"model"_s, QVariantMap{}},
                                                                     {u"tableView"_s, QVariant::fromValue(nullptr)}};
        QTest::addRow("VerticalHeaderViewDelegate") << "VerticalHeaderViewDelegate"
                                                    << QVariantMap{{u"headerView"_s, QVariant::fromValue(nullptr)},
                                                                   {u"column"_s, 0},
                                                                   {u"row"_s, 0},
                                                                   {u"selected"_s, false},
                                                                   {u"current"_s, false},
                                                                   {u"editing"_s, false},
                                                                   {u"model"_s, QVariantMap{}},
                                                                   {u"tableView"_s, QVariant::fromValue(nullptr)}};
#endif
    }

    void testControls()
    {
        QFETCH(QString, control);
        QFETCH(QVariantMap, initialProperties);

        QQmlComponent component(&m_engine);
        component.setData(QString(u"import org.kde.union\n" + control + u" { }").toUtf8(), QUrl{});

        if (component.isError()) {
            const auto errors = component.errors();
            for (const auto &error : errors) {
                qCritical() << error.toString();
            }
            QFAIL("Component failed to load");
        }

        auto instance = component.createWithInitialProperties(initialProperties, m_engine.rootContext());
        if (!instance) {
            const auto errors = component.errors();
            for (const auto &error : errors) {
                qCritical() << error.toString();
            }
            QFAIL("Could not create an instance of component");
        }
        delete instance;
    }

    void testPageIndicator()
    {
        QTest::failOnWarning(QRegularExpression(u"Cannot set property on internal context"_s));

        QQmlComponent component(&m_engine);
        component.setData(QByteArrayLiteral("import org.kde.union\nPageIndicator { count: 3 }\n"), QUrl{});
        QVERIFY2(!component.isError(), qPrintable(component.errorString()));

        std::unique_ptr<QObject> instance{component.create(m_engine.rootContext())};
        QVERIFY2(instance, qPrintable(component.errorString()));
    }
};

QTEST_MAIN(TestControls)

#include "TestControls.moc"
