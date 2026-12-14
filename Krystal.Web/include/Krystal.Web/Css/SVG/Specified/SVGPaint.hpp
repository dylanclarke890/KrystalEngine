#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `<url> [ none | <color> ]?`: a paint server, with what to paint if it can't be used.
  struct SVGPaintUrlAndFallback
  {
    Url Location;
    Maybe<Variant<keywords::None, Color>> Fallback;

    KRYS_NODISCARD bool operator==(const SVGPaintUrlAndFallback &) const noexcept = default;
  };

  // <paint> = none | <color> | <url> [ none | <color> ]?
  // NOTE: `context-fill` and `context-stroke` are not implemented.
  // https://svgwg.org/svg2-draft/painting.html#SpecifyingPaint
  struct SVGPaint : OneOf<keywords::None, Color, SVGPaintUrlAndFallback>
  {
    using UrlAndFallback = SVGPaintUrlAndFallback;

    using OneOf::OneOf;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const SVGPaint::UrlAndFallback &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Location;
    }
    else if constexpr (I == 1)
    {
      return value.Fallback;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SVGPaint::UrlAndFallback> : ParseParts<specified::SVGPaint::UrlAndFallback>
  {
  };

  template <>
  struct Serialise<specified::SVGPaint::UrlAndFallback> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::SVGPaintUrlAndFallback, 2)
