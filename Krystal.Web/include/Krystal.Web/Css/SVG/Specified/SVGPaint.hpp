#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `<url> [ none | <color> ]?`: a paint server, with what to paint if it can't be used.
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

  // <paint> = none | <color> | <url> [ none | <color> ]?
  // NOTE: `context-fill` and `context-stroke` are not implemented.
  // https://svgwg.org/svg2-draft/painting.html#SpecifyingPaint
  struct SVGPaint : OneOf<keywords::None, Color, SVGPaintUrlAndFallback>
  {
    using UrlAndFallback = SVGPaintUrlAndFallback;

    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SVGPaint::UrlAndFallback> : ParseParts<specified::SVGPaint::UrlAndFallback>
  {
  };
}
