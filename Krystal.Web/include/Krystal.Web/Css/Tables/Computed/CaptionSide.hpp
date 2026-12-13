#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Which side of its table a caption goes on.
  // <'caption-side'> = top | bottom
  // https://drafts.csswg.org/css-tables-3/#propdef-caption-side
  enum class CaptionSide : uint8
  {
    Top,
    Bottom,
  };

  consteval CaptionSide MaxEnumValue(CaptionSide) noexcept
  {
    return CaptionSide::Bottom;
  }

  consteval auto EnumKeywords(CaptionSide) noexcept
  {
    return KeywordTable<CaptionSide>({
      {CaptionSide::Top, KeywordId::Top},
      {CaptionSide::Bottom, KeywordId::Bottom},
    });
  }
}
