// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "ItemViewElement.h"

#include <QColumnView>
#include <QGraphicsView>
#include <QListView>
#include <QTableView>
#include <QTreeView>

#include "IconSubElement.h"
#include "IndicatorSubElement.h"
#include "TextSubElement.h"

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static TypeMapping::Registration itemviewRegistration{[] {
    TypeMapping::registerFallbackElement<ItemViewElement, QStyle::ControlElement, QStyle::CE_ItemViewItem>();
    TypeMapping::registerFallbackElement<ItemViewElement, QStyle::PrimitiveElement, QStyle::PE_PanelItemViewItem, QStyle::PE_IndicatorBranch>();
    TypeMapping::registerFallbackElement<ItemViewElement,
                                         QStyle::SubElement,
                                         QStyle::SE_ItemViewItemText,
                                         QStyle::SE_ItemViewItemDecoration,
                                         QStyle::SE_ItemViewItemCheckIndicator,
                                         QStyle::SE_TreeViewDisclosureItem>();
    TypeMapping::registerFallbackElement<ItemViewElement, QStyle::ContentsType, QStyle::CT_ItemViewItem>();
}};

// ItemViewElements are often used in many weird ways within applications, so we need to ensure they're
// backwards compatible. This means we can't give them custom layouts without breaking everything.
// Instead, we rely on QCommonStyle for most things, but apply our looks to the items.

ItemViewElement::ItemViewElement(const UnionStyle *style, QWidget *widget)
    : AbstractElement(style, widget)
{
    setFlag(AbstractElement::AbstractElementFlag::ContentsSizeIncludesAveragePadding, true);
}

void ItemViewElement::update(const QStyleOption *option)
{
    const auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option);
    m_hasCheckBox = viewItemOption ? viewItemOption->features.testFlag(QStyleOptionViewItem::HasCheckIndicator) : false;
    m_hasIcon = viewItemOption ? !viewItemOption->icon.isNull() : false;
    m_hasText = viewItemOption ? !viewItemOption->text.isEmpty() : false;
    m_hasChildren = viewItemOption ? viewItemOption->state.testFlag(QStyle::State_Children) : false;

    auto e = ensureElement();
    e->setType(ElementString::ItemViewItem);

    withFirstChild<IconSubElement>(m_hasIcon, [&](auto element) {
        element->setIcon(viewItemOption->icon);
        if (viewItemOption->decorationSize.isValid()) {
            element->setSize(viewItemOption->decorationSize);
        }
    });

    withFirstChild<IndicatorSubElement>(m_hasCheckBox, [](auto) { });

    withFirstChild<TextSubElement>(m_hasText, [&](auto element) {
        element->setText(viewItemOption->text);
    });

    withFirstChild<BranchElement>(m_hasChildren, [](auto) { });

    e->setHints(elementHints(option));
    e->setAttributes(elementAttributes(option));

    AbstractElement::update(option);
}

std::optional<QRectF> ItemViewElement::subElementRect([[maybe_unused]] const QStyleOption *option, QStyle::SubElement element) const
{
    if (element == QStyle::SE_ItemViewItemText) {
        return visualRect(firstChildOfType<TextSubElement>());
    }
    if (element == QStyle::SE_ItemViewItemDecoration) {
        return visualRect(firstChildOfType<IconSubElement>());
    }
    if (element == QStyle::SE_ItemViewItemCheckIndicator) {
        return visualRect(firstChildOfType<IndicatorSubElement>());
    }
    if (element == QStyle::SE_TreeViewDisclosureItem) {
        return visualRect(firstChildOfType<BranchElement>());
    }
    return QRectF();
}

bool ItemViewElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    bool handled = false;
    std::visit(overloaded{//
                          [](std::nullopt_t) { },
                          [](QStyle::ComplexControl) { },
                          [&](QStyle::ControlElement controlElement) {
                              switch (controlElement) {
                              case QStyle::CE_ItemViewItem:
                                  drawBackground(painter);
                                  if (m_hasCheckBox) {
                                      firstChildOfType<IndicatorSubElement>()->draw(option, painter);
                                  }
                                  if (m_hasIcon) {
                                      firstChildOfType<IconSubElement>()->draw(option, painter);
                                  }
                                  if (m_hasText) {
                                      firstChildOfType<TextSubElement>()->draw(option, painter, what);
                                  }
                                  handled = true;
                                  break;
                              default:
                                  break;
                              }
                          },
                          [&](QStyle::PrimitiveElement pe) {
                              switch (pe) {
                              case QStyle::PE_PanelItemViewItem:
                                  drawBackground(painter);
                                  handled = true;
                                  break;
                              case QStyle::PE_IndicatorBranch:
                                  if (m_hasChildren) {
                                      firstChildOfType<BranchElement>()->draw(option, painter, what);
                                      handled = true;
                                  }
                                  break;
                              default:
                                  break;
                              }
                          }},
               what);
    return handled;
}

