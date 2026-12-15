#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/FontVariantNumericKeywords.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/NumericFigureValues.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/NumericFractionValues.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/NumericSpacingValues.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-variant-numeric'> = normal | [ <numeric-figure-values> || <numeric-spacing-values> || <numeric-fraction-values> || ordinal || slashed-zero ]
  /// @see https://drafts.csswg.org/css-fonts-4/#font-variant-numeric-prop
  struct FontVariantNumeric : OneOf<keywords::Normal, FontVariantNumericKeywords>
  {
    using OneOf::OneOf;
  };
}
