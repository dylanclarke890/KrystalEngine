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

  struct CompositingNonInheritedData
  {
    krys::BlendMode EffectiveBlendMode {InitialBlendMode()};
    computed::Isolation Isolation {InitialIsolation()};

    KRYS_NODISCARD bool operator==(const CompositingNonInheritedData &) const noexcept = default;
  };
}
