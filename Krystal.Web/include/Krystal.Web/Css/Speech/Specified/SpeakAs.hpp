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
  // [ literal-punctuation | no-punctuation ]
  struct SpeakAsPunctuation : OneOf<keywords::LiteralPunctuation, keywords::NoPunctuation>
  {
    using OneOf::OneOf;
  };

  /// @brief `spell-out || digits || [ literal-punctuation | no-punctuation ]`.
  struct SpeakAsKeywords : AnyOf<keywords::SpellOut, keywords::Digits, SpeakAsPunctuation>
  {
    using AnyOf::AnyOf;
  };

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
  struct Parse<specified::SpeakAs> : ParseParts<specified::SpeakAs>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SpeakAs);
