// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#include "ItemViewElement.h"
#include "IconSubElement.h"
#include "IndicatorSubElement.h"
#include "TextSubElement.h"

#include <QColumnView>
#include <QGraphicsView>
#include <QListView>
#include <QTableView>
#include <QTreeView>

using namespace Qt::StringLiterals;
using namespace Union::Properties;
using namespace Union::Widgets;

static OptionToElementRegistration<ItemViewElement, QStyleOption::SO_ViewItem> viewItemOptionRegistration;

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

    m_icon = firstChildOfType<IconSubElement>(m_hasIcon);
    if (m_icon) {
        m_icon->setIcon(viewItemOption->icon);
        if (viewItemOption->decorationSize.isValid()) {
            m_icon->setSize(viewItemOption->decorationSize);
        }
    }

    m_indicator = firstChildOfType<IndicatorSubElement>(m_hasCheckBox);

    m_text = firstChildOfType<TextSubElement>(m_hasText);
    if (m_text) {
        m_text->setText(viewItemOption->text);
    }

    // TODO: due to layouter only handling everything inside container, branches push the
    // text forward even if they're in different container (item)
    m_branch = firstChildOfType<BranchElement>(m_hasChildren);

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

void ItemViewElement::draw(const QStyleOption *option, QPainter *painter, DrawVariant what) const
{
    std::visit(overloaded{//
                          [](std::nullopt_t) { },
                          [](QStyle::ComplexControl) { },
                          [&](QStyle::ControlElement controlElement) {
                              switch (controlElement) {
                              case QStyle::CE_ItemViewItem:
                                  drawBackground(painter);
                                  if (m_indicator) {
                                      m_indicator->draw(option, painter, std::nullopt);
                                  }
                                  if (m_icon) {
                                      m_icon->draw(option, painter, std::nullopt);
                                  }
                                  if (m_text) {
                                      m_text->draw(option, painter, std::nullopt);
                                  }
                                  break;
                              default:
                                  break;
                              }
                          },
                          [&](QStyle::PrimitiveElement pe) {
                              switch (pe) {
                              case QStyle::PE_PanelItemViewItem:
                                  drawBackground(painter);
                                  break;
                              case QStyle::PE_IndicatorBranch:
                                  if (m_branch && m_hasChildren) {
                                      m_branch->draw(option, painter, what);
                                  }
                                  break;
                              default:
                                  break;
                              }
                          }},
               what);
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

void ItemViewElement::drawElement(const QStyleOption *option, QPainter *painter) const
{
    const auto viewItemOption = qstyleoption_cast<const QStyleOptionViewItem *>(option);
    if (!viewItemOption) {
        return;
    }
    painter->save();
    // Apply clip region in case the user has set one for painter.
    const QRect rect = option->rect;
    const QRegion clipRegion = painter->hasClipping() ? (painter->clipRegion() & rect) : rect;
    painter->setClipRegion(clipRegion);

    // Draw custom background color with simple rectangle if set and not selected
    bool hasCustomBackground = false;
    if (viewItemOption) {
        hasCustomBackground = viewItemOption->backgroundBrush.style() != Qt::NoBrush && !option->state.testFlag(QStyle::State_Selected);
    }
    if (hasCustomBackground) {
        const auto radius = safePropertyLookup(properties(), CornersPropertyGroup::CornerRadii(), &StylePropertyGroup::corners, &CornersPropertyGroup::radii);

        const auto path = UnionPainter::unevenRadiiRectPath(rect, radius);
        painter->setPen(Qt::NoPen);
        painter->setBrush(viewItemOption->backgroundBrush);
        painter->drawPath(path);
    } else {
        QColor overrideColor;
        UnionPainter::Parts parts = UnionPainter::Parts::All;
        // Ignore borders in these cases, as they will use different color from style, and we have no border color in qpalette
        if (option) {
            // Either set different highlight or alternateBase color if they're set
            const bool selected = option->state.testFlag(QStyle::State_Selected);
            const auto palette = option->palette;
            if (selected && palette.isBrushSet(palette.currentColorGroup(), QPalette::Highlight)) {
                overrideColor = option->palette.highlight().color();
                parts = UnionPainter::Parts::PanelOnly;
            }
            if (!selected && palette.isBrushSet(palette.currentColorGroup(), QPalette::AlternateBase)) {
                overrideColor = option->palette.alternateBase().color();
                parts = UnionPainter::Parts::PanelOnly;
            }
        }
        if (viewItemOption->backgroundBrush.style() != Qt::NoBrush) {
            overrideColor = viewItemOption->backgroundBrush.color();
            parts = UnionPainter::Parts::PanelOnly;
        }
        drawBackground(painter, parts);
    }
    painter->restore();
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
