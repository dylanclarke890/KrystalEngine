#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/UnicodeBidi.hpp"

namespace krys::web::css::computed
{
  struct WritingModesNonInheritedData
  {
    computed::UnicodeBidi UnicodeBidi {InitialUnicodeBidi()};

    KRYS_NODISCARD bool operator==(const WritingModesNonInheritedData &) const noexcept = default;
  };
}
