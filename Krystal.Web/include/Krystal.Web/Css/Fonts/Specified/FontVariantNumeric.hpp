#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <numeric-figure-values> = [ lining-nums | oldstyle-nums ]
  struct NumericFigureValues : OneOf<keywords::LiningNums, keywords::OldstyleNums>
  {
    using OneOf::OneOf;
  };

  // <numeric-spacing-values> = [ proportional-nums | tabular-nums ]
  struct NumericSpacingValues : OneOf<keywords::ProportionalNums, keywords::TabularNums>
  {
    using OneOf::OneOf;
  };

  // <numeric-fraction-values> = [ diagonal-fractions | stacked-fractions ]
  struct NumericFractionValues : OneOf<keywords::DiagonalFractions, keywords::StackedFractions>
  {
    using OneOf::OneOf;
  };

  /// @brief `<numeric-figure-values> || <numeric-spacing-values> || <numeric-fraction-values> || ordinal ||
  /// slashed-zero`.
  struct FontVariantNumericKeywords : AnyOf<NumericFigureValues, NumericSpacingValues, NumericFractionValues,
                                            keywords::Ordinal, keywords::SlashedZero>
  {
    using AnyOf::AnyOf;
  };

  // <'font-variant-numeric'> = normal | [ <numeric-figure-values> || <numeric-spacing-values> ||
  // <numeric-fraction-values> || ordinal || slashed-zero ]
  // https://drafts.csswg.org/css-fonts-4/#font-variant-numeric-prop
  struct FontVariantNumeric
  {
    Variant<keywords::Normal, FontVariantNumericKeywords> Value;

    KRYS_NODISCARD bool operator==(const FontVariantNumeric &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(FontVariantNumeric, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::FontVariantNumeric> : ParseParts<specified::FontVariantNumeric>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::FontVariantNumeric);
