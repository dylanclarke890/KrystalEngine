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
  /// @brief `spell-out || digits || [ literal-punctuation | no-punctuation ]`.
  struct SpeakAsKeywords
  {
    Maybe<keywords::SpellOut> SpellOut;
    Maybe<keywords::Digits> Digits;
    Maybe<Variant<keywords::LiteralPunctuation, keywords::NoPunctuation>> Punctuation;

    KRYS_NODISCARD bool operator==(const SpeakAsKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const SpeakAsKeywords &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.SpellOut;
    }
    else if constexpr (I == 1)
    {
      return value.Digits;
    }
    else if constexpr (I == 2)
    {
      return value.Punctuation;
    }
  }

  // <'speak-as'> = normal | [ spell-out || digits || [ literal-punctuation | no-punctuation ] ]
  // https://drafts.csswg.org/css-speech-1/#speaking-props-speak-as
  struct SpeakAs
  {
    Variant<keywords::Normal, SpeakAsKeywords> Value;

    KRYS_NODISCARD bool operator==(const SpeakAs &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(SpeakAs, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SpeakAsKeywords> : ParseAnyOrder<specified::SpeakAsKeywords>
  {
  };

  template <>
  struct Parse<specified::SpeakAs> : ParseParts<specified::SpeakAs>
  {
  };

  template <>
  struct Serialise<specified::SpeakAsKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::SpeakAsKeywords, 3)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SpeakAs);
