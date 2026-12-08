#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"

namespace krys::web::css::specified
{
  // <paint> = none | <color> | <url> [ none | <color> ]?
  // NOTE: `context-fill` and `context-stroke` are not implemented.
  // https://svgwg.org/svg2-draft/painting.html#SpecifyingPaint
  struct SVGPaint
  {
    /// @brief `<url> [ none | <color> ]?`: a paint server, with what to paint if it can't be used.
    struct UrlAndFallback
    {
      Url Location;
      Maybe<Variant<keywords::None, Color>> Fallback;

      KRYS_NODISCARD bool operator==(const UrlAndFallback &) const noexcept = default;
    };

    Variant<keywords::None, Color, UrlAndFallback> Value;

    KRYS_NODISCARD bool operator==(const SVGPaint &) const noexcept = default;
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

  KRYS_DEFINE_TYPE_WRAPPER_GET(SVGPaint, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::SVGPaint::UrlAndFallback> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  // Instantiated in SVGPaint.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::SVGPaint>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::SVGPaint::UrlAndFallback, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SVGPaint);
