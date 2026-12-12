#include "Krystal.Web/Css/Align/Specified/Types/LegacyAlignment.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::LegacyAlignment>
    Parse<specified::LegacyAlignment>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                  const NumberParsingOptions &options) noexcept
  {
    // legacy && [ left | right | center ]: both, in either order.
    auto copy = tokens;
    auto position = css::Parse<specified::LegacyPosition>(copy, state, options);
    if (!parse_property::ConsumeIdent<KeywordId::Legacy>(copy))
    {
      return null;
    }
    if (!position)
    {
      position = css::Parse<specified::LegacyPosition>(copy, state, options);
      if (!position)
      {
        return null;
      }
    }
    tokens = copy;
    return specified::LegacyAlignment {.Position = *position};
  }
}
