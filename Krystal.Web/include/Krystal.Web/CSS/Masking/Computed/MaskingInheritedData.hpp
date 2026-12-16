#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Paint/WindRule.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD constexpr WindRule InitialClipRule() noexcept
  {
    return WindRule::NonZero;
  }

  /// @brief The computed values of CSS Masking's inherited properties.
  struct MaskingInheritedData
  {
    WindRule ClipRule {InitialClipRule()};

    KRYS_NODISCARD bool operator==(const MaskingInheritedData &) const noexcept = default;
  };
}
