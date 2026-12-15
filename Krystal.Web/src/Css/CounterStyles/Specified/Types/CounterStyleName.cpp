#include "Krystal.Web/Css/CounterStyles/Specified/Types/CounterStyleName.hpp"
#include "Krystal.Web/Css/CounterStyles/CounterStylesParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::CounterStyleName>
    Parse<specified::CounterStyleName>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                   const NumberParsingOptions &) noexcept
  {
    auto name = parse_property::ConsumeCounterStyleName(tokens, state);
    return name ? Maybe<specified::CounterStyleName> {specified::CounterStyleName {{krys::move(*name)}}}
                : null;
  }
}
