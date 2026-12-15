#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Masking/Specified/Types/GeometryBox.hpp"
#include "Krystal.Web/Css/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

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
}

namespace krys::web::css::traits
{
  /// @brief `[ <basic-shape> || <geometry-box> ]`, without a `border-box` beside a shape.
  template <>
  struct Parse<specified::ClipPathShapeAndBox>
  {
    KRYS_NODISCARD Maybe<specified::ClipPathShapeAndBox> operator()(TokenRange &, PropertyParserState &,
                                                                    const NumberParsingOptions &) noexcept;
  };
}
