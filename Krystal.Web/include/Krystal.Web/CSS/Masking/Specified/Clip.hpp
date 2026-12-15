#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Masking/Specified/Types/ClipRect.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'clip'> = <rect()> | auto
  /// @see https://drafts.csswg.org/css-masking-1/#propdef-clip
  struct Clip : OneOf<keywords::Auto, ClipRect>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Clip>
  {
    KRYS_NODISCARD Maybe<specified::Clip> operator()(TokenRange &, PropertyParserState &,
                                                     const NumberParsingOptions &) noexcept;
  };
}
