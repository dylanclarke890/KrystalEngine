#pragma once

#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontStyle.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-style'> = auto | normal | italic | oblique [ <angle [-90deg,90deg]>{1,2} ]?
  /// @see https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-style
  // FIXME: Add `auto`, `left` and `right`.
  /// @brief The longer ones are first, as they start with the others.
  struct FontFaceStyle
      : OneOf<keywords::Normal, keywords::Italic,
              SpaceSeparated<AggregateTuple<keywords::Oblique, FontObliqueAngle, FontObliqueAngle>>,
              FontObliqueWithAngle, keywords::Oblique>
  {
    using OneOf::OneOf;
  };
}
