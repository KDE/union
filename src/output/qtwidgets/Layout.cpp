// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#include "Layout.h"

#include "Layouter.h"
#include "StyleGroupWrapper.h"
#include "elements/AbstractElement.h"
#include "elements/IconSubElement.h"
#include "elements/TextSubElement.h"

using namespace Union::Widgets;
using namespace Union::Properties;

void WidgetsLayouter::update(AbstractElement *parent, const QRectF &rect)
{

    if (!parent || !parent->properties()) {
        return;
    }

    // Setup the container rectangle
    const QRectF containerRect = rect.isNull() ? parent->rect() : rect;
    auto items = createItems(parent, containerRect);

    // Actual layouting starts here
    Layouter layout;

    for (const auto &item : std::as_const(items)) {
        auto element = qobject_cast<AbstractElement *>(item.object);
        if (!element) {
            continue;
        }
        auto properties = element->properties();

        Layouter::LayoutContainer *container = &(layout.itemContainer);
        switch (item.container) {
        case AlignmentContainer::Content:
            container = &(layout.contentContainer);
            break;
        case AlignmentContainer::Background:
            container = &(layout.backgroundContainer);
            break;
        case AlignmentContainer::Item:
            break;
        }

        bool stackCenter = item.verticalAlignment == Union::Properties::Alignment::StackCenter;
        bool stackFill = item.verticalAlignment == Union::Properties::Alignment::StackFill;

        switch (item.horizontalAlignment) {
        case Union::Properties::Alignment::Unspecified:
        case Union::Properties::Alignment::StackCenter:
        case Union::Properties::Alignment::StackFill:
            qCWarning(UNION_QTWIDGETS()) << "Alignment" << item.horizontalAlignment << "not supported for horizontal alignment, item" << item.object
                                         << "will use Start alignment";
            [[fallthrough]];
        case Union::Properties::Alignment::Start:
            container->start.items.append(item);
            container->start.stackCenter = container->start.stackCenter || stackCenter;
            container->start.stackFill = container->start.stackFill || stackFill;
            break;
        case Union::Properties::Alignment::Center:
            container->center.items.append(item);
            container->center.stackCenter = container->center.stackCenter || stackCenter;
            container->center.stackFill = container->center.stackFill || stackFill;
            break;
        case Union::Properties::Alignment::End:
            container->end.items.append(item);
            container->end.stackCenter = container->end.stackCenter || stackCenter;
            container->end.stackFill = container->end.stackFill || stackFill;
            break;
        case Union::Properties::Alignment::Fill:
            container->fill.items.append(item);
            container->fill.stackCenter = container->fill.stackCenter || stackCenter;
            container->fill.stackFill = container->fill.stackFill || stackFill;
            break;
        }
    }

    layout.size = containerRect.size();
    layout.spacing = parent->propertyWrapper().spacing();
    layout.padding = parent->propertyWrapper().padding();
    layout.inset = parent->propertyWrapper().inset();

    layout.layout();

    for (auto container : {layout.itemContainer, layout.backgroundContainer, layout.contentContainer}) {
        for (auto bucket : container.buckets()) {
            for (auto item : std::as_const(bucket->items)) {
                auto abstractElement = qobject_cast<AbstractElement *>(item.object);
                if (!abstractElement) {
                    continue;
                }
                auto positionInParent = item.position;
                auto mapped = positionInParent + containerRect.topLeft();
                auto newRect = abstractElement->rect();
                newRect.setX(std::round(mapped.x()));
                newRect.setY(std::round(mapped.y()));
                newRect.setSize(QSizeF{std::ceil(item.size.width()), std::ceil(item.size.height())});
                abstractElement->setRect(newRect);
            }
        }
    }
}

