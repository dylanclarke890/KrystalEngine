#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLength.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css
{
  struct PropertyParserState;
  class TokenRange;
  class Value;
}

namespace krys::web::css::parse_property
{
  /// @brief A property's lone `<length>`, as its typed specified value.
  KRYS_NODISCARD Maybe<css::specified::PrimitiveLength<>>
    ConsumePrimitiveLength(TokenRange &tokens, PropertyParserState &state) noexcept;

  /// @brief A property's `<length [0,inf]>` or the keyword @p K, as its typed specified value.
  /// @note Instantiated for `auto` and `none`.
  template <typename K>
  KRYS_NODISCARD Maybe<css::specified::PrimitiveLengthOrKeyword<NonNegative, K>>
    ConsumePrimitiveLengthOrKeyword(TokenRange &tokens, PropertyParserState &state) noexcept;
}
