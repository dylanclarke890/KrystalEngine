#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseAnyOrder.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `<numeric-figure-values> || <numeric-spacing-values> || <numeric-fraction-values> || ordinal ||
  /// slashed-zero`.
  struct FontVariantNumericKeywords
  {
    Maybe<Variant<keywords::LiningNums, keywords::OldstyleNums>> Figure;
    Maybe<Variant<keywords::ProportionalNums, keywords::TabularNums>> Spacing;
    Maybe<Variant<keywords::DiagonalFractions, keywords::StackedFractions>> Fraction;
    Maybe<keywords::Ordinal> Ordinal;
    Maybe<keywords::SlashedZero> SlashedZero;

    KRYS_NODISCARD bool operator==(const FontVariantNumericKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const FontVariantNumericKeywords &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Figure;
    }
    else if constexpr (I == 1)
    {
      return value.Spacing;
    }
    else if constexpr (I == 2)
    {
      return value.Fraction;
    }
    else if constexpr (I == 3)
    {
      return value.Ordinal;
    }
    else if constexpr (I == 4)
    {
      return value.SlashedZero;
    }
  }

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
  struct Parse<specified::FontVariantNumericKeywords> : ParseAnyOrder<specified::FontVariantNumericKeywords>
  {
  };

  template <>
  struct Parse<specified::FontVariantNumeric> : ParseParts<specified::FontVariantNumeric>
  {
  };

  template <>
  struct Serialise<specified::FontVariantNumericKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::FontVariantNumericKeywords, 5)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::FontVariantNumeric);
