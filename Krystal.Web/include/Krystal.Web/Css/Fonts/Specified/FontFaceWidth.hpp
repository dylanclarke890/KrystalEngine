#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Pair.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-width'> = auto | <'font-width'>{1,2}
  /// @see https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-width
  // FIXME: Add `auto`, and keywords in a range.
  /// @brief The longer ones are first, as they start with the others.
  struct FontFaceWidth
      : OneOf<keywords::Normal, keywords::UltraCondensed, keywords::ExtraCondensed, keywords::Condensed,
              keywords::SemiCondensed, keywords::SemiExpanded, keywords::Expanded, keywords::ExtraExpanded,
              keywords::UltraExpanded, SpaceSeparated<Pair<Percentage<NonNegative>>>, Percentage<NonNegative>>
  {
    using OneOf::OneOf;
  };
}
