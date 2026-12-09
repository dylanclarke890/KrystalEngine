#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  // <counter-style-name> = <custom-ident>, other than `none`
  // https://drafts.csswg.org/css-counter-styles-3/#typedef-counter-style-name
  /// @brief A predefined style's name is lowercase.
  struct CounterStyleName
  {
    CustomIdentifier Identifier;

    KRYS_NODISCARD bool operator==(const CounterStyleName &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(CounterStyleName, Identifier);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::CounterStyleName>
  {
    KRYS_NODISCARD Maybe<specified::CounterStyleName> operator()(TokenRange &, PropertyParserState &,
                                                                 const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::CounterStyleName);
