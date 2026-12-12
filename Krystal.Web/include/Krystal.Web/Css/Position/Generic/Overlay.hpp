#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css
{
  /// @brief Whether an element in the top layer is rendered there.
  // <'overlay'> = none | auto
  // https://drafts.csswg.org/css-position-4/#overlay
  enum class Overlay : bool
  {
    None,
    Auto,
  };

  consteval Overlay MaxEnumValue(Overlay) noexcept
  {
    return Overlay::Auto;
  }

  consteval auto EnumKeywords(Overlay) noexcept
  {
    return KeywordTable<Overlay>({
      {Overlay::None, KeywordId::None},
      {Overlay::Auto, KeywordId::Auto},
    });
  }
}
