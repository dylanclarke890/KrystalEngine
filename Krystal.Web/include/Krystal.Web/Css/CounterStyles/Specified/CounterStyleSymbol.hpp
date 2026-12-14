#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  // <symbol> = <string> | <image> | <custom-ident>
  // https://drafts.csswg.org/css-counter-styles-3/#typedef-symbol
  struct CounterStyleSymbol : OneOf<CSSOMStringAtom, Image, CustomIdentifier>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::CounterStyleSymbol>
  {
    KRYS_NODISCARD Maybe<specified::CounterStyleSymbol> operator()(TokenRange &, PropertyParserState &,
                                                                   const NumberParsingOptions &) noexcept;
  };
}
