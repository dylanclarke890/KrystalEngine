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
  /// @brief `<common-lig-values> || <discretionary-lig-values> || <historical-lig-values> ||
  /// <contextual-alt-values>`.
  struct FontVariantLigaturesKeywords
  {
    Maybe<Variant<keywords::CommonLigatures, keywords::NoCommonLigatures>> Common;
    Maybe<Variant<keywords::DiscretionaryLigatures, keywords::NoDiscretionaryLigatures>> Discretionary;
    Maybe<Variant<keywords::HistoricalLigatures, keywords::NoHistoricalLigatures>> Historical;
    Maybe<Variant<keywords::Contextual, keywords::NoContextual>> Contextual;

    KRYS_NODISCARD bool operator==(const FontVariantLigaturesKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const FontVariantLigaturesKeywords &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Common;
    }
    else if constexpr (I == 1)
    {
      return value.Discretionary;
    }
    else if constexpr (I == 2)
    {
      return value.Historical;
    }
    else if constexpr (I == 3)
    {
      return value.Contextual;
    }
  }

  // <'font-variant-ligatures'> = normal | none | [ <common-lig-values> || <discretionary-lig-values> ||
  // <historical-lig-values> || <contextual-alt-values> ]
  // https://drafts.csswg.org/css-fonts-4/#font-variant-ligatures-prop
  struct FontVariantLigatures
  {
    Variant<keywords::Normal, keywords::None, FontVariantLigaturesKeywords> Value;

    KRYS_NODISCARD bool operator==(const FontVariantLigatures &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(FontVariantLigatures, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::FontVariantLigaturesKeywords>
      : ParseAnyOrder<specified::FontVariantLigaturesKeywords>
  {
  };

  template <>
  struct Parse<specified::FontVariantLigatures> : ParseParts<specified::FontVariantLigatures>
  {
  };

  template <>
  struct Serialise<specified::FontVariantLigaturesKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::FontVariantLigaturesKeywords, 4)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::FontVariantLigatures);
