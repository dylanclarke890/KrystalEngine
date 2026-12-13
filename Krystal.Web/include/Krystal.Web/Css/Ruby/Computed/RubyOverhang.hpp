#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether ruby annotations may overlap the text next to their base.
  // <'ruby-overhang'> = auto | none
  // https://www.w3.org/TR/css-ruby-1/#propdef-ruby-overhang
  enum class RubyOverhang : bool
  {
    Auto,
    None,
  };

  consteval RubyOverhang MaxEnumValue(RubyOverhang) noexcept
  {
    return RubyOverhang::None;
  }

  consteval auto EnumKeywords(RubyOverhang) noexcept
  {
    return KeywordTable<RubyOverhang>({
      {RubyOverhang::Auto, KeywordId::Auto},
      {RubyOverhang::None, KeywordId::None},
    });
  }
}
