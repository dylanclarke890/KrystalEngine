#pragma once

#include "Krystal.Web/Css/Modules/Color/Specified/Color.hpp"

namespace krys::web::css::tests
{
  /// @brief The colour named by the keyword @p id.
  KRYS_NODISCARD inline css::specified::Color ColorKeyword(ValueId id)
  {
    return css::specified::Color {css::specified::KeywordColor {id}};
  }
}
