#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Specified/MaximumSize.hpp"
#include "Krystal.Web/Css/Modules/Sizing/Specified/PreferredSize.hpp"

namespace krys::web::css::specified
{
  struct AspectRatio;
  struct ContainIntrinsicSize;
}

namespace krys::web::css
{
  struct PropertyParserState;
  class TokenRange;
  class Value;

  namespace parse_property
  {
    /// @brief The preferred and minimum sizes, with anchor-size() in their calculations.
    // https://drafts.csswg.org/css-sizing-3/#preferred-size-properties
    KRYS_NODISCARD Maybe<css::specified::PreferredSize>
      ConsumePreferredSize(TokenRange &tokens, PropertyParserState &state) noexcept;

    /// @brief The maximum sizes, with anchor-size() in their calculations.
    // https://drafts.csswg.org/css-sizing-3/#max-size-properties
    KRYS_NODISCARD Maybe<css::specified::MaximumSize> ConsumeMaximumSize(TokenRange &tokens,
                                                                         PropertyParserState &state) noexcept;

    // <'aspect-ratio'> = auto || <ratio>
    // https://drafts.csswg.org/css-sizing-4/#aspect-ratio
    KRYS_NODISCARD Maybe<css::specified::AspectRatio> ConsumeAspectRatio(TokenRange &tokens,
                                                                         PropertyParserState &state) noexcept;

    // <'contain-intrinsic-width'> = auto? [ none | <length [0,∞]> ]
    // https://drafts.csswg.org/css-sizing-4/#propdef-contain-intrinsic-width
    /// @brief Each of the `contain-intrinsic-*` longhands.
    KRYS_NODISCARD Maybe<css::specified::ContainIntrinsicSize>
      ConsumeContainIntrinsicSize(TokenRange &tokens, PropertyParserState &state) noexcept;
  }
}
