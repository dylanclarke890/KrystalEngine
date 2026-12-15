#include "Krystal.Web/CSS/Box/Specified/MarginEdge.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::MarginEdge>
    Parse<specified::MarginEdge>::operator()(TokenRange &tokens, PropertyParserState &state,
                                             const NumberParsingOptions &options) noexcept
  {
    auto allowed = options;
    allowed.AllowAnchorSize = true;
    return specified::MarginEdge::ParseAs<specified::MarginEdge> {}(tokens, state, allowed);
  }
}
