#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::layout
{
  struct SVGFragment;
  struct SVGStroke;
}

namespace krys::web::painting
{
  struct FragmentPaintScope;

  /// @brief Whether the outlines of what's in a fragment are part of its bounds.
  enum class SVGInnerOutlines : bool
  {
    Exclude,
    Include,
  };

  /// @brief How far @p stroke, of a path styled @p style, might reach from it, going by the longest its
  /// miters and square caps could be.
  /// @see https://drafts.csswg.org/css-masking-1/#compute-stroke-bounding-box
  KRYS_NODISCARD float SVGStrokeReach(const layout::SVGStroke &stroke,
                                      const css::ComputedStyle &style) noexcept;

  /// @brief How far @p fragment's outline reaches past what it's around.
  KRYS_NODISCARD float SVGOutlineReach(const layout::SVGFragment &fragment) noexcept;

  /// @brief How far the stroke of the shape @p fragment might reach from it, in the space it's stroked in: a
  /// rectangle's or ellipse's has no mitres or caps that reach further than it.
  KRYS_NODISCARD float SVGShapeStrokeReach(const layout::SVGFragment &fragment) noexcept;

  /// @brief A rectangle around everything @p fragment paints, in its user space, but for its own filter, clip
  /// path and masks.
  KRYS_NODISCARD RectF SVGContentInkBounds(const layout::SVGFragment &fragment,
                                           const FragmentPaintScope &scope, float deviceScaleFactor,
                                           SVGInnerOutlines outlines = SVGInnerOutlines::Include) noexcept;

  /// @brief A rectangle around everything @p fragment paints, in its user space: larger than it needs be
  /// around strokes and what's clipped, whose exact bounds take longer to find. Its own outline is outside
  /// it.
  KRYS_NODISCARD RectF SVGInkBounds(const layout::SVGFragment &fragment, const FragmentPaintScope &scope,
                                    float deviceScaleFactor,
                                    SVGInnerOutlines outlines = SVGInnerOutlines::Include) noexcept;

  /// @brief The same in its parent's user space, with its outline if @p outlines has those of what's in it.
  KRYS_NODISCARD RectF SVGInkBoundsInParent(const layout::SVGFragment &fragment,
                                            const FragmentPaintScope &scope, float deviceScaleFactor,
                                            SVGInnerOutlines outlines = SVGInnerOutlines::Include) noexcept;
}
