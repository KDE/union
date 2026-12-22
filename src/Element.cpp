// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2020 Arjen Hiemstra <ahiemstra@heimr.nl>

#include "Element.h"

#include <QBuffer>
#include <QCoreApplication>
#include <QDebug>
#include <QMetaEnum>
#include <QProperty>
#include <QVariant>

#include "EventHelper.h"

using namespace Union;
using namespace Qt::StringLiterals;

UNION_EXPORT QEvent::Type ElementChangedEvent::s_type = QEvent::None;
static EventTypeRegistration<ElementChangedEvent> elementRegistration;

class Union::ElementPrivate
{
public:
    Identifier type;
    Identifier subElement;
    Identifier id;
    Identifier elementNamespace;
    Element::States states;
    IdentifierList hints;
    IdentifierVariantHash attributes;
};

Element::Element(std::unique_ptr<ElementPrivate> &&dd)
    : QObject(nullptr)
    , d(std::move(dd))
{
}

Element::~Element() = default;

Identifier Element::type() const
{
    return d->type;
}

void Element::setType(const Identifier &type)
{
    if (d->type == type) {
        return;
    }

    d->type = type;

    sendChangeEvent(Change::Type);

    Q_EMIT typeChanged();
    Q_EMIT updated();
}

Identifier Element::subElement() const
{
    return d->subElement;
}

void Element::setSubElement(const Identifier &newSubElement)
{
    if (newSubElement == d->subElement) {
        return;
    }

    d->subElement = newSubElement;

    sendChangeEvent(Change::SubElement);

    Q_EMIT subElementChanged();
    Q_EMIT updated();
}

Identifier Element::id() const
{
    return d->id;
}

void Element::setId(const Identifier &newId)
{
    if (d->id == newId) {
        return;
    }

    d->id = newId;

    sendChangeEvent(Change::Id);

    Q_EMIT idChanged();
    Q_EMIT updated();
}

Identifier Element::elementNamespace() const
{
    return d->elementNamespace;
}

void Element::setElementNamespace(const Identifier &newElementNamespace)
{
    if (newElementNamespace == d->elementNamespace) {
        return;
    }

    d->elementNamespace = newElementNamespace;

    sendChangeEvent(Change::Namespace);
    Q_EMIT elementNamespaceChanged();
    Q_EMIT updated();
}

Element::States Element::states() const
{
    return d->states;
}

void Element::setStates(States newStates)
{
    if (d->states == newStates) {
        return;
    }

    d->states = newStates;

    sendChangeEvent(Change::States);

    Q_EMIT statesChanged();
    Q_EMIT updated();
}

void Element::setState(State state, bool active)
{
    if (d->states.testFlag(state) == active) {
        return;
    }

    d->states.setFlag(state, active);

    sendChangeEvent(Change::States);

    Q_EMIT statesChanged();
    Q_EMIT updated();
}

IdentifierList Element::hints() const
{
    return d->hints;
}

void Element::setHints(const IdentifierList &newHints)
{
    if (d->hints == newHints) {
        return;
    }

    d->hints = newHints;

    sendChangeEvent(Change::Hints);

    Q_EMIT hintsChanged();
    Q_EMIT updated();
}

void Element::setHint(const Identifier &name, bool present)
{
    bool changed = false;
    if (present) {
        if (!d->hints.contains(name)) {
            d->hints.append(name);
            changed = true;
        }
    } else {
        if (d->hints.contains(name)) {
            d->hints.removeAll(name);
            changed = true;
        }
    }

    if (changed) {
        sendChangeEvent(Change::Hints);
        Q_EMIT hintsChanged();
        Q_EMIT updated();
    }
}

bool Union::Element::hasHint(const Identifier &name)
{
    // Case insensitive matching
    return std::any_of(d->hints.constBegin(), d->hints.constEnd(), [name](const Identifier &hint) {
        return name == hint;
    });
}

IdentifierVariantHash Element::attributes() const
{
    return d->attributes;
}

void Element::setAttributes(const IdentifierVariantHash &attributes)
{
    if (d->attributes == attributes) {
        return;
    }

    d->attributes = attributes;

    sendChangeEvent(Change::Attributes);

    Q_EMIT attributesChanged();
    Q_EMIT updated();
}

bool Element::hasAttribute(const Identifier &name) const
{
    return d->attributes.contains(name);
}

QVariant Element::attribute(const Identifier &name) const
{
    return d->attributes.value(name, QVariant{});
}

void Element::setAttribute(const Identifier &name, const QVariant &value)
{
    if (d->attributes.contains(name) && d->attributes.value(name) == value) {
        return;
    }

    d->attributes[name] = value;

    sendChangeEvent(Change::Attributes);

    Q_EMIT attributesChanged();
    Q_EMIT updated();
}

QString Element::toString() const
{
    QStringList properties;

    if (!d->type.isEmpty()) {
        properties << u"type: "_s + QString{d->type};
    }

    if (!d->subElement.isEmpty()) {
        properties << u"subElement: "_s + QString{d->subElement};
    }

    if (!d->id.isEmpty()) {
        properties << u"id: "_s + QString{d->id};
    }

    if (!d->elementNamespace.isEmpty()) {
        properties << u"namespace: "_s + QString{d->elementNamespace};
    }

    if (d->states != 0) {
        auto flags = QMetaEnum::fromType<Element::States>();
        properties << u"states: "_s + QString::fromUtf8(flags.valueToKeys(d->states));
    }

    if (!d->hints.isEmpty()) {
        properties << u"hints: "_s + QStringList(d->hints.begin(), d->hints.end()).join(u", ");
    }

    QString attributes;
    if (!d->attributes.isEmpty()) {
        attributes = QString{};
        for (auto [key, value] : d->attributes.asKeyValueRange()) {
            if (!attributes.isEmpty()) {
                attributes += u", ";
            }
            attributes += key;
            attributes += u": ";
            attributes += value.toString();
        }
        attributes = u"{" + attributes + u"}";
    }

    if (!attributes.isEmpty()) {
        properties << u"attributes: "_s + attributes;
    }

    return u"Element("_s + properties.join(u" "_s) + u")"_s;
}

std::size_t Union::Element::cacheKey(std::size_t seed) const
{
    QByteArray serialized;
    serialized.reserve(1000);

    QBuffer buffer(&serialized);
    buffer.open(QIODevice::WriteOnly);

    QDataStream stream(&buffer);
    stream << d->type << d->subElement << d->id << d->states << d->hints << d->attributes;

    return qHash(serialized, seed);
}

Element::Ptr Union::Element::create()
{
    return std::make_shared<Element>(std::make_unique<ElementPrivate>());
}

void Union::Element::sendChangeEvent(Changes changes)
{
    ElementChangedEvent event{changes};
    QCoreApplication::sendEvent(this, &event);
}

QDebug operator<<(QDebug debug, Union::Element::Ptr element)
{
    QDebugStateSaver saver(debug);
    debug << element->toString();
    return debug;
}

ElementChangedEvent::ElementChangedEvent(Element::Changes _changes)
    : QEvent(ElementChangedEvent::s_type)
    , changes(_changes)
{
}

#include "moc_Element.cpp"
