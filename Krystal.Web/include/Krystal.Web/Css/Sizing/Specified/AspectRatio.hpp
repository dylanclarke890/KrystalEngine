#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseAnyOrder.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Ratio.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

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
  struct Parse<specified::AspectRatio> : ParseAnyOrder<specified::AspectRatio>
  {
  };

  template <>
  struct Serialise<specified::AspectRatio> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::AspectRatio, 2)
