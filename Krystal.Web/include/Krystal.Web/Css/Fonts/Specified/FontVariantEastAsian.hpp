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
  /// @brief `<east-asian-variant-values> || <east-asian-width-values> || ruby`.
  struct FontVariantEastAsianKeywords
  {
    Maybe<Variant<keywords::Jis78, keywords::Jis83, keywords::Jis90, keywords::Jis04, keywords::Simplified,
                  keywords::Traditional>>
      EastAsianVariant;
    Maybe<Variant<keywords::FullWidth, keywords::ProportionalWidth>> Width;
    Maybe<keywords::Ruby> Ruby;

    KRYS_NODISCARD bool operator==(const FontVariantEastAsianKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const FontVariantEastAsianKeywords &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.EastAsianVariant;
    }
    else if constexpr (I == 1)
    {
      return value.Width;
    }
    else if constexpr (I == 2)
    {
      return value.Ruby;
    }
  }

  // <'font-variant-east-asian'> = normal | [ <east-asian-variant-values> || <east-asian-width-values> || ruby
  // ]
  // https://drafts.csswg.org/css-fonts-4/#font-variant-east-asian-prop
  struct FontVariantEastAsian
  {
    Variant<keywords::Normal, FontVariantEastAsianKeywords> Value;

    KRYS_NODISCARD bool operator==(const FontVariantEastAsian &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(FontVariantEastAsian, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::FontVariantEastAsianKeywords>
      : ParseAnyOrder<specified::FontVariantEastAsianKeywords>
  {
  };

  template <>
  struct Parse<specified::FontVariantEastAsian> : ParseParts<specified::FontVariantEastAsian>
  {
  };

  template <>
  struct Serialise<specified::FontVariantEastAsianKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::FontVariantEastAsianKeywords, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::FontVariantEastAsian);
