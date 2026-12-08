#include "Krystal.Web/Css/Position/Specified/InsetEdge.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::InsetEdge>
    Parse<specified::InsetEdge>::operator()(TokenRange &tokens, PropertyParserState &state,
                                            const NumberParsingOptions &options) noexcept
  {
    auto allowed = options;
    allowed.AllowAnchor = true;
    allowed.AllowAnchorSize = true;
    return specified::InsetEdge::ParseAs<specified::InsetEdge> {}(tokens, state, allowed);
  }
}
