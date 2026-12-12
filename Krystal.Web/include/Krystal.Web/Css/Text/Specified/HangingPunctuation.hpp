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
  /// @brief `first || [ force-end | allow-end ] || last`.
  struct HangingPunctuationKeywords
  {
    Maybe<keywords::First> First;
    Maybe<Variant<keywords::ForceEnd, keywords::AllowEnd>> End;
    Maybe<keywords::Last> Last;

    KRYS_NODISCARD bool operator==(const HangingPunctuationKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const HangingPunctuationKeywords &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.First;
    }
    else if constexpr (I == 1)
    {
      return value.End;
    }
    else if constexpr (I == 2)
    {
      return value.Last;
    }
  }

  // <'hanging-punctuation'> = none | [ first || [ force-end | allow-end ] || last ]
  // https://drafts.csswg.org/css-text-4/#propdef-hanging-punctuation
  struct HangingPunctuation
  {
    Variant<keywords::None, HangingPunctuationKeywords> Value;

    KRYS_NODISCARD bool operator==(const HangingPunctuation &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(HangingPunctuation, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::HangingPunctuationKeywords> : ParseAnyOrder<specified::HangingPunctuationKeywords>
  {
  };

  template <>
  struct Parse<specified::HangingPunctuation> : ParseParts<specified::HangingPunctuation>
  {
  };

  template <>
  struct Serialise<specified::HangingPunctuationKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::HangingPunctuationKeywords, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::HangingPunctuation);
