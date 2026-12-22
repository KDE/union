// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#pragma once

#include <optional>

#include <QStyleOption>

#include <ElementQuery.h>

#include "Layout.h"
#include "StyleGroupWrapper.h"
#include "StyleUtils.h"
#include "TypeMapping.h"
#include "UnionGraphicsEffect.h"
#include "UnionPainter.h"
#include "UnionStyle.h"

namespace Union
{
namespace Widgets
{


class AbstractElement : public QObject, public std::enable_shared_from_this<AbstractElement>
{
    Q_OBJECT

public:
    using Ptr = std::shared_ptr<AbstractElement>;

    enum class AbstractElementFlag {
        ContentsSizeIncludesAveragePadding = 1 << 0,
        DrawMnemonics = 1 << 1,
        SubElement = 1 << 2,
    };
    Q_DECLARE_FLAGS(AbstractElementFlags, AbstractElementFlag)

    const UnionStyle *style() const;
    QWidget *widget() const;

    bool isVisible() const;
    bool hasExplicitVisibility() const;
    void setVisible(bool visible);
    void resetVisible();

    bool isEnabled() const;
    void setEnabled(bool enabled);
    void resetEnabled();

    AbstractElementFlags flags() const;
    void setFlags(AbstractElementFlags newFlags);
    void setFlag(AbstractElementFlag flag, bool apply = true);
    bool isFlagSet(AbstractElementFlag flag) const;

    Union::Element::Ptr element() const;

    AbstractElement::Ptr parentElement() const;

    QList<AbstractElement::Ptr> childElements() const;
    void addChildElement(const AbstractElement::Ptr &element);
    void removeChildElement(const AbstractElement::Ptr &element);

    template<typename T, typename... Args>
    inline std::shared_ptr<T> emplaceChildElement(Args &&...args)
    {
        auto child = std::make_shared<T>(args...);
        addChildElement(child);
        return child;
    }

    template<typename T>
    inline std::shared_ptr<T> firstChildOfType() const
    {
        for (const auto &child : m_childElements) {
            if (auto typedChild = qobject_pointer_cast<T>(child)) {
                return typedChild;
            }
        }

        return nullptr;
    }

    template<typename T, typename F>
        requires std::is_invocable_v<F, std::shared_ptr<T>>
    inline void withFirstChild(bool shouldExist, F &&function)
    {
        if (shouldExist) {
            auto child = firstChildOfType<T>();
            if (!child) {
                child = emplaceChildElement<T>(style(), widget());
            }
            function(child);
        } else {
            auto child = firstChildOfType<T>();
            if (child) {
                removeChildElement(child);
            }
        }
    }

    StyleGroupWrapper propertyWrapper() const;
    StylePropertyGroupPtr properties() const;

    QRectF rect() const;
    void setRect(const QRectF &newRect);

    Qt::LayoutDirection direction() const;

    bool isDirty() const;
    void markDirty();

    void markLayoutDirty();

    virtual void update(const QStyleOption *option);

    using DrawVariant = std::variant<std::nullopt_t, QStyle::ControlElement, QStyle::ComplexControl, QStyle::PrimitiveElement>;
    virtual bool draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const;

    /*!
     * \brief Return the contents size of the element with padding applied by default.
     */
    virtual std::optional<QSizeF> contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const;

    /*!
     * \brief Return a subelement rectangle. If not found, empty QRectF() is returned instead.
     */
    virtual std::optional<QRectF> subElementRect(const QStyleOption *option, QStyle::SubElement element) const;

    /*!
     * \brief Return a subcontrol rectangle. If not found, empty QRectF() is returned instead.
     */
    virtual std::optional<QRectF> subControlRect(const QStyleOption *option, QStyle::SubControl subControl) const;

    /*!
     * \brief Return the given pixelmetric value. If not found, returns 0
     */
    virtual std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const;

    /*!
     * \brief Return the given Stylehint value. If not found, returns std::nullopt
     */
    virtual std::optional<int> styleHint(const QStyleOption *option, QStyle::StyleHint styleHint) const;

    /*!
     * \brief Return the given standard pixmap. If not found, returns std::nullopt.
     */
    virtual std::optional<QIcon> standardPixmap(const QStyleOption *option, QStyle::StandardPixmap pixmap) const;

protected:
    AbstractElement(const UnionStyle *style, QWidget *widget);

    bool eventFilter(QObject *target, QEvent *event) override;

    Union::Element::Ptr ensureElement();

    bool queryProperties();

    void setElement(const Union::Element::Ptr &element);

    void setParentElement(const AbstractElement::Ptr &newParentElement);

    /*!
     * \brief Draw whole background of the element.
     */
    virtual void drawBackground(QPainter *painter, UnionPainter::Parts parts = UnionPainter::Parts::All) const;

    template<typename FilterType = void>
    void drawChildren(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const
    {
        for (const auto &child : std::as_const(m_childElements)) {
            if (!child->isVisible()) {
                continue;
            }

            if constexpr (std::is_same_v<FilterType, void>) {
                child->draw(option, painter, what);
            } else if (qobject_cast<FilterType *>(child.get())) {
                child->draw(option, painter, what);
            }
        }
    }

    QRectF visualRect(const std::shared_ptr<AbstractElement> &childElement) const;

    virtual Union::Element::States states(const QStyleOption *option) const;

    const WidgetsLayouter &layout() const;
    virtual void doLayout();

private:
    const UnionStyle *m_style = nullptr;
    Union::Element::Ptr m_element;
    StyleGroupWrapper m_elementProperties;

    AbstractElementFlags m_flags;
    QWidget *m_widget = nullptr;
    QList<AbstractElement::Ptr> m_childElements;
    // The parent owns its children, so a child refers to it without keeping it alive.
    std::weak_ptr<AbstractElement> m_parentElement;

    WidgetsLayouter m_layout;

    QRectF m_rect;
    Qt::LayoutDirection m_direction = Qt::LayoutDirectionAuto;
    bool m_changed = true;
    bool m_layoutDirty = true;
    std::optional<bool> m_explicitVisible = std::nullopt;
    std::optional<bool> m_explicitEnabled = std::nullopt;
};

// Helper type for std::visit()
template<class... Ts>
struct overloaded : Ts... {
    using Ts::operator()...;
};
}
}

inline QDebug &operator<<(QDebug &debug, const Union::Widgets::AbstractElement::Ptr &element)
{
    debug << element.get();
    return debug;
}

Q_DECLARE_OPERATORS_FOR_FLAGS(Union::Widgets::AbstractElement::AbstractElementFlags);
