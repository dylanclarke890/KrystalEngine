#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether an element has to create a stacking context.
  // <'isolation'> = auto | isolate
  // https://www.w3.org/TR/compositing-1/#isolation
  enum class Isolation : bool
  {
    Auto,
    Isolate,
  };

  consteval Isolation MaxEnumValue(Isolation) noexcept
  {
    return Isolation::Isolate;
  }

  consteval auto EnumKeywords(Isolation) noexcept
  {
    return KeywordTable<Isolation>({
      {Isolation::Auto, KeywordId::Auto},
      {Isolation::Isolate, KeywordId::Isolate},
    });
  }
}
