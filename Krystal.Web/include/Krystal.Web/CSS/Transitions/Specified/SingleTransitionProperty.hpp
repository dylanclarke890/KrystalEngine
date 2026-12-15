#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/PropertyIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief A known property is its id; an unknown one, its identifier. `none` is the `transition`
  /// shorthand's `[ none | <single-transition-property> ]`, which the list and shorthand parsers make.
  /// @grammar <single-transition-property> = all | <custom-ident>
  /// @see https://drafts.csswg.org/css-transitions-1/#single-transition-property
  struct SingleTransitionProperty : OneOf<keywords::All, keywords::None, PropertyIdentifier, CustomIdentifier>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SingleTransitionProperty>
  {
    KRYS_NODISCARD Maybe<specified::SingleTransitionProperty>
      operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &) noexcept;
  };
}
