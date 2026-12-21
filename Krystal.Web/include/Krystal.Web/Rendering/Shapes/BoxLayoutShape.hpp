/*
 * Copyright (C) 2013 Adobe Systems Incorporated. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials
 *    provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
 * OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRoundedRect.hpp"
#include "Krystal.Web/Rendering/Shapes/LayoutShape.hpp"

namespace krys::web
{
  class RenderBox;

  /// @brief The rounded rect of @p renderer's @p box, for a box shape.
  /// @brief The rounded rect of @p box of a box with @p style, whose border box is @p borderBoxRect, with
  /// @p margins, and its content box @p contentInsets in from its border box, for a box without a renderer.
  KRYS_NODISCARD LayoutRoundedRect ComputeRoundedRectForBoxShape(
    css::computed::GeometryBox box, const css::ComputedStyle &style, const LayoutRect &borderBoxRect,
    const RectEdges<LayoutUnit> &margins, const RectEdges<LayoutUnit> &contentInsets) noexcept;

  KRYS_NODISCARD LayoutRoundedRect ComputeRoundedRectForBoxShape(css::computed::GeometryBox box,
                                                                 const RenderBox &renderer) noexcept;

  /// @brief A rounded rect shape: an `inset()`, or a reference box.
  class BoxLayoutShape final : public LayoutShape
  {
  private:
    RoundedRect _bounds;

  public:
    explicit BoxLayoutShape(const RoundedRect &bounds) noexcept : _bounds(bounds)
    {
    }

    KRYS_NODISCARD LayoutRect ShapeMarginLogicalBoundingBox() const noexcept override;

    KRYS_NODISCARD bool IsEmpty() const noexcept override
    {
      return _bounds.IsEmpty();
    }

    KRYS_NODISCARD LineSegment GetExcludedInterval(LayoutUnit logicalTop,
                                                   LayoutUnit logicalHeight) const noexcept override;

  private:
    KRYS_NODISCARD RoundedRect ShapeMarginBounds() const noexcept;
  };
}
