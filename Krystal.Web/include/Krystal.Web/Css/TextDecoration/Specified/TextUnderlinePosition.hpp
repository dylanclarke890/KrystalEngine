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
  /// @brief `[ under | from-font ] || [ left | right ]`.
  struct TextUnderlinePositionKeywords
  {
    Maybe<Variant<keywords::Under, keywords::FromFont>> Vertical;
    Maybe<Variant<keywords::Left, keywords::Right>> Side;

    KRYS_NODISCARD bool operator==(const TextUnderlinePositionKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const TextUnderlinePositionKeywords &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Vertical;
    }
    else if constexpr (I == 1)
    {
      return value.Side;
    }
  }

  // <'text-underline-position'> = auto | [ [ under | from-font ] || [ left | right ] ]
  // https://drafts.csswg.org/css-text-decor-4/#propdef-text-underline-position
  struct TextUnderlinePosition
  {
    Variant<keywords::Auto, TextUnderlinePositionKeywords> Value;

    KRYS_NODISCARD bool operator==(const TextUnderlinePosition &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(TextUnderlinePosition, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::TextUnderlinePositionKeywords>
      : ParseAnyOrder<specified::TextUnderlinePositionKeywords>
  {
  };

  template <>
  struct Parse<specified::TextUnderlinePosition> : ParseParts<specified::TextUnderlinePosition>
  {
  };

  template <>
  struct Serialise<specified::TextUnderlinePositionKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::TextUnderlinePositionKeywords, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::TextUnderlinePosition);
