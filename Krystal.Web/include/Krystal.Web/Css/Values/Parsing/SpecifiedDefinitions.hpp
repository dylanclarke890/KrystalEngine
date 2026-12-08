#pragma once

#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberConsumer.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsingOptions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/Specified.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedConsumer.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/AllowedSymbols.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::parse_property
{
  template <typename T>
  Maybe<T> ConsumeSpecified(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return SpecifiedConsumer<T>::Consume(tokens, state, {}, {});
  }

  /// @brief As above, with @p options for its numbers, and the keywords that a relative colour allows in
  /// them.
  template <typename T>
  KRYS_NODISCARD Maybe<T> ConsumeSpecified(TokenRange &tokens, PropertyParserState &state,
                                           const NumberParsingOptions &options,
                                           const AllowedSymbols &symbols = {}) noexcept
  {
    return SpecifiedConsumer<T>::Consume(tokens, state, options, symbols);
  }

  /// @brief One of several types, tried in order.
  template <typename T, typename U, typename... Ts>
  KRYS_NODISCARD Maybe<Variant<T, U, Ts...>> ConsumeSpecified(TokenRange &tokens, PropertyParserState &state,
                                                              const NumberParsingOptions &options = {},
                                                              const AllowedSymbols &symbols = {}) noexcept
  {
    return SpecifiedConsumer<Variant<T, U, Ts...>>::Consume(tokens, state, options, symbols);
  }

  template <typename T>
  Maybe<CommaSeparatedList<T>> ConsumeSpecifiedList(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeCommaSeparatedList(tokens,
                                     [&](TokenRange &range) { return ConsumeSpecified<T>(range, state); });
  }
}
