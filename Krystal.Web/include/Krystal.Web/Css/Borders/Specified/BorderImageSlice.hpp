#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::specified
{
  // <border-image-slice-value> = <number [0,∞]> | <percentage [0,∞]>
  using BorderImageSliceValue = Variant<Number<NonNegative>, Percentage<NonNegative>>;

  // <'border-image-slice'> = [<number [0,∞]> | <percentage [0,∞]>]{1,4} && fill?
  // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-slice
  /// @brief Also `mask-border-slice`'s value.
  struct BorderImageSlice
  {
    SpaceSeparated<Coalescing<RectEdges<BorderImageSliceValue>>> Values;
    Maybe<keywords::Fill> Fill;

    KRYS_NODISCARD bool operator==(const BorderImageSlice &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const BorderImageSlice &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Values;
    }
    else if constexpr (I == 1)
    {
      return value.Fill;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::BorderImageSlice>
  {
    KRYS_NODISCARD Maybe<specified::BorderImageSlice> operator()(TokenRange &, PropertyParserState &,
                                                                 const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::BorderImageSlice> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::BorderImageSlice, 2)
