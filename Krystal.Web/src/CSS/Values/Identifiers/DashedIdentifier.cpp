#include "Krystal.Web/CSS/Values/Identifiers/DashedIdentifier.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"

namespace krys::web::css::traits
{
  Maybe<DashedIdentifier> Parse<DashedIdentifier>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                              const NumberParsingOptions &options) noexcept
  {
    if (tokens.Peek().Type() != TokenType::Ident || !tokens.Peek().IdentCodePoints().starts_with(u8"--"))
    {
      return null;
    }
    auto identifier = css::Parse<CustomIdentifier>(tokens, state, options);
    return identifier ? Maybe<DashedIdentifier> {DashedIdentifier {krys::move(*identifier)}} : null;
  }
}
