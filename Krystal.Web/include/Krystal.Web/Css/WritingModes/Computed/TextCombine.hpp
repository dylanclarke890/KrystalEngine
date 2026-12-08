#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief Whether text is combined into the space of one character in vertical text.
  // <'text-combine-upright'> = none | all
  // https://www.w3.org/TR/css-writing-modes-3/#propdef-text-combine-upright
  enum class TextCombine : bool
  {
    None,
    All,
  };

  consteval TextCombine MaxEnumValue(TextCombine) noexcept
  {
    return TextCombine::All;
  }

  consteval auto EnumKeywords(TextCombine) noexcept
  {
    return KeywordTable<TextCombine>({
      {TextCombine::None, ValueId::None},
      {TextCombine::All, ValueId::All},
    });
  }
}
