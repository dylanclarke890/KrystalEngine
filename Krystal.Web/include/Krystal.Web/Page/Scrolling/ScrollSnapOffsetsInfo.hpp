/*
 * Copyright (C) 2016 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"
#include <utility>

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web
{
  class Element;
  class RenderBox;
  class ScrollableArea;
  class WritingMode;

  /// @brief A scroll offset that a scroll container can snap to on one axis.
  struct SnapOffset
  {
    LayoutUnit Offset;
    css::computed::ScrollSnapStop Stop {css::computed::ScrollSnapStop::Normal};
    bool HasSnapAreaLargerThanViewport {false};
    /// @brief The snap areas (in `ScrollSnapOffsetsInfo::SnapAreas`) that align at this offset.
    List<uint32> SnapAreaIndices;
  };

  /// @brief The snap positions of a scroll container.
  /// @see https://drafts.csswg.org/css-scroll-snap-1/#snap-position
  struct ScrollSnapOffsetsInfo
  {
    css::computed::ScrollSnapStrictness Strictness {css::computed::ScrollSnapStrictness::Proximity};
    List<SnapOffset> HorizontalSnapOffsets;
    List<SnapOffset> VerticalSnapOffsets;
    /// @brief The snap areas, relative to the scroll offsets.
    List<LayoutRect> SnapAreas;
    /// @brief The element of each of `SnapAreas`.
    List<WeakPtr<web::Element>> SnapAreaTargets;

    KRYS_NODISCARD const List<SnapOffset> &OffsetsForAxis(ScrollEventAxis axis) const noexcept
    {
      return axis == ScrollEventAxis::Vertical ? VerticalSnapOffsets : HorizontalSnapOffsets;
    }

    /// @brief The offset on @p axis to snap to, for a scroll to @p destination, and which of the axis's snap
    /// offsets that is: none if it doesn't snap.
    /// @param velocity The scroll's direction on @p axis: 0 for the closest offset.
    /// @param originalOffset Where a directional scroll started on @p axis, which it doesn't snap back to or
    /// before.
    /// @see https://drafts.csswg.org/css-scroll-snap-1/#choosing
    KRYS_NODISCARD std::pair<LayoutUnit, Maybe<uint32>>
      ClosestSnapOffset(ScrollEventAxis axis, const LayoutSize &viewportSize, LayoutPoint destination,
                        float velocity, Maybe<LayoutUnit> originalOffset = null) const noexcept;
  };

  /// @brief A box that a scroll container may snap to.
  struct SnapBox
  {
    web::Element *SnapElement {nullptr};

    const css::ComputedStyle *Style {nullptr};

    /// @brief The bounding box of its border box, relative to the scroll container's border box when that
    /// isn't scrolled.
    LayoutRect Bounds;
  };

  /// @brief Gives @p scrollableArea, whose box has @p style, the snap offsets of @p boxes, or none if it
  /// isn't a scroll snap container.
  /// @param viewportRect The optimal viewing region's starting point, in border box coordinates.
  /// @see https://drafts.csswg.org/css-scroll-snap-1/#scroll-snap-type
  void UpdateSnapOffsets(ScrollableArea &scrollableArea, const css::ComputedStyle &style,
                         const LayoutRect &viewportRect, Span<const SnapBox> boxes) noexcept;

  /// @brief Gives @p scrollableArea the snap offsets of the boxes that snap in @p scrollingElementBox, or
  /// none if it isn't a scroll snap container.
  /// @param viewportRect The optimal viewing region's starting point, in border box coordinates.
  /// @see https://drafts.csswg.org/css-scroll-snap-1/#scroll-snap-type
  void UpdateSnapOffsetsForScrollableArea(ScrollableArea &scrollableArea,
                                          const RenderBox &scrollingElementBox,
                                          const LayoutRect &viewportRect) noexcept;
}
