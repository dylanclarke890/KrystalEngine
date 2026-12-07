#pragma once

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
#include "Krystal.Web/Css/Modules/Values/Parsing/StringDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TimeDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValue.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserOptions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"

namespace krys::web::css::parse_property
{
  namespace detail
  {
    /// @brief The consumer of the types a @p T is one of.
    template <typename T>
    struct TypedValueConsumer
    {
      using type = MetaConsumer<T>;
    };

    template <typename N, typename... Ks>
    struct TypedValueConsumer<css::specified::PrimitiveNumericOrKeyword<N, Ks...>>
    {
      using type = MetaConsumer<Ks..., N>;
    };

    template <typename... Ts>
    struct TypedValueConsumer<Variant<Ts...>>
    {
      using type = MetaConsumer<Ts...>;
    };
  }

  /// @brief As `ConsumeTypedValue`, with @p options.
  template <typename T>
  KRYS_NODISCARD RefPtr<Value> ConsumeTypedValueWithOptions(TokenRange &tokens, PropertyParserState &state,
                                                            PropertyParserOptions options) noexcept
  {
    auto value = detail::TypedValueConsumer<T>::type::Consume(
      tokens, state, AllowedSymbols {}, options,
      [](auto value) -> RefPtr<Value> { return TypedValue<T>::Create(T {krys::move(value)}); });
    return value ? *value : nullptr;
  }

  template <typename T>
  RefPtr<Value> ConsumeTypedValue(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeTypedValueWithOptions<T>(tokens, state, {});
  }

  template <typename T>
  RefPtr<Value> ConsumeTypedValueList(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeListSeparatedBy<',', ListBounds::MinimumOf(1), ListOptimization::SingleValue, ValueList>(
      tokens, [](TokenRange &tokens, PropertyParserState &state)
      { return ConsumeTypedValue<T>(tokens, state); }, state);
  }
}
