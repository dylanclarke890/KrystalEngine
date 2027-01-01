#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Web/BoxLayout/LayoutUnits.hpp"

namespace krys::web
{
  class Element;
  class FontCascade;
  class HTMLElement;
  class HTMLSelectElement;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::layout
{
  /// @brief The room at each end of a list box's rows, beside their text.
  constexpr int32 ListBoxRowInset = 2;

  /// @brief The space after each of a list box's rows but the last.
  constexpr int32 ListBoxRowSpacing = 1;

  /// @brief @p element as a list box, if it's a `select` shown as one: it lays out and paints its options and
  /// groups as rows itself, and they generate no boxes.
  /// @see https://html.spec.whatwg.org/multipage/rendering.html#the-select-element-2
  KRYS_NODISCARD const HTMLSelectElement *ListBoxOf(const Element *element) noexcept;

  /// @brief The text of @p item, an option's or group's row in a list box with @p style; empty for others.
  KRYS_NODISCARD utf8_string ListBoxRowText(const HTMLElement &item,
                                            const css::ComputedStyle &style) noexcept;

  /// @brief The font of @p item's row in a list box with @p style: bolder for a group's.
  KRYS_NODISCARD FontCascade ListBoxRowFont(HTMLElement &item, const css::ComputedStyle &style) noexcept;

  /// @brief How high each row of a list box with @p style is, with the space after it.
  KRYS_NODISCARD LayoutUnit ListBoxRowHeight(const css::ComputedStyle &style) noexcept;

  /// @brief How high all of @p select's rows are together, in @p style, its own.
  KRYS_NODISCARD LayoutUnit ListBoxContentHeight(const HTMLSelectElement &select,
                                                 const css::ComputedStyle &style) noexcept;

  /// @brief How high @p select's content box is by itself, in @p style, its own: as many rows as its size
  /// says, or as it has with `field-sizing: content`.
  KRYS_NODISCARD LayoutUnit ListBoxVisibleHeight(const HTMLSelectElement &select,
                                                 const css::ComputedStyle &style) noexcept;

  /// @brief How wide @p select's rows are, in @p style, its own: as its widest text, or with @p contained as
  /// if they had none.
  KRYS_NODISCARD LayoutUnit ListBoxRowsWidth(const HTMLSelectElement &select, const css::ComputedStyle &style,
                                             bool contained) noexcept;
}
