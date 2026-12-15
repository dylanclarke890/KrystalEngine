#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/SVG/Specified/Types/PaintOrderKeywords.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'paint-order'> = normal | [ fill || stroke || markers ]
  /// @see https://svgwg.org/svg2-draft/painting.html#PaintOrderProperty
  struct PaintOrder : OneOf<keywords::Normal, PaintOrderKeywords>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::PaintOrder>
  {
    KRYS_NODISCARD Maybe<specified::PaintOrder> operator()(TokenRange &, PropertyParserState &,
                                                           const NumberParsingOptions &) noexcept;
  };
}
