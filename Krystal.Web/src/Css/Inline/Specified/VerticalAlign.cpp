#include "Krystal.Web/Css/Inline/Specified/VerticalAlign.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::VerticalAlign>
    Parse<specified::VerticalAlign>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                const NumberParsingOptions &options) noexcept
  {
    if (tokens.Peek().KeywordId() == KeywordId::InternalBaselineMiddle
        && !IsUASheetBehavior(state.Context.Mode))
    {
      return null;
    }
    return specified::VerticalAlign::ParseAs<specified::VerticalAlign> {}(tokens, state, options);
  }
}
