#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Web/BoxLayout/LayoutUnits.hpp"

namespace krys::web
{
  class Element;
  class HTMLInputElement;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::layout
{
  /// @brief @p element as a file input, if it is one: a button, then the name of the file chosen.
  /// @see https://html.spec.whatwg.org/multipage/rendering.html#the-input-element-as-a-file-upload-control
  KRYS_NODISCARD const HTMLInputElement *FileInputOf(const Element *element) noexcept;

  /// @brief The button of the file input @p input.
  KRYS_NODISCARD const Element *FileInputButton(const HTMLInputElement &input) noexcept;

  /// @brief How wide the content of @p input is, in @p style, its own: as much as 34 zeros, or its button,
  /// @p buttonWidth wide with its margins (0 without one), with what it shows when no file is chosen.
  KRYS_NODISCARD LayoutUnit FileInputContentWidth(const HTMLInputElement &input,
                                                  const css::ComputedStyle &style,
                                                  LayoutUnit buttonWidth) noexcept;

  /// @brief How far the text of a file input is from its start, past its button, @p buttonWidth wide with its
  /// margins.
  KRYS_NODISCARD LayoutUnit FileInputTextStart(LayoutUnit buttonWidth) noexcept;

  /// @brief What @p input shows after its button: the names of its files, how many there are, or that none is
  /// chosen, cut to fit @p width in the font of @p style.
  KRYS_NODISCARD utf8_string FileInputText(const HTMLInputElement &input, const css::ComputedStyle &style,
                                           LayoutUnit width) noexcept;

  /// @brief The baseline of a file input's text from its content's top, in @p style, if it has no button
  /// whose text it lines up with.
  KRYS_NODISCARD LayoutUnit FileInputLineBaseline(const css::ComputedStyle &style) noexcept;
}
