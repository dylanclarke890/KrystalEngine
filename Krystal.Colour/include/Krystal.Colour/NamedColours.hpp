#pragma once

#include "Krystal.Colour/ColourTypes.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"

namespace krys
{
  /// @brief The colour CSS gives @p name: one of CSS Color 4's named colours, or `transparent`. Names match
  /// exactly, so lowercase them first to match as CSS does; null for any other name.
  KRYS_NODISCARD Maybe<SRGBA<uint8>> FindNamedColour(utf8_stringview name) noexcept;
}
