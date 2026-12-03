// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#include "TypeMapping.h"

#include "elements/AbstractElement.h"

using namespace Union::Widgets;

QHash<int, TypeMapping::ElementCreateFunction> TypeMapping::s_optionToElementMap;
QHash<QByteArray, TypeMapping::ElementCreateFunction> TypeMapping::s_widgetToElementMap;

std::shared_ptr<AbstractElement> TypeMapping::createElementForOption(const UnionStyle *style, int optionType)
{
    auto factoryFunction = s_optionToElementMap.value(optionType);
    if (factoryFunction) {
        return factoryFunction(style, nullptr);
    } else {
        return nullptr;
    }
}

std::shared_ptr<AbstractElement> TypeMapping::createElementForWidget(const UnionStyle *style, QWidget *widget)
{
    const QMetaObject *metaObject = widget->metaObject();
    ElementCreateFunction factoryFunction = s_widgetToElementMap.value(metaObject->className());
    while (!factoryFunction) {
        metaObject = metaObject->superClass();
        if (metaObject) {
            factoryFunction = s_widgetToElementMap.value(metaObject->className());
        } else {
            break;
        }
    }

    if (factoryFunction) {
        auto result = factoryFunction(style, widget);
        if (metaObject != widget->metaObject()) {
            qCDebug(UNION_QTWIDGETS) << "Using" << result->metaObject()->className() << "from superclass for" << widget->metaObject()->className();
        }
        return result;
    } else {
        qCDebug(UNION_QTWIDGETS) << "No element type found for widget type" << widget->metaObject()->className();
        return nullptr;
    }
}

void TypeMapping::registerOptionToElement(int optionType, const ElementCreateFunction &function)
{
    s_optionToElementMap.insert(optionType, function);
}

void Union::Widgets::TypeMapping::registerWidgetToElement(const QByteArray &className, const ElementCreateFunction &function)
{
    s_widgetToElementMap.insert(className, function);
}
