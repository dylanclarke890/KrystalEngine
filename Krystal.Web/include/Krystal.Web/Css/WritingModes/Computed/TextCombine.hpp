#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordMappings.hpp"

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
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::TextCombine
#define KRYS_MAPPING_FOR_EACH(CASE) CASE(None) CASE(All)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}
