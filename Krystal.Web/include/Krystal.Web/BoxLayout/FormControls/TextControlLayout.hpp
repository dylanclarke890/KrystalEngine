#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/BoxLayout/LayoutUnits.hpp"

namespace krys::web
{
  class Element;
  class HTMLTextFormControlElement;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::layout
{
  /// @brief @p element as a text control, if it is one: an `input` showing a text field, or a `textarea`.
  KRYS_NODISCARD const HTMLTextFormControlElement *TextControlOf(const Element *element) noexcept;

  /// @brief Whether @p control shows one line, centred in it, as an `input` does.
  KRYS_NODISCARD bool IsSingleLineTextControl(const HTMLTextFormControlElement &control) noexcept;

  /// @brief The content width of @p control, whose style is @p style, with an auto width and
  /// `field-sizing: fixed`: as wide as its `size` or `cols` attribute's number of average characters, with
  /// room for its decorations, @p caretWidth for its caret, and a `textarea`'s scrollbar.
  /// @see https://html.spec.whatwg.org/multipage/rendering.html#the-input-element-as-a-text-entry-widget
  /// @see https://html.spec.whatwg.org/multipage/rendering.html#the-textarea-element-2
  KRYS_NODISCARD LayoutUnit TextControlContentWidth(const HTMLTextFormControlElement &control,
                                                    const css::ComputedStyle &style,
                                                    LayoutUnit caretWidth) noexcept;

  /// @brief How many lines high @p control is with an auto height and `field-sizing: fixed`: a `textarea`'s
  /// `rows` attribute's number, or one.
  KRYS_NODISCARD int32 TextControlLineCount(const HTMLTextFormControlElement &control) noexcept;
}
