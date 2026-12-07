#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLengthPercentage.hpp"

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
  KRYS_NODISCARD Maybe<css::specified::PrimitiveLengthPercentage<R>>
    ConsumePrimitiveLengthPercentage(TokenRange &tokens, PropertyParserState &state) noexcept;

  /// @brief A property's `auto | <length-percentage>` in range @p R, as its typed specified value.
  /// @note Instantiated for `AllUnzoomed` and `NonNegative`.
  template <auto R = All>
  KRYS_NODISCARD Maybe<css::specified::PrimitiveLengthPercentageOrAuto<R>>
    ConsumePrimitiveLengthPercentageOrAuto(TokenRange &tokens, PropertyParserState &state) noexcept;
}
