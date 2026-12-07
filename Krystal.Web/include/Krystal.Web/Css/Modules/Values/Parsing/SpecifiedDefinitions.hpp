#pragma once

#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AngleDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/IntegerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Specified.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/StringDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TimeDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserOptions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::parse_property
{
  namespace detail
  {
    /// @brief The consumer of the types a @p T is one of.
    template <typename T>
    struct SpecifiedConsumer
    {
      using type = MetaConsumer<T>;
    };

    template <typename N, typename... Ks>
    struct SpecifiedConsumer<css::specified::PrimitiveNumericOrKeyword<N, Ks...>>
    {
      using type = MetaConsumer<Ks..., N>;
    };

    template <typename... Ts>
    struct SpecifiedConsumer<css::specified::NumericVariant<Ts...>>
    {
      using type = MetaConsumer<Ts...>;
    };

    template <typename... Ts>
    struct SpecifiedConsumer<Variant<Ts...>>
    {
      using type = MetaConsumer<Ts...>;
    };
  }

  /// @brief As `ConsumeSpecified`, with @p options.
  template <typename T>
  KRYS_NODISCARD Maybe<T> ConsumeSpecifiedWithOptions(TokenRange &tokens, PropertyParserState &state,
                                                      PropertyParserOptions options) noexcept
  {
    return detail::SpecifiedConsumer<T>::type::Consume(tokens, state, AllowedSymbols {}, options,
                                                       [](auto value) -> T { return T {krys::move(value)}; });
  }

  template <typename T>
  Maybe<T> ConsumeSpecified(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeSpecifiedWithOptions<T>(tokens, state, {});
  }

  template <typename T>
  Maybe<CommaSeparatedList<T>> ConsumeSpecifiedList(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeCommaSeparatedList(tokens, ConsumeSpecified<T>, state);
  }
}
