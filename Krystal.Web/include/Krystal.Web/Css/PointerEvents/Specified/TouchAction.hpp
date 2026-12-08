#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css::specified
{
  /// @brief `pan-x || pan-y || pinch-zoom`.
  struct TouchActionKeywords
  {
    Maybe<keywords::PanX> PanX;
    Maybe<keywords::PanY> PanY;
    Maybe<keywords::PinchZoom> PinchZoom;

    KRYS_NODISCARD bool operator==(const TouchActionKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const TouchActionKeywords &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.PanX;
    }
    else if constexpr (I == 1)
    {
      return value.PanY;
    }
    else if constexpr (I == 2)
    {
      return value.PinchZoom;
    }
  }

  // <'touch-action'> = auto | none | [ pan-x || pan-y || pinch-zoom ] | manipulation
  // https://w3c.github.io/pointerevents/#the-touch-action-css-property
  struct TouchAction
  {
    Variant<keywords::Auto, keywords::None, keywords::Manipulation, TouchActionKeywords> Value;

    KRYS_NODISCARD bool operator==(const TouchAction &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(TouchAction, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::TouchActionKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  // Instantiated in TouchAction.cpp.
  extern template struct SpecifiedType<specified::TouchAction>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::TouchActionKeywords, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::TouchAction);
