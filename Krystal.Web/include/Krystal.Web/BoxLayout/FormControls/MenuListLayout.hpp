#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Web/BoxLayout/LayoutUnits.hpp"

namespace krys::web
{
  class Element;
  class HTMLSelectElement;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::layout
{
  /// @brief @p element as a drop-down menu, if it's a `select` shown as one. One with a base appearance
  /// isn't: it's laid out as its display says.
  /// @see https://html.spec.whatwg.org/multipage/rendering.html#the-select-element-2
  KRYS_NODISCARD const HTMLSelectElement *MenuListOf(const Element *element) noexcept;

  /// @brief The text @p select shows, its selected option's, or a line break if it has none, for its height.
  KRYS_NODISCARD utf8_string MenuListText(const HTMLSelectElement &select) noexcept;

  /// @brief Styles the block that holds @p text, what @p select shows, whose style is @p style: it fills the
  /// menu, with room for the theme's arrow, in its selected option's direction.
  void AdjustMenuListContentStyle(const HTMLSelectElement &select, const css::ComputedStyle &style,
                                  utf8_stringview text, css::ComputedStyle &contentStyle) noexcept;

  /// @brief How wide @p select's widest option is, in @p style, its own, or with @p sizeContained the least
  /// the theme makes it.
  KRYS_NODISCARD LayoutUnit MenuListOptionsWidth(const HTMLSelectElement &select,
                                                 const css::ComputedStyle &style,
                                                 bool sizeContained) noexcept;
}
