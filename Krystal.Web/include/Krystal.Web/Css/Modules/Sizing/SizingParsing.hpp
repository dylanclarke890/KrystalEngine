#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"

namespace krys::web::css
{
  struct PropertyParserState;
  class TokenRange;
  class Value;

  namespace parse_property
  {
    // <'aspect-ratio'> = auto || <ratio>
    // https://drafts.csswg.org/css-sizing-4/#aspect-ratio
    KRYS_NODISCARD RefPtr<Value> ConsumeAspectRatio(TokenRange &tokens, PropertyParserState &state) noexcept;

    // <'contain-intrinsic-width'> = auto? [ none | <length [0,∞]> ]
    // https://drafts.csswg.org/css-sizing-4/#propdef-contain-intrinsic-width
    /// @brief Each of the `contain-intrinsic-*` longhands.
    KRYS_NODISCARD RefPtr<Value> ConsumeContainIntrinsicSize(TokenRange &tokens,
                                                             PropertyParserState &state) noexcept;
  }
}
