// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#include "TypeMapping.h"

#include "elements/AbstractElement.h"

using namespace Union::Widgets;

QHash<QByteArray, TypeMapping::ElementCreateFunction> TypeMapping::s_classToElementMap;
QHash<QByteArray, TypeMapping::ElementCreateFunction> TypeMapping::s_fallbackElementMap;

std::shared_ptr<AbstractElement> TypeMapping::createElementForWidget(const UnionStyle *style, QWidget *widget)
{
    const QMetaObject *metaObject = widget->metaObject();
    ElementCreateFunction factoryFunction = s_classToElementMap.value(metaObject->className());
    while (!factoryFunction) {
        metaObject = metaObject->superClass();
        if (metaObject) {
            factoryFunction = s_classToElementMap.value(metaObject->className());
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

void TypeMapping::registerClassesToElement(const QByteArrayList &classNames, const ElementCreateFunction &function)
{
    for (const auto &name : classNames) {
        s_classToElementMap.insert(name, function);
    }
}

void TypeMapping::registerFallbackElement(const QByteArray &enumName, const ElementCreateFunction &function)
{
    s_fallbackElementMap.insert(enumName, function);
}
