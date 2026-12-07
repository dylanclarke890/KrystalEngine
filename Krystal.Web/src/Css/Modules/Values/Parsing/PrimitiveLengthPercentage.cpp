#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveLengthPercentage.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserOptions.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLengthPercentage.hpp"

namespace krys::web::css::parse_property
{
  template <auto R>
  Maybe<css::specified::PrimitiveLengthPercentage<R>>
    ConsumePrimitiveLengthPercentage(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using Specified = css::specified::PrimitiveLengthPercentage<R>;
    auto value = MetaConsumer<css::specified::LengthPercentage<R>>::Consume(
      tokens, state, {}, {.UnitlessZeroLength = AllowUnitlessZero(true)},
      [](auto value) -> Specified { return Specified {krys::move(value)}; });
    return value;
  }

  template Maybe<css::specified::PrimitiveLengthPercentage<All>>
    ConsumePrimitiveLengthPercentage<All>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<css::specified::PrimitiveLengthPercentage<NonNegative>>
    ConsumePrimitiveLengthPercentage<NonNegative>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<css::specified::PrimitiveLengthPercentage<NonNegativeUnzoomed>>
    ConsumePrimitiveLengthPercentage<NonNegativeUnzoomed>(TokenRange &, PropertyParserState &) noexcept;

  template <auto R>
  Maybe<css::specified::PrimitiveLengthPercentageOrAuto<R>>
    ConsumePrimitiveLengthPercentageOrAuto(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using Specified = css::specified::PrimitiveLengthPercentageOrAuto<R>;
    auto value = MetaConsumer<keywords::Auto, css::specified::LengthPercentage<R>>::Consume(
      tokens, state, {}, {.UnitlessZeroLength = AllowUnitlessZero(true)},
      [](auto value) -> Specified { return Specified {krys::move(value)}; });
    return value;
  }

  template Maybe<css::specified::PrimitiveLengthPercentageOrAuto<AllUnzoomed>>
    ConsumePrimitiveLengthPercentageOrAuto<AllUnzoomed>(TokenRange &, PropertyParserState &) noexcept;
  template Maybe<css::specified::PrimitiveLengthPercentageOrAuto<NonNegative>>
    ConsumePrimitiveLengthPercentageOrAuto<NonNegative>(TokenRange &, PropertyParserState &) noexcept;
}
