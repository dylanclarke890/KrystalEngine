#pragma once

#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Shapes/Specified/Types/ShapeOutsideShapeAndBox.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'shape-outside'> = none | [ <basic-shape> || <shape-box> ] | <image>
  /// @see https://drafts.csswg.org/css-shapes-1/#propdef-shape-outside
  // FIXME: <shape-box> is `<visual-box> | margin-box | half-border-box`: take `half-border-box`; and support
  // css-shapes-2's shape-inside and shape-padding.
  struct ShapeOutside : OneOf<keywords::None, ShapeOutsideShapeAndBox, Image>
  {
    using ShapeAndBox = ShapeOutsideShapeAndBox;

    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ShapeOutside::ShapeAndBox>
  {
    KRYS_NODISCARD Maybe<specified::ShapeOutside::ShapeAndBox>
      operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &) noexcept;
  };
}
