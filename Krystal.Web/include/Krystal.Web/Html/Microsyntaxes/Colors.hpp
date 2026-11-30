#pragma once

#include "Krystal.Core/Colour/ColourTypes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"

namespace krys::web::html
{
  /// @see https://html.spec.whatwg.org/multipage/common-microsyntaxes.html#colours
  class Colors
  {
  public:
    /// @brief The colour a presentational attribute (`bgcolor`, `color`, `text`, ...) specifies, if any.
    /// @see https://html.spec.whatwg.org/multipage/common-microsyntaxes.html#rules-for-parsing-a-legacy-colour-value
    KRYS_NODISCARD static Maybe<SRGBA<uint8>> ParseLegacyColorValue(DOMStringView string) noexcept;
  };
}
