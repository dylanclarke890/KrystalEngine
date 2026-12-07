#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"

namespace krys::web::css
{
  struct PropertyParserState;
  class TokenRange;
  class Value;
}

namespace krys::web::css::parse_property
{
  /// @brief A property's lone `<length-percentage>` in range @p R, as its typed specified value.
  /// @note Instantiated for `All`, `NonNegative` and `NonNegativeUnzoomed`.
  template <auto R = All>
  KRYS_NODISCARD RefPtr<Value> ConsumePrimitiveLengthPercentage(TokenRange &tokens,
                                                                PropertyParserState &state) noexcept;

  /// @brief A property's `auto | <length-percentage>` in range @p R, as its typed specified value.
  /// @note Instantiated for `AllUnzoomed` and `NonNegative`.
  template <auto R = All>
  KRYS_NODISCARD RefPtr<Value> ConsumePrimitiveLengthPercentageOrAuto(TokenRange &tokens,
                                                                      PropertyParserState &state) noexcept;
}
