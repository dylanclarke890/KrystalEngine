#include "Krystal.Web/Css/Align/Specified/Internals/BaselinePosition.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::BaselinePosition>
    Parse<specified::BaselinePosition>::operator()(TokenRange &tokens, PropertyParserState &,
                                                   const NumberParsingOptions &) noexcept
  {
    auto copy = tokens;
    specified::BaselinePosition position;
    if (parse_property::ConsumeIdent<ValueId::Last>(copy))
    {
      position.Last = keywords::Last {};
    }
    else
    {
      (void)parse_property::ConsumeIdent<ValueId::First>(copy);
    }
    if (!parse_property::ConsumeIdent<ValueId::Baseline>(copy))
    {
      return null;
    }
    tokens = copy;
    return position;
  }
}
