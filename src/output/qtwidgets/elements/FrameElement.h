// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include <QFrame>

#include "AbstractElement.h"
#include "ShadowRenderer.h"

namespace Union
{
namespace Widgets
{
class FrameElement : public AbstractElement
{
    Q_OBJECT

public:
    FrameElement(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;
    bool draw(const QStyleOption *option, QPainter *painter, DrawVariant what = std::nullopt) const override;

    std::optional<qreal> pixelMetric(const QStyleOption *option, QStyle::PixelMetric pixelMetric) const override;
    std::optional<QRectF> subElementRect(const QStyleOption *option, QStyle::SubElement element) const override;

    static Union::IdentifierVariantHash frameAttributesFor(const QStyleOptionFrame *frameOption, const QWidget *widget);
    static Union::IdentifierList frameHintsFor(const QStyleOptionFrame *frameOption);

private:
    qreal frameWidth() const;

    QFrame::Shape m_frameShape = QFrame::Shape::NoFrame;
    void drawShadow() const;
    std::shared_ptr<ShadowRenderer> m_shadowRenderer;
};
}
}
