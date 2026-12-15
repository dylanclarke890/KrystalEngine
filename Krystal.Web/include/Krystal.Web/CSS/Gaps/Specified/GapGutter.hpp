#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'row-gap'> = normal | <length-percentage [0,∞]> | <line-width>
  /// @see https://drafts.csswg.org/css-gaps-1/#propdef-row-gap
  // FIXME: No <line-width> (thin, medium and thick).
  // FIXME: Support css-gaps-1's gap decorations: column-rule-color, -style and -width as lists with
  // repeat(), and the column-rule shorthand as <gap-rule-list> | <gap-auto-rule-list>; the row-rule-*
  // and rule-* properties and the row-rule and rule shorthands; rule-break and its longhands; the
  // *-rule-inset* properties; rule-visibility-items and its longhands; and rule-overlap.
  struct GapGutter : NumericVariant<LengthPercentage<NonNegative>, keywords::Normal>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const GapGutter &) const noexcept = default;
  };
}
