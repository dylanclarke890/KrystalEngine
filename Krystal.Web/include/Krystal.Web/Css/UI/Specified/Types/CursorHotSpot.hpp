#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Pair.hpp"

namespace krys::web::css::specified
{
  /// @brief `<number>{2}`: where in a cursor's image it points, in the image's pixels.
  struct CursorHotSpot : Pair<Number<>>
  {
    using Pair::Pair;

    KRYS_NODISCARD constexpr const Number<> &X() const noexcept
    {
      return First();
    }

    KRYS_NODISCARD constexpr const Number<> &Y() const noexcept
    {
      return Second();
    }
  };
}
