#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Ratio.hpp"

namespace krys::web::css::specified
{
  // <'aspect-ratio'> = auto || <ratio>
  // https://drafts.csswg.org/css-sizing-4/#aspect-ratio
  /// @brief At least one is set.
  struct AspectRatio
  {
    Maybe<keywords::Auto> Auto;
    Maybe<css::specified::Ratio> Ratio;

    KRYS_NODISCARD bool operator==(const AspectRatio &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const AspectRatio &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Auto;
    }
    else if constexpr (I == 1)
    {
      return value.Ratio;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::AspectRatio> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  // Instantiated in AspectRatio.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::AspectRatio>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::AspectRatio, 2)
