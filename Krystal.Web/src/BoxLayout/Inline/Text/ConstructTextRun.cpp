/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 *           (C) 2007 David Smith (catfish.man@gmail.com)
 * Copyright (C) 2003-2025 Apple Inc. All rights reserved.
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "Krystal.Web/BoxLayout/Inline/Text/ConstructTextRun.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"

namespace krys::web
{
  TextRun ConstructTextRun(utf8_stringview stringView, const css::ComputedStyle &style,
                           ExpansionBehavior expansion, EnumSet<TextRunFlag> flags) noexcept
  {
    auto textDirection = text::TextDirection::LTR;
    bool directionalOverride = false;
    if (flags.contains(TextRunFlag::RespectDirection))
    {
      textDirection = style.GetWritingMode().BidiDirection();
    }
    if (flags.contains(TextRunFlag::RespectDirectionOverride))
    {
      directionalOverride = IsOverride(style.UnicodeBidi());
    }

    // The security disc characters (-webkit-text-security) were dropped, so the text is used as it is.
    return TextRun {.Text = stringView,
                    .Direction = textDirection,
                    .DirectionalOverride = directionalOverride,
                    .ExpansionBehavior = expansion};
  }
}
