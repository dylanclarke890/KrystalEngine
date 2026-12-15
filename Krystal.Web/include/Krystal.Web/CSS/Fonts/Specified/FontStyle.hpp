#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/FontObliqueAngle.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/FontObliqueWithAngle.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-style'> = normal | italic | oblique <angle [-90deg,90deg]>?
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-style
  // FIXME: Take `left` and `right`.
  struct FontStyle : OneOf<keywords::Normal, keywords::Italic, keywords::Oblique, FontObliqueWithAngle>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::FontStyle>
  {
    KRYS_NODISCARD Maybe<specified::FontStyle> operator()(TokenRange &, PropertyParserState &,
                                                          const NumberParsingOptions &) noexcept;
  };
}
