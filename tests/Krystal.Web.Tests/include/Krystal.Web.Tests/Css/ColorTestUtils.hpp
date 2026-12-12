#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"

namespace krys::web::css::tests
{
  /// @brief The colour named by the keyword @p id.
  KRYS_NODISCARD inline css::specified::Color ColorKeyword(KeywordId id)
  {
    return css::specified::Color {css::specified::KeywordColor {id}};
  }

  /// @brief @p color as 8-bit sRGB, converting out-of-line colours.
  KRYS_NODISCARD inline SRGBA<uint8> Bytes(const Colour &color)
  {
    return color.ToColourTypeLossy<SRGBA<uint8>>();
  }
}
