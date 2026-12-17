#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContentVisibility.hpp"

namespace krys::web::css::used
{
  struct ContainInheritedData
  {
    computed::ContentVisibility ContentVisibility {computed::ContentVisibility::Visible};

    KRYS_NODISCARD bool operator==(const ContainInheritedData &) const noexcept = default;
  };
}
