#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"

namespace krys::web::css
{
  struct PropertyParserState;
  class TokenRange;
  class Value;
}

namespace krys::web::css::parse_property
{
  /// @brief A property's value as its typed specified value @p T: a number, or one of several numbers and
  /// keywords, tried in the order @p T lists them.
  /// @note Defined in TypedValueDefinitions.hpp, and instantiated with each @p T's `TypedValue`.
  template <typename T>
  KRYS_NODISCARD RefPtr<Value> ConsumeTypedValue(TokenRange &tokens, PropertyParserState &state) noexcept;

  /// @brief A comma-separated list of them.
  template <typename T>
  KRYS_NODISCARD RefPtr<Value> ConsumeTypedValueList(TokenRange &tokens, PropertyParserState &state) noexcept;
}
