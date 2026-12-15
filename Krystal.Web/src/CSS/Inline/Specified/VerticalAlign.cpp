#include "Krystal.Web/CSS/Inline/Specified/VerticalAlign.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"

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
