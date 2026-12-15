#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `pan-x || pan-y || pinch-zoom`; `pinch-zoom` is the Compatibility Standard's.
  /// @see https://w3c.github.io/pointerevents/#the-touch-action-css-property
  /// @see https://compat.spec.whatwg.org/#touch-action
  struct TouchActionKeywords : AnyOf<keywords::PanX, keywords::PanY, keywords::PinchZoom>
  {
    using AnyOf::AnyOf;
  };
}
