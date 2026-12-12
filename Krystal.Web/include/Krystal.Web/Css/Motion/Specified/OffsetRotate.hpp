#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseAnyOrder.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'offset-rotate'> = [ auto | reverse ] || <angle>
  // https://drafts.csswg.org/motion-1/#propdef-offset-rotate
  /// @brief At least one is set.
  struct OffsetRotate
  {
    Maybe<Variant<keywords::Auto, keywords::Reverse>> Modifier;
    Maybe<Angle<>> Angle;

    /// @brief Whether this is the initial value, `auto` (with no angle or a zero one).
    KRYS_NODISCARD bool IsInitial() const noexcept
    {
      return Modifier && HoldsAlternative<keywords::Auto>(*Modifier) && (!Angle || Angle->IsKnownZero());
    }

    KRYS_NODISCARD bool operator==(const OffsetRotate &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const OffsetRotate &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Modifier;
    }
    else if constexpr (I == 1)
    {
      return value.Angle;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::OffsetRotate> : ParseAnyOrder<specified::OffsetRotate>
  {
  };

  template <>
  struct Serialise<specified::OffsetRotate> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::OffsetRotate, 2)