QList<Union::Layouter::LayoutItem> WidgetsLayouter::createItems(AbstractElement *parent, const QRectF &rect)
{
    QList<Layouter::LayoutItem> items;
    // Prepare all subelements
    const auto subElements = parent->childElements();
    for (const auto &subElement : subElements) {
        if (!subElement->isVisible()) {
            continue;
        }

        // NOTE: Currently text and icon are part of the main element, but eventually
        // will be moved as their own elements<
        const auto properties = subElement->properties();
        if (!properties) {
            continue;
        }

        const auto propertyWrapper = subElement->propertyWrapper();
        Union::Properties::Alignment horizontalAlignment;
        Union::Properties::Alignment verticalAlignment;
        Union::Properties::AlignmentContainer container;
        int order = 0;
        QRectF elementRect = rect;
        // NOTE: For now icon and text are their own things, so check them separately.
        // in future this should be unnecessary.
        if (auto iconElement = qobject_pointer_cast<IconSubElement>(subElement)) {
            // Some styleoptions provide us an icon size, use it if its not null
            auto iconSize = iconElement->size();
            if (!iconSize.isValid()) {
                elementRect.setWidth(properties->safePropertyLookup(0.0, &StylePropertyGroup::icon, &IconPropertyGroup::width));
                elementRect.setHeight(properties->safePropertyLookup(0.0, &StylePropertyGroup::icon, &IconPropertyGroup::height));
            } else {
                elementRect.setWidth(iconSize.width());
                elementRect.setHeight(iconSize.height());
            }
            horizontalAlignment = properties->safePropertyLookup(Union::Properties::Alignment::Unspecified,
                                                                 &StylePropertyGroup::icon,
                                                                 &IconPropertyGroup::alignment,
                                                                 &AlignmentPropertyGroup::horizontal);
            verticalAlignment = properties->safePropertyLookup(Union::Properties::Alignment::Unspecified,
                                                               &StylePropertyGroup::icon,
                                                               &IconPropertyGroup::alignment,
                                                               &AlignmentPropertyGroup::vertical);
            order = properties->safePropertyLookup(0, &StylePropertyGroup::icon, &IconPropertyGroup::alignment, &AlignmentPropertyGroup::order);
            container = properties->safePropertyLookup(Union::Properties::AlignmentContainer::Content,
                                                       &StylePropertyGroup::icon,
                                                       &IconPropertyGroup::alignment,
                                                       &AlignmentPropertyGroup::container);
        } else if (auto textElement = qobject_pointer_cast<TextSubElement>(subElement) /*|| subElement == ElementString::ShortcutText */) {
            horizontalAlignment = safePropertyLookup(properties,
                                                     Alignment::Unspecified,
                                                     &StylePropertyGroup::text,
                                                     &TextPropertyGroup::alignment,
                                                     &AlignmentPropertyGroup::horizontal);
            verticalAlignment = safePropertyLookup(properties,
                                                   Alignment::Unspecified,
                                                   &StylePropertyGroup::text,
                                                   &TextPropertyGroup::alignment,
                                                   &AlignmentPropertyGroup::vertical);
            auto optionText = textElement->text();
            // if we are a menuitem and have a shortcut, we need to split the text with /t and place them according their alignments
            const int tabPosition(optionText.indexOf(QLatin1Char('\t')));
            if (tabPosition >= 0) {
                QString accelerator(optionText.mid(tabPosition + 1));
                // TODO Menu shortcut text needs a proper subelement
                // if (subElement == ElementString::ShortcutText) {
                //     optionText = optionText.mid(tabPosition + 1);
                // } else {
                optionText = optionText.left(tabPosition);
                // }
            }
            // When layouting, ensure we take mnemonics into account
            auto textFlags = propertyWrapper.textFlags(subElement->direction());
            textFlags |= Qt::TextShowMnemonic;

            auto fontMetrics = QFontMetrics{QFont{}};
            if (subElement->widget()) {
                fontMetrics = QFontMetrics(subElement->widget()->font());
            }
            if (properties->text() && properties->text()->font()) {
                fontMetrics = QFontMetrics(properties->text()->font()->toQFont());
            }
            elementRect = fontMetrics.boundingRect(rect.toRect(), textFlags, optionText);
            order = properties->safePropertyLookup(0, &StylePropertyGroup::text, &TextPropertyGroup::alignment, &AlignmentPropertyGroup::order);
            container = properties->safePropertyLookup(Union::Properties::AlignmentContainer::Content,
                                                       &StylePropertyGroup::text,
                                                       &TextPropertyGroup::alignment,
                                                       &AlignmentPropertyGroup::container);
        } else {
            elementRect.setWidth(properties->safePropertyLookup(0.0, &StylePropertyGroup::layout, &LayoutPropertyGroup::width));
            elementRect.setHeight(properties->safePropertyLookup(0.0, &StylePropertyGroup::layout, &LayoutPropertyGroup::height));
            horizontalAlignment = properties->safePropertyLookup(Union::Properties::Alignment::Unspecified,
                                                                 &StylePropertyGroup::layout,
                                                                 &LayoutPropertyGroup::alignment,
                                                                 &AlignmentPropertyGroup::horizontal);
            verticalAlignment = properties->safePropertyLookup(Union::Properties::Alignment::Unspecified,
                                                               &StylePropertyGroup::layout,
                                                               &LayoutPropertyGroup::alignment,
                                                               &AlignmentPropertyGroup::vertical);
            order = properties->safePropertyLookup(0, &StylePropertyGroup::layout, &LayoutPropertyGroup::alignment, &AlignmentPropertyGroup::order);
            container = properties->safePropertyLookup(Union::Properties::AlignmentContainer::Content,
                                                       &StylePropertyGroup::layout,
                                                       &LayoutPropertyGroup::alignment,
                                                       &AlignmentPropertyGroup::container);
        }
        Layouter::LayoutItem item = Layouter::LayoutItem();
        item.object = qobject_cast<QObject *>(subElement.get());
        item.horizontalAlignment = horizontalAlignment;
        item.verticalAlignment = verticalAlignment;
        item.order = order;
        item.implicitSize = elementRect.size();
        item.container = container;
        items.append(item);
    }
    return items;
}
