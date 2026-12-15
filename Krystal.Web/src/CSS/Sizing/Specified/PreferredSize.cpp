#include "Krystal.Web/CSS/Sizing/Specified/PreferredSize.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::PreferredSize>
    Parse<specified::PreferredSize>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                const NumberParsingOptions &options) noexcept
  {
    auto allowed = options;
    allowed.AllowAnchorSize = true;
    return specified::PreferredSize::ParseAs<specified::PreferredSize> {}(tokens, state, allowed);
  }
}
