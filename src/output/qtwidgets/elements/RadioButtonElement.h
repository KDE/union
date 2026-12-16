// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2026 Akseli Lahtinen <akselmo@akselmo.dev>

#pragma once

#include "CheckableElement.h"

namespace Union
{
namespace Widgets
{

class IndicatorSubElement;

class RadioButtonElement : public CheckableElement
{
    Q_OBJECT

public:
    RadioButtonElement(const UnionStyle *style, QWidget *widget);

    void update(const QStyleOption *option) override;
};

}
}
