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

  struct OverscrollNonInheritedData
  {
    web::OverscrollBehavior OverscrollBehaviorX {InitialOverscrollBehaviorX()};
    web::OverscrollBehavior OverscrollBehaviorY {InitialOverscrollBehaviorY()};

    KRYS_NODISCARD bool operator==(const OverscrollNonInheritedData &) const noexcept = default;
  };
}
