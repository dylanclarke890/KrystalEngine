#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveLength.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserOptions.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLength.hpp"

namespace krys::web::css::parse_property
{
  Maybe<css::specified::PrimitiveLength<>> ConsumePrimitiveLength(TokenRange &tokens,
                                                                  PropertyParserState &state) noexcept
  {
    using Specified = css::specified::PrimitiveLength<>;
    auto value =
      MetaConsumer<Specified>::Consume(tokens, state, {}, {.UnitlessZeroLength = AllowUnitlessZero(true)},
                                       [](auto value) -> Specified { return Specified {krys::move(value)}; });
    return value;
  }

  template <typename K>
  Maybe<css::specified::PrimitiveLengthOrKeyword<NonNegative, K>>
    ConsumePrimitiveLengthOrKeyword(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using Specified = css::specified::PrimitiveLengthOrKeyword<NonNegative, K>;
    auto value = MetaConsumer<K, css::specified::Length<NonNegative>>::Consume(
      tokens, state, {}, {.UnitlessZeroLength = AllowUnitlessZero(true)},
      [](auto value) -> Specified { return Specified {krys::move(value)}; });
    return value;
  }

  template Maybe<css::specified::PrimitiveLengthOrKeyword<NonNegative, keywords::Auto>>
    ConsumePrimitiveLengthOrKeyword<keywords::Auto>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<css::specified::PrimitiveLengthOrKeyword<NonNegative, keywords::None>>
    ConsumePrimitiveLengthOrKeyword<keywords::None>(TokenRange &, PropertyParserState &) noexcept;
}
