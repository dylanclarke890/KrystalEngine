#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Masking/Specified/GeometryBox.hpp"
#include "Krystal.Web/Css/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `[ <basic-shape> || <geometry-box> ]`: at least one is set. A `border-box` beside a shape is
  /// left out, as it's the default.
  struct ClipPathShapeAndBox : AnyOf<BasicShape, GeometryBox>
  {
    using AnyOf::AnyOf;

    KRYS_NODISCARD const Maybe<BasicShape> &Shape() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<GeometryBox> &Box() const noexcept
    {
      return Get<1>();
    }
  };

  // <'clip-path'> = <clip-source> | [ <basic-shape> || <geometry-box> ] | none
  // <clip-source> = <url>
  // https://drafts.csswg.org/css-masking-1/#propdef-clip-path
  struct ClipPath : OneOf<keywords::None, Url, ClipPathShapeAndBox>
  {
    using ShapeAndBox = ClipPathShapeAndBox;

    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  /// @brief `[ <basic-shape> || <geometry-box> ]`, without a `border-box` beside a shape.
  template <>
  struct Parse<specified::ClipPath::ShapeAndBox>
  {
    KRYS_NODISCARD Maybe<specified::ClipPath::ShapeAndBox> operator()(TokenRange &, PropertyParserState &,
                                                                      const NumberParsingOptions &) noexcept;
  };
}
