#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Box/Specified/Types/LayoutBox.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `[ <basic-shape> || <shape-box> ]`, where `<shape-box>` is a `<layout-box>`: at least one is set.
  /// A `margin-box` beside a shape is left out, as it's the default.
  struct ShapeOutsideShapeAndBox : AnyOf<BasicShape, LayoutBox>
  {
    using AnyOf::AnyOf;

    KRYS_NODISCARD const Maybe<BasicShape> &Shape() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<LayoutBox> &Box() const noexcept
    {
      return Get<1>();
    }
  };

  // <'shape-outside'> = none | [ <basic-shape> || <shape-box> ] | <image>
  // https://drafts.csswg.org/css-shapes-1/#propdef-shape-outside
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
