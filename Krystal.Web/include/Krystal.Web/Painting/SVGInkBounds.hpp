#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"

namespace krys::web::layout
{
  struct SVGFragment;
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
