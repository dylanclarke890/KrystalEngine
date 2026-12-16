#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Paint/BlendMode.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/Isolation.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD constexpr krys::BlendMode InitialBlendMode() noexcept
  {
    return krys::BlendMode::Normal;
  }

  /// @brief The computed values of Compositing and Blending's properties on a box, none of which are
  /// inherited.
  struct CompositingNonInheritedData
  {
    krys::BlendMode EffectiveBlendMode {InitialBlendMode()};
    computed::Isolation Isolation {InitialIsolation()};

    KRYS_NODISCARD bool operator==(const CompositingNonInheritedData &) const noexcept = default;
  };
}
