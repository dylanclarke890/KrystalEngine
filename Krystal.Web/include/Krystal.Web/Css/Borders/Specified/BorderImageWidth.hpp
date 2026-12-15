#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Borders/Specified/Types/BorderImageWidthValue.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::specified
{
  /// @brief Also `mask-border-width`'s value.
  /// @grammar <'border-image-width'> = [ <length-percentage [0,∞]> | <number [0,∞]> | auto ]{1,4}
  /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-image-width
  struct BorderImageWidth
  {
    SpaceSeparated<Coalescing<RectEdges<BorderImageWidthValue>>> Values;

    KRYS_NODISCARD bool operator==(const BorderImageWidth &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  /// @brief As its values.
  template <>
  struct Shape<specified::BorderImageWidth> : TupleShape<&specified::BorderImageWidth::Values>
  {
  };

  template <>
  struct Parse<specified::BorderImageWidth>
  {
    KRYS_NODISCARD Maybe<specified::BorderImageWidth> operator()(TokenRange &, PropertyParserState &,
                                                                 const NumberParsingOptions &) noexcept;
  };
}
