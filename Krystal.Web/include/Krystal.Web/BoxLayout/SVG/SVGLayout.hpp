#pragma once

#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/CSS/Display/Computed/Display.hpp"

namespace krys::web
{
  class GraphicsContext;
  class SVGElement;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::svg
{
  class LengthContext;
}

namespace krys::web::layout
{
  struct BoxFragment;

  /// @brief The fragment an SVG @p element inside another generates with @p display, or null if it generates
  /// none, not even for elements that refer to it.
  KRYS_NODISCARD Maybe<SVGFragmentType> SVGFragmentTypeOf(const SVGElement &element,
                                                          css::computed::Display display) noexcept;

  /// @brief Lays out the content of the outermost `<svg>`s in @p fragment, the root of @p tree's document, in
  /// the boxes they were given, and finds what it refers to: nothing around them depends on it.
  void LayOutSVGContents(BoxFragment &fragment, const BoxTree &tree) noexcept;

  /// @brief The stroke @p style gives SVG content, whose lengths and percentages @p lengths resolves.
  /// @see https://svgwg.org/svg2-draft/painting.html#StrokeProperties
  KRYS_NODISCARD SVGStroke SVGStrokeOf(const css::ComputedStyle &style,
                                       const svg::LengthContext &lengths) noexcept;

  /// @brief Sets @p context up to stroke with @p stroke, and the caps and joins of @p style.
  void ApplySVGStroke(GraphicsContext &context, const SVGStroke &stroke,
                      const css::ComputedStyle &style) noexcept;
}
