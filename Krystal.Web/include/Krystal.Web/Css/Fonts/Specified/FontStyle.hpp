#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontObliqueAngle.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'font-style'> = normal | italic | oblique <angle [-90deg,90deg]>?
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-style
  struct FontStyle
  {
    Variant<keywords::Normal, keywords::Italic, keywords::Oblique, FontObliqueWithAngle> Value;

    KRYS_FORWARD_VARIANT_FUNCTIONS(FontStyle, Value)

    KRYS_NODISCARD bool operator==(const FontStyle &) const noexcept = default;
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

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::specified::FontStyle)
