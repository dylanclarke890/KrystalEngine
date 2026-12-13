#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::computed
{
  /// @brief Which baseline of the boxes a `<baseline-position>` aligns by.
  // [ first | last ]
  // https://drafts.csswg.org/css-align/#baseline-alignment-preference
  enum class BaselinePreference : bool
  {
    First,
    Last,
  };

  consteval BaselinePreference MaxEnumValue(BaselinePreference) noexcept
  {
    return BaselinePreference::Last;
  }

  consteval auto EnumKeywords(BaselinePreference) noexcept
  {
    return KeywordTable<BaselinePreference>({
      {BaselinePreference::First, KeywordId::First},
      {BaselinePreference::Last, KeywordId::Last},
    });
  }
}
