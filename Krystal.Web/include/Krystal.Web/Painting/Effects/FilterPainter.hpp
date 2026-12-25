#pragma once

#include "Krystal.Core/Types/Func.hpp"

namespace krys::web
{
  class GraphicsContext;
}

namespace krys::web::layout
{
  struct FilteredBox;
}

namespace krys::web::painting
{
  struct FragmentPaintScope;

  /// @brief Paints what @p paint does, in the context it's called with, through the `filter` of @p box, which
  /// has to be one that filters it (`FilterEffect::Filters`).
  /// @param bounds What it paints is in, in the space @p context is in.
  /// @see https://drafts.csswg.org/filter-effects-1/#FilterProperty
  void PaintFiltered(GraphicsContext &context, const layout::FilteredBox &box, const RectF &bounds,
                     const FragmentPaintScope &scope, float deviceScaleFactor,
                     const Func<void(GraphicsContext &)> &paint) noexcept;
}
