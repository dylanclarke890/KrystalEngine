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
  // [ force-end | allow-end ]
  struct HangingPunctuationEnd : OneOf<keywords::ForceEnd, keywords::AllowEnd>
  {
    using OneOf::OneOf;
  };

  /// @brief `first || [ force-end | allow-end ] || last`.
  struct HangingPunctuationKeywords : AnyOf<keywords::First, HangingPunctuationEnd, keywords::Last>
  {
    using AnyOf::AnyOf;
  };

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
  struct Parse<specified::HangingPunctuation> : ParseParts<specified::HangingPunctuation>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::HangingPunctuation);
