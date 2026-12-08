#include "Krystal.Web/Css/Position/PositionParsing.hpp"
#include "Krystal.Web/Css/Position/Specified/InsetEdge.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsingOptions.hpp"
#include "Krystal.Web/Css/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css::parse_property
{
  Maybe<css::specified::InsetEdge> ConsumeInsetEdge(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeSpecified<css::specified::InsetEdge>(tokens, state,
                                                       {.AllowAnchor = true, .AllowAnchorSize = true});
  }
}
