#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Color/Specified/Color.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/CSS/Values/Specified/Url.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief A paint server, with what to paint if it can't be used.
  /// @grammar <url> [ none | <color> ]?
  /// @see https://svgwg.org/svg2-draft/painting.html#SpecifyingPaint
  struct SVGPaintUrlAndFallback : Sequence<Url, Maybe<Variant<keywords::None, Color>>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const Url &Location() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<Variant<keywords::None, Color>> &Fallback() const noexcept
    {
      return Get<1>();
    }
  };
}
