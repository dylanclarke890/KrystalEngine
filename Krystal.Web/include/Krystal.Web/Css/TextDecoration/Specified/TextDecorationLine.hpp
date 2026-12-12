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
  /// @brief `underline || overline || line-through || blink`.
  struct TextDecorationLineKeywords
  {
    Maybe<keywords::Underline> Underline;
    Maybe<keywords::Overline> Overline;
    Maybe<keywords::LineThrough> LineThrough;
    Maybe<keywords::Blink> Blink;

    KRYS_NODISCARD bool operator==(const TextDecorationLineKeywords &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const TextDecorationLineKeywords &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Underline;
    }
    else if constexpr (I == 1)
    {
      return value.Overline;
    }
    else if constexpr (I == 2)
    {
      return value.LineThrough;
    }
    else if constexpr (I == 3)
    {
      return value.Blink;
    }
  }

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
  struct Parse<specified::TextDecorationLineKeywords> : ParseAnyOrder<specified::TextDecorationLineKeywords>
  {
  };

  template <>
  struct Parse<specified::TextDecorationLine> : ParseParts<specified::TextDecorationLine>
  {
  };

  template <>
  struct Serialise<specified::TextDecorationLineKeywords> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::TextDecorationLineKeywords, 4)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::TextDecorationLine);
