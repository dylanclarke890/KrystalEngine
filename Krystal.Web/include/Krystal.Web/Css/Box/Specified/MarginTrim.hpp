#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Box/Specified/Types/MarginTrimAxes.hpp"
#include "Krystal.Web/Css/Box/Specified/Types/MarginTrimSides.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'margin-trim'> = none | [ block || inline ] | [ block-start || inline-start || block-end || inline-end ]
  /// @see https://drafts.csswg.org/css-box-4/#propdef-margin-trim
  struct MarginTrim : OneOf<keywords::None, MarginTrimAxes, MarginTrimSides>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  /// @brief As `OneOf`'s, with sides that make up whole axes held as the axes: `block-start block-end` is
  /// `block`, so it serialises as the shorter form.
  template <>
  struct Parse<specified::MarginTrim>
  {
    KRYS_NODISCARD Maybe<specified::MarginTrim> operator()(TokenRange &, PropertyParserState &,
                                                           const NumberParsingOptions &) noexcept;
  };
}
