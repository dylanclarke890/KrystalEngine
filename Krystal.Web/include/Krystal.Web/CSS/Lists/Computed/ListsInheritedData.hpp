#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrNone.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStylePosition.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD inline ImageOrNone InitialListStyleImage() noexcept
  {
    return keywords::None {};
  }

  /// @brief The computed values of CSS Lists' inherited properties.
  struct ListsInheritedData
  {
    ImageOrNone ListStyleImage {InitialListStyleImage()};
    computed::ListStylePosition ListStylePosition {InitialListStylePosition()};
    computed::ListStyleType ListStyleType {InitialListStyleType()};

    KRYS_NODISCARD bool operator==(const ListsInheritedData &) const noexcept = default;
  };
}
