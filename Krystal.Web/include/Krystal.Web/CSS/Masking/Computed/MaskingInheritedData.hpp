#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Masking/Computed/ClipRule.hpp"

namespace krys::web::css::computed
{
  struct MaskingInheritedData
  {
    computed::ClipRule ClipRule {InitialClipRule()};

    KRYS_NODISCARD bool operator==(const MaskingInheritedData &) const noexcept = default;
  };
}
