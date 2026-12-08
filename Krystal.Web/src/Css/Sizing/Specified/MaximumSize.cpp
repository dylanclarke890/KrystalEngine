#include "Krystal.Web/Css/Sizing/Specified/MaximumSize.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::MaximumSize>
    Parse<specified::MaximumSize>::operator()(TokenRange &tokens, PropertyParserState &state,
                                              const NumberParsingOptions &options) noexcept
  {
    auto allowed = options;
    allowed.AllowAnchorSize = true;
    return specified::MaximumSize::ParseAs<specified::MaximumSize> {}(tokens, state, allowed);
  }
}
