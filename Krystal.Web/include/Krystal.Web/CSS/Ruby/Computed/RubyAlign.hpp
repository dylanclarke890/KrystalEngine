#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief How ruby content is distributed when it does not fill its box.
  /// @see https://www.w3.org/TR/css-ruby-1/#propdef-ruby-align
  enum class RubyAlign : uint8
  {
    Start,
    Center,
    SpaceBetween,
    SpaceAround,
  };

  consteval RubyAlign MaxEnumValue(RubyAlign) noexcept
  {
    return RubyAlign::SpaceAround;
  }

  consteval auto EnumKeywords(RubyAlign) noexcept
  {
    return KeywordTable<RubyAlign>({
      {RubyAlign::Start, KeywordId::Start},
      {RubyAlign::Center, KeywordId::Center},
      {RubyAlign::SpaceBetween, KeywordId::SpaceBetween},
      {RubyAlign::SpaceAround, KeywordId::SpaceAround},
    });
  }

  KRYS_NODISCARD constexpr RubyAlign InitialRubyAlign() noexcept
  {
    return RubyAlign::SpaceAround;
  }
}
