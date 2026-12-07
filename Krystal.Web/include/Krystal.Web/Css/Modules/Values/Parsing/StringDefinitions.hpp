#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Token.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/String.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserOptions.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/AllowedSymbols.hpp"

namespace krys::web::css
{
  struct StringConsumer
  {
    constexpr static TokenType TokenType = TokenType::String;

    KRYS_NODISCARD static Maybe<CSSOMStringAtom> Consume(TokenRange &tokens, PropertyParserState &,
                                                         const AllowedSymbols &,
                                                         PropertyParserOptions) noexcept
    {
      return CSSOMStringAtom {parse_property::ConsumeStringRaw(tokens)};
    }
  };

  template <>
  struct ConsumerDefinition<CSSOMStringAtom>
  {
    using StringToken = StringConsumer;
  };
}
