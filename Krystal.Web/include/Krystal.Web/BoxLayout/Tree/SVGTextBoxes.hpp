#pragma once

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::layout
{
  class ElementBox;

  /// @brief Whether `inline-size` gives the lines of a `<text>` styled @p style a length to wrap at.
  /// @see https://svgwg.org/svg2-draft/text.html#InlineSize
  KRYS_NODISCARD bool IsSVGTextWrapped(const css::ComputedStyle &style) noexcept;

  /// @brief Gives @p boxStyle, of an anonymous box for an element styled @p style, how that paints the text
  /// in it, but for what's inherited: its line decorations and vector effect.
  void CopySVGTextPaintStyle(css::ComputedStyle &boxStyle, const css::ComputedStyle &style) noexcept;

  /// @brief The style of the block box that CSS lays the lines of a `<text>` styled @p style out in: of its
  /// properties, only those for text and paragraphs count.
  /// @see https://svgwg.org/svg2-draft/text.html#TextPropertiesAdaptions
  KRYS_NODISCARD css::ComputedStyle SVGTextBlockStyle(const css::ComputedStyle &style) noexcept;

  /// @brief Gives the boxes in @p block, a `<text>`'s block box, their used values once they're all there:
  /// inline boxes have no margins, borders or padding, and are aligned by SVG's baselines, and nothing wraps
  /// but by `inline-size`. Lines of small text are laid out larger, as CSS rounds their heights.
  void AdjustSVGTextBoxes(ElementBox &block) noexcept;

  /// @brief How far below the text position the alphabetic baseline of the text right in @p box is, which is
  /// a `<text>`'s block box or in one, and has its used values: the baseline it's aligned by is on the text
  /// position, but for its own `baseline-shift` and those of the boxes it's in.
  /// @see https://drafts.csswg.org/css-inline-3/#alignment-baseline-property
  KRYS_NODISCARD float SVGBaselineOffset(const ElementBox &box, bool isOnFirstLine) noexcept;
}
