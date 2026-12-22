// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2024 Arjen Hiemstra <ahiemstra@heimr.nl>

#pragma once

#include <memory>

#include <QList>
#include <QString>
#include <QVariant>

#include "Element.h"
#include "Identifier.h"

#include "union_export.h"

namespace Union
{

class Selector;
class SelectorList;

/*!
 * \enum Union::SelectorType
 * \relates Union::Selector
 *
 * The type of selector.
 *
 * \value Empty
 *      An empty selector, which does nothing.
 * \value Type
 *      A selector matching on the \l{Union::Element::type}{type} property.
 *      Checks if the specified string compares equal to the property.
 * \value SubElement
 *      A selector matching on the \l{Union::Element::subElement} property.
 *      Checks if the specified string compares equal to the property.
 * \value Id
 *      A selector matching on the \l{Union::Element::id}{id} property.
 *      Checks if the specified string compares equal to the property.
 * \value State
 *      A selector matching on the \l{Union::Element::state}{state} property.
 *      Checks if the specified state is set in the property.
 * \value Hint
 *      A selector matching on the \l{Union::Element::hints}{hints} property.
 *      Checks if the specified string compares equal to any of the hints set
 *      in the property.
 * \value AttributeExists
 *      A selector matching on an attribute in the
 *      \l{Union::Element::attributes}{attributes} property. Checks if the
 *      provided attribute name exists in the property.
 * \value AttributeEquals
 *      A selector matching on an attribute in the
 *      \l{Union::Element::attributes}{attributes} property. Checks if the
 *      provided attribute's value is the same as the property's value.
 * \value AttributeSubstringMatch
 *      A selector matching on an attribute in the
 *      \l{Union::Element::attributes}{attributes} property. Checks if the
 *      provided attribute's value is a substring match of the property's value.
 * \value AnyElement
 *      A selector that matches anything.
 *      Note that this has a low weight and most other selectors will override it.
 * \value ChildCombinator
 *      A combinator that will match if the element is a direct child of the
 *      parent.
 * \value DescendantCombinator
 *      A combinator that will match if the element is a descendant at any level
 *      of the parent.
 * \value SubElementCombinator
 *      A combinator that will match if the element is a descendatn and a
 *      sub-element of the parent.
 */
enum class SelectorType {
    Empty,
    Type,
    SubElement,
    Id,
    State,
    Hint,
    AttributeExists,
    AttributeEquals,
    AttributeSubstringMatch,
    AnyElement,
    ChildCombinator,
    DescendantCombinator,
    SubElementCombinator,
};

namespace detail
{

// A placeholder struct for selectors that don't have any data.
struct Empty {
};

// Clang-format insists on moving the template declarations to their own line which makes this utterly unreadable.
/* clang-format off */

// Helper templates for handling overload resolution for Selector::create().
// These ensure that, depending on selector type, we require the right list of
// arguments.
template <SelectorType type, typename T> constexpr bool ArgumentTypesMatch = false;
template <typename T> constexpr bool ArgumentTypesMatch<SelectorType::Type, T> = std::is_same_v<T, std::tuple<Identifier,  Identifier>>;
template <typename T> constexpr bool ArgumentTypesMatch<SelectorType::SubElement, T> = std::is_same_v<T, Identifier>;
template <typename T> constexpr bool ArgumentTypesMatch<SelectorType::Id, T> = std::is_same_v<T, Identifier>;
template <typename T> constexpr bool ArgumentTypesMatch<SelectorType::State, T> = std::is_same_v<T, Element::State>;
template <typename T> constexpr bool ArgumentTypesMatch<SelectorType::Hint, T> = std::is_same_v<T, Identifier>;
template <typename T> constexpr bool ArgumentTypesMatch<SelectorType::AttributeExists, T> = std::is_same_v<T, Identifier>;
template <typename T> constexpr bool ArgumentTypesMatch<SelectorType::AttributeEquals, T> = std::is_same_v<T, std::tuple<Identifier, QVariant>>;
template <typename T> constexpr bool ArgumentTypesMatch<SelectorType::AttributeSubstringMatch, T> = std::is_same_v<T, std::tuple<Identifier, QString>>;
template <typename T> constexpr bool ArgumentTypesMatch<SelectorType::AnyElement, T> = std::is_same_v<T, Identifier>;
template <> inline constexpr bool ArgumentTypesMatch<SelectorType::ChildCombinator, Empty> = true;
template <> inline constexpr bool ArgumentTypesMatch<SelectorType::DescendantCombinator, Empty> = true;
template <> inline constexpr bool ArgumentTypesMatch<SelectorType::SubElementCombinator, Empty> = true;
/* clang-format on */

// Partial type-erasure implementation for Selector.
// We want to store the concrete data type that is used by the selector,
// rather than to relying on something like QVariant, to avoid having to
// constantly convert from and to QVariant. This means we need a base class
// for the private implementation details. To avoid having to write a lot of
// boilerplate, we can use a template class for the concrete implementation
// that we specialize for the specific selector type.
struct UNION_EXPORT SelectorPrivateConcept {
    virtual ~SelectorPrivateConcept();
    virtual int weight() const = 0;
    virtual bool matches(Element *element) const = 0;
    virtual QString toString() const = 0;
    virtual SelectorType type() const = 0;
    virtual bool isCombinator() const = 0;
    virtual void writeToDataStream(QDataStream &stream) const = 0;
};

template<SelectorType _type, typename T>
struct SelectorPrivateModel : public SelectorPrivateConcept {
    SelectorPrivateModel(const T &_data)
        : data(_data)
    {
    }

    int weight() const override;
    bool matches(Element *element) const override;
    QString toString() const override;

