#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether an element's width and height size its content box or its border box.
  /// @see https://drafts.csswg.org/css-sizing-3/#propdef-box-sizing
  enum class BoxSizing : bool
  {
    ContentBox,
    BorderBox,
  };

  consteval BoxSizing MaxEnumValue(BoxSizing) noexcept
  {
    return BoxSizing::BorderBox;
  }

  consteval auto EnumKeywords(BoxSizing) noexcept
  {
    return KeywordTable<BoxSizing>({
      {BoxSizing::ContentBox, KeywordId::ContentBox},
      {BoxSizing::BorderBox, KeywordId::BorderBox},
    });
  }

  KRYS_NODISCARD constexpr BoxSizing InitialBoxSizing() noexcept
  {
    return BoxSizing::ContentBox;
  }
}
