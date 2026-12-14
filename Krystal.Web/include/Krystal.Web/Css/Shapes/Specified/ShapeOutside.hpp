#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  // <shape-box> = <visual-box> | margin-box
  // <visual-box> = content-box | padding-box | border-box
  // https://drafts.csswg.org/css-shapes-1/#typedef-shape-box
  using ShapeBox =
    Variant<keywords::ContentBox, keywords::PaddingBox, keywords::BorderBox, keywords::MarginBox>;

  /// @brief `[ <basic-shape> || <shape-box> ]`: at least one is set. A `margin-box` beside a shape is left
  /// out, as it's the default.
  struct ShapeOutsideShapeAndBox
  {
    Maybe<BasicShape> Shape;
    Maybe<ShapeBox> Box;

    KRYS_NODISCARD bool operator==(const ShapeOutsideShapeAndBox &) const noexcept = default;
  };

  // <'shape-outside'> = none | [ <basic-shape> || <shape-box> ] | <image>
  // https://drafts.csswg.org/css-shapes-1/#propdef-shape-outside
  struct ShapeOutside : OneOf<keywords::None, ShapeOutsideShapeAndBox, Image>
  {
    using ShapeAndBox = ShapeOutsideShapeAndBox;

    using OneOf::OneOf;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const ShapeOutside::ShapeAndBox &value) noexcept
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
  struct Parse<specified::ShapeOutside::ShapeAndBox>
  {
    KRYS_NODISCARD Maybe<specified::ShapeOutside::ShapeAndBox>
      operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::ShapeOutside::ShapeAndBox> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ShapeOutsideShapeAndBox, 2)
