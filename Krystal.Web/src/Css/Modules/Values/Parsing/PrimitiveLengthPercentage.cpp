#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveLengthPercentage.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserOptions.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLengthPercentage.hpp"

namespace krys::web::css::parse_property
{
  template <auto R>
  RefPtr<Value> ConsumePrimitiveLengthPercentage(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using Specified = css::specified::PrimitiveLengthPercentage<R>;
    auto value = MetaConsumer<css::specified::LengthPercentage<R>>::Consume(
      tokens, state, {}, {.UnitlessZeroLength = AllowUnitlessZero(true)}, [](auto value) -> RefPtr<Value>
      { return TypedValue<Specified>::Create(Specified {krys::move(value)}); });
    return value ? *value : nullptr;
  }

  template RefPtr<Value> ConsumePrimitiveLengthPercentage<All>(TokenRange &, PropertyParserState &) noexcept;
  template RefPtr<Value> ConsumePrimitiveLengthPercentage<NonNegative>(TokenRange &,
                                                                       PropertyParserState &) noexcept;
  template RefPtr<Value>
    ConsumePrimitiveLengthPercentage<NonNegativeUnzoomed>(TokenRange &, PropertyParserState &) noexcept;
}
