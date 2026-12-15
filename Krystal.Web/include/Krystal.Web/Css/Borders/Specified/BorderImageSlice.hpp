#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Borders/Specified/Types/BorderImageSliceValue.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AllOf.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::specified
{
  /// @brief Also `mask-border-slice`'s value.
  /// @grammar <'border-image-slice'> = [ <number [0,∞]> | <percentage [0,∞]> ]{1,4} && fill?
  /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-image-slice
  struct BorderImageSlice
      : AllOf<SpaceSeparated<Coalescing<RectEdges<BorderImageSliceValue>>>, Maybe<keywords::Fill>>
  {
    using AllOf::AllOf;

    /// @brief The edges' slices: top, right, bottom and left.
    KRYS_NODISCARD const SpaceSeparated<Coalescing<RectEdges<BorderImageSliceValue>>> &Values() const noexcept
    {
      return Get<0>();
    }

    /// @brief Whether the middle of the image is kept.
    KRYS_NODISCARD const Maybe<keywords::Fill> &Fill() const noexcept
    {
      return Get<1>();
    }
  };
}
