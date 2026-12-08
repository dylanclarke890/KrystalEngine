#include "Krystal.Web/Css/Position/PositionParsing.hpp"
#include "Krystal.Web/Css/Position/Specified/InsetEdge.hpp"
#include "Krystal.Web/Css/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserOptions.hpp"

namespace krys::web::css::parse_property
{
  Maybe<css::specified::InsetEdge> ConsumeInsetEdge(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::InsetEdge;
    auto edge = MetaConsumer<keywords::Auto, css::specified::LengthPercentage<AllUnzoomed>>::Consume(
      tokens, state, {},
      {.AnchorPolicy = AllowAnchor(true),
       .AnchorSizePolicy = AllowAnchorSize(true),
       .UnitlessZeroLength = AllowUnitlessZero(true)},
      [](auto value) -> InsetEdge { return InsetEdge {krys::move(value)}; });
    return edge;
  }
}
