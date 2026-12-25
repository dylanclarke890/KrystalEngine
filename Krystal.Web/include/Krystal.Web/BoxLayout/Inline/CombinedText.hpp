/*
 * Copyright (C) 2011 Apple Inc. All rights reserved.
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
 *
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"

namespace krys::web
{
  /// @brief The text of an element with `text-combine-upright: all`: in vertical typographic writing modes,
  /// it's drawn horizontally in the space of one character (1em), with narrower glyphs or compressed to fit.
  /// @see https://drafts.csswg.org/css-writing-modes/#text-combine-upright
  /// @brief How text that `text-combine-upright` sets upright in one em is drawn: the font it's drawn in
  /// (horizontal, perhaps a narrower width variant), its width, ascent and descent in it, and how much it's
  /// compressed horizontally to fit.
  /// @see https://drafts.csswg.org/css-writing-modes-4/#text-combine-upright
  struct CombinedText
  {
    FontCascadeDescription Description;
    float Width {0};
    float Ascent {0};
    float Descent {0};
    float HorizontalScale {1};
  };

  /// @brief How @p text, with @p style, is combined: in its font if it fits an em (with a margin), or else
  /// its half, third or quarter width variant, or else compressed to an em, as Chrome compresses it.
  KRYS_NODISCARD CombinedText CombineText(const css::ComputedStyle &style, utf8_stringview text) noexcept;

  /// @brief Where combined text @p combined starts, on its baseline, to be centred in the box whose rect is
  /// @p boxRect in the space vertical text is painted in, turned a quarter.
  KRYS_NODISCARD PointF CombinedTextOrigin(const CombinedText &combined, const RectF &boxRect) noexcept;
}
