#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Paint/WindRule.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-masking-1/#propdef-clip-rule
  enum class ClipRule : bool
  {
    Nonzero,
    Evenodd,
  };

  consteval ClipRule MaxEnumValue(ClipRule) noexcept
  {
    return ClipRule::Evenodd;
  }

  consteval auto EnumKeywords(ClipRule) noexcept
  {
    return KeywordTable<ClipRule>({
      {ClipRule::Nonzero, KeywordId::Nonzero},
      {ClipRule::Evenodd, KeywordId::Evenodd},
    });
  }

  KRYS_NODISCARD constexpr ClipRule InitialClipRule() noexcept
  {
    return ClipRule::Nonzero;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::ClipRule>
  {
    KRYS_NODISCARD constexpr krys::WindRule operator()(computed::ClipRule value) const noexcept
    {
      switch (value)
      {
        case computed::ClipRule::Nonzero: return krys::WindRule::NonZero;
        case computed::ClipRule::Evenodd: return krys::WindRule::EvenOdd;
      }
      krys_unreachable();
    }
  };
}
