#pragma once

#include "Krystal.Core/Numeric.hpp"

namespace krys::web
{
  /// @brief What the line boxes of a block container are sized to. It's inherited, and the engine sets it.
  enum class LineBoxSizing : uint8
  {
    /// @brief The line heights of the inline boxes, and the atomic inlines.
    Normal,
    /// @brief The bounds of the glyphs, and the atomic inlines, so that formulas don't have gaps between
    /// lines: a `<math>`'s.
    // FIXME: Use MathML Core's ink line-ascent and line-descent.
    Math,
    /// @brief The cap height of the font and the descent of the glyph: an `initial-letter`'s.
    InitialLetter,
  };

  consteval LineBoxSizing MaxEnumValue(LineBoxSizing) noexcept
  {
    return LineBoxSizing::InitialLetter;
  }
}
