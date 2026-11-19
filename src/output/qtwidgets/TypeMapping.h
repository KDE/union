// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#pragma once

#include <QMetaEnum>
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

    struct Registration {
        template<typename F>
            requires std::is_invocable_v<F>
        Registration(F &&initializeFunction)
        {
            initializeFunction();
        }
    };

    static std::shared_ptr<AbstractElement> createElementForWidget(const UnionStyle *style, QWidget *widget);

    template<typename EnumType>
        requires std::is_enum_v<EnumType>
    static std::shared_ptr<AbstractElement> createFallbackElement(const UnionStyle *style, int enumValue)
    {
        auto metaEnum = QMetaEnum::fromType<EnumType>();
        auto factoryFunction = s_fallbackElementMap.value(metaEnum.valueToKey(enumValue));
        if (factoryFunction) {
            return factoryFunction(style, nullptr);
        } else {
            return nullptr;
        }
    }

    template<typename ElementType, typename... Names>
        requires(std::is_convertible_v<Names, QByteArray>, ...)
    static void registerNameToElement(Names &&...names)
    {
        const auto elementName = ElementType::staticMetaObject.className();
        QByteArrayList nameArray;
        (
            [&] {
                qCDebug(UNION_QTWIDGETS) << "Registered element type" << elementName << "for name" << names;
                nameArray.append(names);
            }(),
            ... //
        );

        TypeMapping::registerClassesToElement(nameArray, createFunctionForType<ElementType>());
    }

    template<typename ElementType, typename... WidgetType>
    static void registerWidgetToElement()
    {
        const auto elementName = ElementType::staticMetaObject.className();
        QByteArrayList names;
        (
            [&] {
                qCDebug(UNION_QTWIDGETS) << "Registered element type" << elementName << "for widget" << WidgetType::staticMetaObject.className();
                names.append(WidgetType::staticMetaObject.className());
            }(),
            ... //
        );

        TypeMapping::registerClassesToElement(names, createFunctionForType<ElementType>());
    }

    template<typename ElementType, typename EnumType, int... OptionType>
    static void registerFallbackElement()
    {
        const auto elementName = ElementType::staticMetaObject.className();

        (
            [&] {
                const auto metaEnum = QMetaEnum::fromType<EnumType>();
                qCDebug(UNION_QTWIDGETS) << "Registered element type" << elementName << "for fallback of" << metaEnum.valueToKey(OptionType);
                TypeMapping::registerFallbackElement(metaEnum.valueToKey(OptionType), createFunctionForType<ElementType>());
            }(),
            ... //
        );
    }

private:
    template<typename ElementType>
    static auto createFunctionForType()
    {
        return [](const UnionStyle *style, QWidget *widget) {
            return std::make_shared<ElementType>(style, widget);
        };
    }

    static void registerClassesToElement(const QByteArrayList &classNames, const ElementCreateFunction &function);
    static void registerFallbackElement(const QByteArray &enumName, const ElementCreateFunction &function);

    static QHash<QByteArray, ElementCreateFunction> s_classToElementMap;
    static QHash<QByteArray, ElementCreateFunction> s_fallbackElementMap;
};

}
}
