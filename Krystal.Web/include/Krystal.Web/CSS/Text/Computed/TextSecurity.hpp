#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether text is drawn as discs, as in password fields.
  enum class TextSecurity : bool
  {
    None,
    Disc,
  };

  consteval TextSecurity MaxEnumValue(TextSecurity) noexcept
  {
    return TextSecurity::Disc;
  }

  consteval auto EnumKeywords(TextSecurity) noexcept
  {
    return KeywordTable<TextSecurity>({
      {TextSecurity::None, KeywordId::None},
      {TextSecurity::Disc, KeywordId::Disc},
    });
  }

  KRYS_NODISCARD constexpr TextSecurity InitialTextSecurity() noexcept
  {
    return TextSecurity::None;
  }
}
