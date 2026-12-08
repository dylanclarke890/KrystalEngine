#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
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
  struct Serialise<specified::BorderImageSlice> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  // Instantiated in BorderImageSlice.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::BorderImageSlice>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::BorderImageSlice, 2)
