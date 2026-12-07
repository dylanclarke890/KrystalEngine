#include "Krystal.Web/Css/Modules/Position/PositionParsing.hpp"
#include "Krystal.Web/Css/Modules/Position/Specified/InsetEdge.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserOptions.hpp"

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeInsetEdge(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::InsetEdge;
    auto edge = MetaConsumer<keywords::Auto, css::specified::LengthPercentage<AllUnzoomed>>::Consume(
      tokens, state, {},
      {.AnchorPolicy = AllowAnchor(true),
       .AnchorSizePolicy = AllowAnchorSize(true),
       .UnitlessZeroLength = AllowUnitlessZero(true)},
      [](auto value) -> RefPtr<Value>
      { return TypedValue<InsetEdge>::Create(InsetEdge {krys::move(value)}); });
    return edge ? *edge : nullptr;
  }
}
