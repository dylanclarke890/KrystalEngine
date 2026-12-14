#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Masking/Specified/GeometryBox.hpp"
#include "Krystal.Web/Css/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `[ <basic-shape> || <geometry-box> ]`: at least one is set. A `border-box` beside a shape is
  /// left out, as it's the default.
  struct ClipPathShapeAndBox
  {
    Maybe<BasicShape> Shape;
    Maybe<GeometryBox> Box;

    KRYS_NODISCARD bool operator==(const ClipPathShapeAndBox &) const noexcept = default;
  };

  // <'clip-path'> = <clip-source> | [ <basic-shape> || <geometry-box> ] | none
  // <clip-source> = <url>
  // https://drafts.csswg.org/css-masking-1/#propdef-clip-path
  struct ClipPath : OneOf<keywords::None, Url, ClipPathShapeAndBox>
  {
    using ShapeAndBox = ClipPathShapeAndBox;

    using OneOf::OneOf;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const ClipPath::ShapeAndBox &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Shape;
    }
    else if constexpr (I == 1)
    {
      return value.Box;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ClipPath>
  {
    KRYS_NODISCARD Maybe<specified::ClipPath> operator()(TokenRange &, PropertyParserState &,
                                                         const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::ClipPath::ShapeAndBox> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ClipPathShapeAndBox, 2)
