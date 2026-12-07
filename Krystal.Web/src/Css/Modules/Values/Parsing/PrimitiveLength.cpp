#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveLength.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserOptions.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLength.hpp"

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumePrimitiveLength(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using Specified = css::specified::PrimitiveLength<>;
    auto value = MetaConsumer<Specified>::Consume(
      tokens, state, {}, {.UnitlessZeroLength = AllowUnitlessZero(true)}, [](auto value) -> RefPtr<Value>
      { return TypedValue<Specified>::Create(Specified {krys::move(value)}); });
    return value ? *value : nullptr;
  }

  template <typename K>
  RefPtr<Value> ConsumePrimitiveLengthOrKeyword(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using Specified = css::specified::PrimitiveLengthOrKeyword<NonNegative, K>;
    auto value = MetaConsumer<K, css::specified::Length<NonNegative>>::Consume(
      tokens, state, {}, {.UnitlessZeroLength = AllowUnitlessZero(true)}, [](auto value) -> RefPtr<Value>
      { return TypedValue<Specified>::Create(Specified {krys::move(value)}); });
    return value ? *value : nullptr;
  }

  template RefPtr<Value> ConsumePrimitiveLengthOrKeyword<keywords::Auto>(TokenRange &,
                                                                         PropertyParserState &) noexcept;
  template RefPtr<Value> ConsumePrimitiveLengthOrKeyword<keywords::None>(TokenRange &,
                                                                         PropertyParserState &) noexcept;
}
