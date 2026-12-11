#pragma once

#include "Krystal.Web/Css/Borders/Computed/LineWidth.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD constexpr LineWidth InitialOutlineWidth() noexcept
  {
    return MediumLineWidth;
  }
}
