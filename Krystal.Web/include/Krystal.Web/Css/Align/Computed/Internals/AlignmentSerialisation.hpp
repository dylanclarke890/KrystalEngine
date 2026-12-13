#pragma once

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Align/Computed/Types/BaselinePreference.hpp"
#include "Krystal.Web/Css/Align/Computed/Types/OverflowPosition.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

// What the computed alignment types share in their traits::Serialise.
namespace krys::web::css::computed::detail
{
  template <KeywordEnum TPosition>
  void SerialisePositioned(StringBuilder &builder, TPosition position,
                           Maybe<OverflowPosition> overflow) noexcept
  {
    if (overflow)
    {
      css::Serialise(builder, *overflow);
      builder.Append(u8' ');
    }
    css::Serialise(builder, position);
  }

  /// @brief `first baseline` serialises as `baseline`, its shortest form.
  inline void SerialiseBaseline(StringBuilder &builder, BaselinePreference preference) noexcept
  {
    if (preference == BaselinePreference::Last)
    {
      builder.Append(u8"last ");
    }
    builder.Append(u8"baseline");
  }
}
