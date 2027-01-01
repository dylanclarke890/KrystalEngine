#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"

namespace krys::web::painting
{
  /// @brief Paints a list marker's @p fragment, whose border box is @p borderBox: a bullet as a filled
  /// circle, a circle's outline or a filled square a third of the ascent across, or else its text, as the
  /// render tree's markers paint; and if it's selected, its border box in @p selectionColour, under its
  /// text or bullet or over its image.
  void PaintListMarker(GraphicsContext &context, const layout::BoxFragment &fragment,
                       const LayoutRect &borderBox, float deviceScaleFactor,
                       const Maybe<Colour> &selectionColour) noexcept;

  /// @brief Paints the SVG or image a replaced box's @p fragment shows, whose border box is @p borderBox.
  /// An image is where its `object-fit` and `object-position` put it, clipped to its content box, in its
  /// `image-orientation` and with the interpolation its `image-rendering` asks for.
  void PaintReplacedContent(GraphicsContext &context, const layout::BoxFragment &fragment,
                            const LayoutRect &borderBox, const FragmentPaintScope &scope,
                            float deviceScaleFactor) noexcept;
}
