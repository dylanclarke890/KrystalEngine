#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  /// @brief The string shown at a hyphenation point: `hyphenate-character`, where `auto` is U+2010 HYPHEN
  /// when the primary font has it and the hyphen-minus otherwise.
  KRYS_NODISCARD const CSSOMStringAtom &HyphenateCharacter(const ComputedStyle &style) noexcept;
}