std::optional<QSizeF> ItemViewElement::contentsSize(const QStyleOption *option, QSizeF contentsSizeFromStyle, QStyle::ContentsType contentsType) const
{
    if (contentsType != QStyle::CT_ItemViewItem) {
        return contentsSizeFromStyle;
    }
    // Use QCommonStyle since it's the most backwards compatible size
    QSizeF commonSize = style()->QCommonStyle::sizeFromContents(contentsType, option, contentsSizeFromStyle.toSize(), widget());
    if (m_hasCheckBox) {
        auto checkBox = firstChildOfType<IndicatorSubElement>();
        commonSize = commonSize.expandedTo(checkBox->propertyWrapper().size());
    }
    return commonSize.grownBy(propertyWrapper().padding());
}

Union::IdentifierVariantHash ItemViewElement::elementAttributes(const QStyleOption *option) const
{
    Union::IdentifierVariantHash map;
    if (const auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
        if (viewItemOption->decorationPosition == QStyleOptionViewItem::Top) {
            map[u"display"_s] = QVariant(u"text-below-icon"_s);
        }
        if (viewItemOption->decorationPosition == QStyleOptionViewItem::Bottom) {
            map[u"display"_s] = QVariant(u"text-above-icon"_s);
        }
        if (viewItemOption->decorationPosition == QStyleOptionViewItem::Left) {
            map[u"display"_s] = QVariant(u"text-beside-icon"_s);
        }
        if (viewItemOption->decorationPosition == QStyleOptionViewItem::Right) {
            map[u"display"_s] = QVariant(u"text-before-icon"_s);
        }

        auto viewItemPosition = viewItemOption->viewItemPosition;

        // Override situations where we have treeview but only select one item
        const auto abstractItemView = qobject_cast<const QAbstractItemView *>(viewItemOption->widget);
        if (abstractItemView && abstractItemView->selectionBehavior() != QAbstractItemView::SelectRows) {
            viewItemPosition = QStyleOptionViewItem::OnlyOne;
        }

        switch (viewItemPosition) {
        case QStyleOptionViewItem::Invalid:
            map[u"position"_s] = QVariant(u"invalid"_s);
            break;
        case QStyleOptionViewItem::Beginning:
            map[u"position"_s] = viewItemOption->direction == Qt::RightToLeft ? QVariant(u"end"_s) : QVariant(u"beginning"_s);
            break;
        case QStyleOptionViewItem::Middle:
            map[u"position"_s] = QVariant(u"middle"_s);
            break;
        case QStyleOptionViewItem::End:
            map[u"position"_s] = viewItemOption->direction == Qt::RightToLeft ? QVariant(u"beginning"_s) : QVariant(u"end"_s);
            break;
        case QStyleOptionViewItem::OnlyOne:
            map[u"position"_s] = QVariant(u"onlyone"_s);
            break;
        }
    } else {
        map[u"display"_s] = QVariant(u"text-beside-icon"_s);
        map[u"position"_s] = QVariant(u"invalid"_s);
    }
    return map;
}

Union::IdentifierList ItemViewElement::elementHints(const QStyleOption *option) const
{
    Union::IdentifierList hints;
    if (const auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
        const auto table = qobject_cast<const QTableView *>(viewItemOption->widget);
        const auto tree = qobject_cast<const QTreeView *>(viewItemOption->widget);
        const auto list = qobject_cast<const QListView *>(viewItemOption->widget);
        // For tables and such, we just want to select one item.
        if (table) {
            hints.append(u"inside-table"_s);
        }
        if (tree) {
            hints.append(u"inside-tree"_s);
        }
        if (list) {
            hints.append(u"inside-list"_s);
        }

        // These always have hover effect, i think
        hints.append(u"hover-enabled"_s);

        if (viewItemOption->features.testFlag(QStyleOptionViewItem::Alternate)) {
            hints.append(u"alternating-colors"_s);
        }

        if (viewItemOption->state.testFlag(QStyle::State_Open)) {
            hints.append(u"expanded"_s);
        }

        if (viewItemOption->checkState == Qt::CheckState::PartiallyChecked) {
            hints.append(u"indeterminate"_s);
        }

        // For combobox popups, we want similar selector as QtQuick has,
        // (popup.combobox) so we need to insert the combobox hint here.
        if (widget() && widget()->inherits("QComboBoxListView")) {
            hints.append(u"combobox"_s);
        }
    }

    return hints;
}

Union::Element::States ItemViewElement::states(const QStyleOption *option) const
{
    auto states = AbstractElement::states(option);
    if (const auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
        states.setFlag(Element::State::Checked, viewItemOption->checkState == Qt::Checked);
        states.setFlag(Element::State::Highlighted, viewItemOption->state.testFlag(QStyle::State_Selected));
    }
    return states;
}
