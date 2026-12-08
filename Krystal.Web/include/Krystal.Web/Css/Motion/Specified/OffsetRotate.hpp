#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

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
  struct Serialise<specified::OffsetRotate> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  // Instantiated in OffsetRotate.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::OffsetRotate>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::OffsetRotate, 2)
