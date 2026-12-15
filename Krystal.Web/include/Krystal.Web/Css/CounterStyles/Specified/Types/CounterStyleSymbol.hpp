#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Generic/Indirect.hpp"
#include "Krystal.Web/Css/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief An image is held on the heap: it would make every symbol many times bigger, and is rare.
  /// @grammar <symbol> = <string> | <image> | <custom-ident>
  /// @see https://drafts.csswg.org/css-counter-styles-3/#typedef-symbol
  // FIXME: Take any <image>; this takes only url() and generated images.
  struct CounterStyleSymbol : OneOf<CSSOMStringAtom, Indirect<Image>, CustomIdentifier>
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
