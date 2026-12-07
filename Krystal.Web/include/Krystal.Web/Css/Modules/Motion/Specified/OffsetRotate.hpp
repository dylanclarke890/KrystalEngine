#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"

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

namespace krys::web::css
{
  // Instantiated in OffsetRotate.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::OffsetRotate>;
}

KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::OffsetRotate, 2)
