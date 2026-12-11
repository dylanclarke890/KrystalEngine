#pragma once

#include "Krystal.Web/Css/Borders/Computed/LineWidth.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD constexpr LineWidth InitialColumnRuleWidth() noexcept
  {
    return MediumLineWidth;
  }
}
