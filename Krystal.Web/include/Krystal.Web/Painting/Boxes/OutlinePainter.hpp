/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2003-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2010 Google Inc. All rights reserved.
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
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderRadius.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web
{
  class GraphicsContext;

  /// @brief Paints boxes' outlines (`outline`), and focus rings for `outline-style: auto`.
  class OutlinePainter
  {
  public:
    /// @brief Paints an outline of @p style (not `auto`) around @p paintRect into @p context at
    /// @p deviceScaleFactor, for a box without a renderer.
    static void PaintOutline(GraphicsContext &context, float deviceScaleFactor,
                             const css::ComputedStyle &style, const LayoutRect &paintRect) noexcept;

    /// @brief Paints an inline box's outline of @p style (not `auto`) around @p lineRects, its rectangles on
    /// its lines, shrink-wrapped into one shape where they touch, for a box without a renderer.
    static void PaintOutlineWithLineRects(GraphicsContext &context, float deviceScaleFactor,
                                          const css::ComputedStyle &style,
                                          const List<LayoutRect> &lineRects) noexcept;

    /// @brief Paints the focus ring of `outline-style: auto` in @p style around @p focusRingRects.
    static void PaintFocusRing(GraphicsContext &context, float deviceScaleFactor,
                               const css::ComputedStyle &style,
                               const List<LayoutRect> &focusRingRects) noexcept;

    /// @brief One path outlining @p rects (an inline's line boxes) with the box's corner radii, at @p zoom,
    /// on its first and last lines, or an empty path when they don't join into one shape.
    KRYS_NODISCARD static Path PathWithShrinkWrappedRects(const List<RectF> &rects,
                                                          const css::computed::BorderRadius &radii,
                                                          float outlineOffset, WritingMode writingMode,
                                                          float deviceScaleFactor,
                                                          css::ZoomFactor zoom) noexcept;
  };
}
