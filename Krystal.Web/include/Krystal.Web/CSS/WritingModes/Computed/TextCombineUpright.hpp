#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether text is combined into the space of one character in vertical text.
  /// @see https://www.w3.org/TR/css-writing-modes-3/#propdef-text-combine-upright
  enum class TextCombineUpright : bool
  {
    None,
    All,
  };

  consteval TextCombineUpright MaxEnumValue(TextCombineUpright) noexcept
  {
    return TextCombineUpright::All;
  }

  consteval auto EnumKeywords(TextCombineUpright) noexcept
  {
    return KeywordTable<TextCombineUpright>({
      {TextCombineUpright::None, KeywordId::None},
      {TextCombineUpright::All, KeywordId::All},
    });
  }

  KRYS_NODISCARD constexpr TextCombineUpright InitialTextCombine() noexcept
  {
    return TextCombineUpright::None;
  }
}
