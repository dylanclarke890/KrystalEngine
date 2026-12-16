#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollTypes.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD constexpr web::OverscrollBehavior InitialOverscrollBehaviorX() noexcept
  {
    return web::OverscrollBehavior::Auto;
  }

  KRYS_NODISCARD constexpr web::OverscrollBehavior InitialOverscrollBehaviorY() noexcept
  {
    return web::OverscrollBehavior::Auto;
  }

  /// @brief The computed values of CSS Overscroll Behavior's properties, none of which are inherited.
  struct OverscrollNonInheritedData
  {
    web::OverscrollBehavior OverscrollBehaviorX {InitialOverscrollBehaviorX()};
    web::OverscrollBehavior OverscrollBehaviorY {InitialOverscrollBehaviorY()};

    KRYS_NODISCARD bool operator==(const OverscrollNonInheritedData &) const noexcept = default;
  };
}
