#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/Layers/PositionedFragments.hpp"

namespace krys::web::painting
{
  /// @brief The border box that the `filter` of @p positioned, whose own is @p borderBox, is relative to:
  /// that, or its first piece's if it's an inline box.
  KRYS_NODISCARD LayoutRect FilteredBorderBox(const PositionedFragment &positioned,
                                              const LayoutRect &borderBox) noexcept;

  /// @brief A rectangle around what's painted of @p positioned, whose border box is @p borderBox in the
  /// space its transform takes it from, and the layers in it, before its filter.
  LayoutRect FragmentLayerBounds(const PositionedFragment &positioned, const LayoutRect &borderBox,
                                 const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;
}
