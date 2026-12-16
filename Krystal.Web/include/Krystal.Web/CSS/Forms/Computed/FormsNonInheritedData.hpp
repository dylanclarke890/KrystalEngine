#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Forms/Computed/FieldSizing.hpp"
#include "Krystal.Web/CSS/Forms/Computed/InputSecurity.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Form Control Styling's properties, none of which are inherited.
  struct FormsNonInheritedData
  {
    computed::FieldSizing FieldSizing {InitialFieldSizing()};
    computed::InputSecurity InputSecurity {InitialInputSecurity()};

    KRYS_NODISCARD bool operator==(const FormsNonInheritedData &) const noexcept = default;
  };
}
