#pragma once

#include "Krystal.Web/Css/Modules/Values/Specified/Position.hpp"

namespace krys::web::css::tests
{
  /// @brief The position at @p x and @p y.
  KRYS_NODISCARD inline css::specified::Position PositionAt(css::specified::TwoComponentPositionHorizontal x,
                                                            css::specified::TwoComponentPositionVertical y)
  {
    return css::specified::Position {
      css::specified::TwoComponentPositionHorizontalVertical {krys::move(x), krys::move(y)}};
  }

  /// @brief The centre position (`center center`).
  KRYS_NODISCARD inline css::specified::Position CentrePosition()
  {
    return PositionAt({keywords::Center {}}, {keywords::Center {}});
  }
}
