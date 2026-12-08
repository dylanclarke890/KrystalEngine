#include "Krystal.Web/Css/Align/Specified/Internals/LegacyAlignment.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::LegacyAlignment>
    Parse<specified::LegacyAlignment>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                  const NumberParsingOptions &options) noexcept
  {
    auto copy = tokens;
    auto position = css::Parse<LegacyPosition>(copy, state, options);
    if (!parse_property::ConsumeIdent<ValueId::Legacy>(copy))
    {
      return null;
    }
    if (!position)
    {
      position = css::Parse<LegacyPosition>(copy, state, options);
    }
    tokens = copy;
    return specified::LegacyAlignment {.Position = position};
  }
}
