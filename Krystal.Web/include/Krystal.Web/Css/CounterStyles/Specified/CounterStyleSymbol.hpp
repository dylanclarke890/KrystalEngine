#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <symbol> = <string> | <image> | <custom-ident>
  // https://drafts.csswg.org/css-counter-styles-3/#typedef-symbol
  struct CounterStyleSymbol
  {
    Variant<CSSOMStringAtom, Image, CustomIdentifier> Value;

    KRYS_FORWARD_VARIANT_FUNCTIONS(CounterStyleSymbol, Value)

    KRYS_NODISCARD bool operator==(const CounterStyleSymbol &) const noexcept = default;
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

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::specified::CounterStyleSymbol)