    inline SelectorType type() const override
    {
        return _type;
    }

    inline bool isCombinator() const override
    {
        return _type == SelectorType::ChildCombinator //
            || _type == SelectorType::DescendantCombinator //
            || _type == SelectorType::SubElementCombinator;
    }

    inline void writeToDataStream(QDataStream &stream) const override
    {
        if constexpr (!std::is_same_v<T, Empty>) {
            stream << data;
        }
    }

    T data;
};
}

/*!
 * \class Union::Selector
 * \inmodule core
 * \ingroup core-classes
 *
 * \brief A class to handle matching some data to an element.
 */
class UNION_EXPORT Selector
{
public:
    /*!
     * Returns whether this selector is valid.
     *
     * An invalid selector will never match anything.
     */
    bool isValid() const;

    /*!
     * Returns the weight of this selector.
     */
    int weight() const;

    /*!
     * Returns the type of selector.
     */
    SelectorType type() const;

    /*!
     * Returns whether this selector matches an element.
     *
     * \a element The element to match against.
     */
    bool matches(Element *element) const;

    /*!
     * Return a string representation of this selector.
     */
    QString toString() const;

    /*!
     * Return whether this selector is a combinator.
     */
    bool isCombinator() const;

    /*
     * Internal.
     *
     * Writes the contents of the selector a QDataStream.
     * Don't use this directly, instead write the SelectorList to the stream.
     */
    void writeToDataStream(QDataStream &stream) const;

    /*!
     * Create an empty, invalid selector.
     */
    inline static Selector create()
    {
        return Selector(nullptr);
    }

    /*!
     * \overload Union::Selector::create()
     *
     * Create a new selector of a specific type, that doesn't need any data.
     */
    template<SelectorType type>
        requires detail::ArgumentTypesMatch<type, detail::Empty>
    inline static Selector create([[maybe_unused]] SelectorType _t = type)
    {
        return Selector(std::make_shared<detail::SelectorPrivateModel<type, detail::Empty>>(detail::Empty{}));
    }

    /*!
     * \overload Union::Selector::create()
     *
     * Create a new selector of a specific type.
     *
     * See \l[CPP]{Union::SelectorType}{SelectorType} for the available types.
     *
     * \a data The data to match on.
     */
    template<SelectorType type, typename DataType>
        requires detail::ArgumentTypesMatch<type, std::decay_t<DataType>>
    inline static Selector create(DataType &&data)
    {
        return Selector(std::make_shared<detail::SelectorPrivateModel<type, std::decay_t<DataType>>>(std::forward<DataType>(data)));
    }

    template<SelectorType type, typename FirstType, typename... OtherTypes>
        requires detail::ArgumentTypesMatch<type, std::tuple<std::decay_t<FirstType>, std::decay_t<OtherTypes>...>>
    inline static Selector create(FirstType &&first, OtherTypes &&...other)
    {
        using DataType = std::tuple<std::decay_t<FirstType>, std::decay_t<OtherTypes>...>;
        return Selector(std::make_shared<detail::SelectorPrivateModel<type, DataType>>(std::make_tuple(first, other...)));
    }

    static const Identifier AnyNamespace;
    static const Identifier NoNamespace;

private:
    Selector(const std::shared_ptr<const detail::SelectorPrivateConcept> &_d);

    // We want Selector to behave like a value type so that it easy to work with
    // in lists etc. This means we don't want it to have virtual functions, as
    // those would not work when passed by value. We also can't use a template
    // directly, as that would prevent using it in a container. So use type
    // erasure to hide the implementation details is a separate object. Storing
    // that in a shared_ptr we get virtual dispatch to the private details while
    // still allowing copy construction and assignment.
    std::shared_ptr<const detail::SelectorPrivateConcept> d;
};

/*!
 * \class Union::SelectorList
 * \inmodule core
 * \ingroup core-classes
 *
 * \brief A list of \l Union::Selector
 */
class UNION_EXPORT SelectorList : public QList<Selector>
{
public:
    using QList::QList;

    /*!
     * Returns the combined weight of all the selectors in the list.
     */
    int weight() const;
    /*!
     * Returns if the selectors in this list match the list of elements.
     */
    bool matches(const QList<std::shared_ptr<Element>> &elements) const;
    /*!
     * Returns a string representation of this list.
     */
    QString toString() const;
};
}

/*!
 * \relates Union::Selector
 *
 * QDebug support for Selector.
 */
UNION_EXPORT QDebug operator<<(QDebug debug, const Union::Selector &selector);
/*!
 * \relates Union::SelectorList
 *
 * QDebug support for SelectorList.
 */
UNION_EXPORT QDebug operator<<(QDebug debug, const Union::SelectorList &selectors);

UNION_EXPORT QDataStream &operator<<(QDataStream &stream, const Union::SelectorList &selectors);
UNION_EXPORT QDataStream &operator>>(QDataStream &stream, Union::SelectorList &selectors);

template<typename... Elements>
UNION_EXPORT QDataStream &operator<<(QDataStream &stream, const std::tuple<Elements...> &elements)
{
    std::apply(
        [&stream](const Elements &...args) {
            ((stream << args), ...);
        },
        elements);
    return stream;
}

/*!
 * \relates Union::SelectorList
 *
 * Specialization of std::formatter to support formatting a SelectorList as string.
 */
template<>
struct std::formatter<Union::SelectorList, char> : public std::formatter<std::string, char> {
    template<class FormatContext>
    FormatContext::iterator format(const Union::SelectorList &value, FormatContext &context) const
    {
        auto string = value.toString().toStdString();
        return std::formatter<std::string, char>::format(string, context);
    }
};
