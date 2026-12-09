#include "Krystal.Web/Css/Values/Generic/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<DashedIdentifier> Parse<DashedIdentifier>::operator()(TokenRange &tokens, PropertyParserState &,
                                                              const NumberParsingOptions &) noexcept
  {
    auto identifier = parse_property::ConsumeDashedIdent(tokens);
    return identifier ? Maybe<DashedIdentifier> {DashedIdentifier {{CSSOMStringAtom {*identifier}}}} : null;
  }
}
