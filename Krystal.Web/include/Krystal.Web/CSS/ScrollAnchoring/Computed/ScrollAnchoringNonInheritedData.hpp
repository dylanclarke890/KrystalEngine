#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD constexpr web::OverflowAnchor InitialOverflowAnchor() noexcept
  {
    return web::OverflowAnchor::Auto;
  }

  /// @brief The computed values of CSS Scroll Anchoring's properties, none of which are inherited.
  struct ScrollAnchoringNonInheritedData
  {
    web::OverflowAnchor OverflowAnchor {InitialOverflowAnchor()};

    KRYS_NODISCARD bool operator==(const ScrollAnchoringNonInheritedData &) const noexcept = default;
  };
}
