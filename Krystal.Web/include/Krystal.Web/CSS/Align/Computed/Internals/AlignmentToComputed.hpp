#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Align/Computed/Types/BaselinePreference.hpp"
#include "Krystal.Web/CSS/Align/Computed/Types/OverflowPosition.hpp"
#include "Krystal.Web/CSS/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/CSS/Align/Specified/Types/OverflowPosition.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

// What the computed alignment types share in their traits::ToComputed.
namespace krys::web::css::computed::detail
{
  KRYS_NODISCARD inline Maybe<OverflowPosition>
    ComputedOverflow(const Maybe<specified::OverflowPosition> &overflow) noexcept
  {
    if (!overflow)
    {
      return null;
    }
    return css::ToComputed<OverflowPosition>(*overflow);
  }

  /// @brief The @p T for a specified `<overflow-position>? <position>`. `flex-start` and `flex-end` compute
  /// to `flow-start` and `flow-end` through the keyword table of @p T's `Position`.
  template <typename T, typename TPositional>
  KRYS_NODISCARD T ComputedPositioned(const TPositional &value) noexcept
  {
    return T {css::ToComputed<typename T::Position>(value.Position()), ComputedOverflow(value.Overflow())};
  }

  KRYS_NODISCARD inline BaselinePreference
    ComputedBaselinePreference(const specified::BaselinePosition &value) noexcept
  {
    if (!value.Preference())
    {
      return BaselinePreference::First;
    }
    return css::ToComputed<BaselinePreference>(*value.Preference());
  }
}
