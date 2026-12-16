#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Contain/Computed/Contain.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContainerName.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContainerType.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContentVisibility.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Containment's properties and the container properties, none of which
  /// are inherited.
  struct ContainNonInheritedData
  {
    computed::Contain Contain {InitialContain()};
    ContainerName ContainerNames {InitialContainerNames()};
    computed::ContainerType ContainerType {InitialContainerType()};
    computed::ContentVisibility ContentVisibility {InitialContentVisibility()};

    KRYS_NODISCARD bool operator==(const ContainNonInheritedData &) const noexcept = default;
  };
}
