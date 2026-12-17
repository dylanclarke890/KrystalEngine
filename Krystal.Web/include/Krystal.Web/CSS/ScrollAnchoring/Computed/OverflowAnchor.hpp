#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-scroll-anchoring-1/#propdef-overflow-anchor
  enum class OverflowAnchor : bool
  {
    Auto,
    None,
  };

  consteval OverflowAnchor MaxEnumValue(OverflowAnchor) noexcept
  {
    return OverflowAnchor::None;
  }

  consteval auto EnumKeywords(OverflowAnchor) noexcept
  {
    return KeywordTable<OverflowAnchor>({
      {OverflowAnchor::Auto, KeywordId::Auto},
      {OverflowAnchor::None, KeywordId::None},
    });
  }

  KRYS_NODISCARD constexpr OverflowAnchor InitialOverflowAnchor() noexcept
  {
    return OverflowAnchor::Auto;
  }
}
