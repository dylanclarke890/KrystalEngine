#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `underline || overline || line-through || blink`.
  struct TextDecorationLineKeywords
      : AnyOf<keywords::Underline, keywords::Overline, keywords::LineThrough, keywords::Blink>
  {
    using AnyOf::AnyOf;
  };

  // <'text-decoration-line'> = none | [ underline || overline || line-through || blink ] | spelling-error |
  // grammar-error
  // https://drafts.csswg.org/css-text-decor-4/#propdef-text-decoration-line
  struct TextDecorationLine
  {
    Variant<keywords::None, keywords::SpellingError, keywords::GrammarError, TextDecorationLineKeywords>
      Value;

    KRYS_NODISCARD bool operator==(const TextDecorationLine &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(TextDecorationLine, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::TextDecorationLine> : ParseParts<specified::TextDecorationLine>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::TextDecorationLine);
