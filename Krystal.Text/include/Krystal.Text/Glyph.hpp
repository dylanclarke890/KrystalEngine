#pragma once

#include "Krystal.Core/Numeric.hpp"

namespace krys::text
{
  /// @brief The index of a glyph in a font face. OpenType faces have at most 65,535 glyphs, so 0 (`.notdef`,
  /// which FreeType also returns for characters a face lacks) and every real glyph fit.
  using Glyph = uint16;
}
