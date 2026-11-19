// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#pragma once

#include <QStyleOption>

#include "qtwidgets_logging.h"

namespace Union
{
namespace Widgets
{

class AbstractElement;
class UnionStyle;

class TypeMapping
{
public:
    using ElementCreateFunction = std::function<std::shared_ptr<AbstractElement>(const UnionStyle *, QWidget *)>;

    static std::shared_ptr<AbstractElement> createElementForOption(const UnionStyle *style, int optionType);
    static std::shared_ptr<AbstractElement> createElementForWidget(const UnionStyle *style, QWidget *widget);

    static void registerOptionToElement(int optionType, const ElementCreateFunction &function);
    static void registerWidgetToElement(const QByteArray &className, const ElementCreateFunction &function);

private:
    static QHash<int, ElementCreateFunction> s_optionToElementMap;
    static QHash<QByteArray, ElementCreateFunction> s_widgetToElementMap;
};

template<typename ElementType>
struct NameToElementRegistration {
    NameToElementRegistration(const QByteArrayList &names)
    {
        auto createFunction = [](const UnionStyle *style, QWidget *widget) {
            return std::make_shared<ElementType>(style, widget);
        };

        const auto elementName = ElementType::staticMetaObject.className();
        for (const auto &name : names) {
            qCDebug(UNION_QTWIDGETS) << "Registered element type" << elementName << "for widget type" << name;
            TypeMapping::registerWidgetToElement(name, createFunction);
        }
    }
};

template<typename ElementType, typename... WidgetType>
struct WidgetToElementRegistration {
    WidgetToElementRegistration()
    {
        QByteArrayList names;

        ( //
            (names.append(WidgetType::staticMetaObject.className())),
            ... //
        );

        NameToElementRegistration<ElementType>{names};
    }
};

template<typename ElementType, int... OptionType>
struct OptionToElementRegistration {
    OptionToElementRegistration()
    {
        auto createFunction = [](const UnionStyle *style, QWidget *widget) {
            return std::make_shared<ElementType>(style, widget);
        };

        const auto elementName = ElementType::staticMetaObject.className();

        (
            [&] {
                qCDebug(UNION_QTWIDGETS) << "Registered element type" << elementName << "for option type" << OptionType;
                TypeMapping::registerOptionToElement(OptionType, createFunction);
            }(),
            ... //
        );
    }
};

}
}
