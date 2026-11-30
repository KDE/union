// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>
// SPDX-FileCopyrightText: 2026 Arjen Hiemstra <ahiemstra@heimr.nl>

#pragma once

#include "AbstractElement.h"

namespace Union
{
namespace Widgets
{

class MainWindowElement : public AbstractElement
{
    Q_OBJECT

public:
    MainWindowElement(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;
    std::optional<int> styleHint(const QStyleOption *option, QStyle::StyleHint styleHint) const override;

protected:
    bool eventFilter(QObject *target, QEvent *event) override;
};
}
}
