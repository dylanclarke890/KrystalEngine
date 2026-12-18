#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/Isolation.hpp"
#include "Krystal.Web/CSS/Compositing/Computed/MixBlendMode.hpp"

namespace krys::web::css::computed
{
  struct CompositingNonInheritedData
  {
    computed::MixBlendMode MixBlendMode {InitialMixBlendMode()};
    computed::Isolation Isolation {InitialIsolation()};

    KRYS_NODISCARD bool operator==(const CompositingNonInheritedData &) const noexcept = default;
  };
}
