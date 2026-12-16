#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether ruby annotations may overlap the text next to their base.
  /// @see https://www.w3.org/TR/css-ruby-1/#propdef-ruby-overhang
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

  KRYS_NODISCARD constexpr RubyOverhang InitialRubyOverhang() noexcept
  {
    return RubyOverhang::Auto;
  }
}
