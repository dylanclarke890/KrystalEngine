#pragma once

#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/CSS/Display/Computed/Display.hpp"

namespace krys::web
{
  class Element;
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
  class BoxTree;
  struct BoxFragment;

  /// @brief The fragment an SVG @p element inside another generates with @p display, or null if it generates
  /// none, not even for elements that refer to it.
  KRYS_NODISCARD Maybe<SVGFragmentType> SVGFragmentTypeOf(const SVGElement &element,
                                                          css::computed::Display display) noexcept;

  /// @brief Lays out the content of the outermost `<svg>`s in @p fragment, the root of @p tree's document, in
  /// the boxes they were given, and finds what it refers to: nothing around them depends on it.
  void LayOutSVGContents(BoxFragment &fragment, const BoxTree &tree) noexcept;

  /// @brief Lays out what's in the outermost @p svgs in @p fragment again, which was laid out before, as were
  /// the others. What those refer to is found again too.
  void LayOutChangedSVGs(BoxFragment &fragment, const BoxTree &tree, Span<Element *const> svgs) noexcept;

  /// @brief Whether anything in @p root, the root of @p tree's document, but what's in the outermost @p svgs
  /// is drawn with something in those: a gradient or filter, for example.
  KRYS_NODISCARD bool IsUsedOutsideSVGs(const BoxFragment &root, const BoxTree &tree,
                                        Span<Element *const> svgs) noexcept;

  /// @brief The boxes in @p root, besides those of the outermost @p svgs, that are drawn with something in
  /// those, or in what's drawn with that: those with effects, and those of other outermost `<svg>`s.
  KRYS_NODISCARD List<const Box *> SVGUsersOf(const BoxFragment &root, const BoxTree &tree,
                                              Span<Element *const> svgs) noexcept;

  /// @brief The stroke @p style gives SVG content, whose lengths and percentages @p lengths resolves.
  /// @see https://svgwg.org/svg2-draft/painting.html#StrokeProperties
  KRYS_NODISCARD SVGStroke SVGStrokeOf(const css::ComputedStyle &style,
                                       const svg::LengthContext &lengths) noexcept;

  /// @brief Sets @p context up to stroke with @p stroke, and the caps and joins of @p style.
  void ApplySVGStroke(GraphicsContext &context, const SVGStroke &stroke,
                      const css::ComputedStyle &style) noexcept;
}
