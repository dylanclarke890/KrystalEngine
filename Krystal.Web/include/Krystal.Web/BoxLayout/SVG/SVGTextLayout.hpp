#pragma once

#include "Krystal.Maths/Geometry/Size.hpp"

namespace krys::web::layout
{
  class BoxTree;
  struct SVGFragment;

  /// @brief Lays out the `<text>` that generated @p fragment, in @p tree and a viewport @p viewport in size,
  /// with the elements in it as its children.
  /// @see https://svgwg.org/svg2-draft/text.html#TextLayoutAlgorithm
  void LayOutSVGText(SVGFragment &fragment, const BoxTree &tree, SizeF viewport) noexcept;
}
