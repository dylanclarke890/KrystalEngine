#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  struct PropertyParserState;
  struct ShorthandResult;

  class PropertyShorthand;
  class TokenRange;

  namespace parse_property
  {
    /// @brief Parses the legacy `glyph-orientation-vertical` shorthand into `text-orientation`.
    /// @grammar <'glyph-orientation-vertical'> = auto | 0deg | 90deg | 0 | 90
    /// @see https://drafts.csswg.org/css-writing-modes-3/#glyph-orientation
    KRYS_NODISCARD bool ConsumeGlyphOrientationVerticalShorthand(TokenRange &tokens,
                                                                 PropertyParserState &state,
                                                                 const PropertyShorthand &shorthand,
                                                                 ShorthandResult &result) noexcept;
  }
}
