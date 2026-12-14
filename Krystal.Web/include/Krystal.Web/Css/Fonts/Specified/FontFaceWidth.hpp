#pragma once

#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // <'font-width'> = auto | <'font-width'>{1,2}
  // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-width
  // FIXME: Add `auto`, and keywords in a range.
  /// @brief The longer ones are first, as they start with the others.
  struct FontFaceWidth : OneOf<keywords::Normal, keywords::UltraCondensed, keywords::ExtraCondensed,
                               keywords::Condensed, keywords::SemiCondensed, keywords::SemiExpanded,
                               keywords::Expanded, keywords::ExtraExpanded, keywords::UltraExpanded,
                               SpaceSeparated<Array<Percentage<NonNegative>, 2>>, Percentage<NonNegative>>
  {
    using OneOf::OneOf;
  };
}
