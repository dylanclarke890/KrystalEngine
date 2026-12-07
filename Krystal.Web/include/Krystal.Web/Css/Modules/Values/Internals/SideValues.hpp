#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"

namespace krys::web::css
{
  /// @brief The serialised values of the four sides, as few as give them all: a side whose value is its
  /// opposite side's is left off the end (`1px 2px` for `1px 2px 1px 2px`), as the four-sided properties'
  /// syntax fills it in.
  /// @see https://drafts.csswg.org/cssom/#serialize-a-css-value
  /// @see https://drafts.csswg.org/css-box-4/#margin-shorthand
  KRYS_NODISCARD CSSOMString SerialiseSides(const CSSOMString &top, const CSSOMString &right,
                                            const CSSOMString &bottom, const CSSOMString &left) noexcept;
}
