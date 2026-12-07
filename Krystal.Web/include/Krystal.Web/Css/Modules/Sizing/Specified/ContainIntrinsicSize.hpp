#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"

namespace krys::web::css::specified
{
  // <'contain-intrinsic-width'> = auto? [ none | <length [0,∞]> ]
  // https://drafts.csswg.org/css-sizing-4/#propdef-contain-intrinsic-width
  /// @brief Each of the `contain-intrinsic-*` longhands' value.
  struct ContainIntrinsicSize
  {
    Maybe<keywords::Auto> Auto;
    Variant<keywords::None, Length<NonNegative, float>> Size;

    KRYS_NODISCARD bool operator==(const ContainIntrinsicSize &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const ContainIntrinsicSize &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Auto;
    }
    else if constexpr (I == 1)
    {
      return value.Size;
    }
  }
}

namespace krys::web::css
{
  // Instantiated in ContainIntrinsicSize.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::ContainIntrinsicSize>;
}

KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ContainIntrinsicSize, 2)
