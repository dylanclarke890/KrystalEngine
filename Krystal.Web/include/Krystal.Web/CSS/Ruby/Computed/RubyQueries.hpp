#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class Element;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether @p style is an `<rt>`'s with `ruby-position: inter-character`, which sets its text
  /// vertically beside each character of the base.
  /// @param element The element the style is for, or null.
  /// @see https://drafts.csswg.org/css-ruby-1/#valdef-ruby-position-inter-character
  KRYS_NODISCARD bool IsInterCharacterRubyText(const ComputedStyle &style, const Element *element) noexcept;
}
