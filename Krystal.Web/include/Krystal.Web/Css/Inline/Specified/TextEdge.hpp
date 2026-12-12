#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // [ text | cap | ex | ideographic | ideographic-ink ]
  using TextEdgeOver =
    Variant<keywords::Text, keywords::Cap, keywords::Ex, keywords::Ideographic, keywords::IdeographicInk>;

  // [ text | alphabetic | ideographic | ideographic-ink ]
  using TextEdgeUnder =
    Variant<keywords::Text, keywords::Alphabetic, keywords::Ideographic, keywords::IdeographicInk>;

  // <text-edge> = [ text | cap | ex | ideographic | ideographic-ink ]
  //               [ text | alphabetic | ideographic | ideographic-ink ]?
  // https://drafts.csswg.org/css-inline-3/#typedef-text-edge
  /// @brief The over edge, and the under edge when it isn't the one the over edge implies (text for cap and
  /// ex, otherwise the same keyword).
  struct TextEdge
  {
    TextEdgeOver Over;
    Maybe<TextEdgeUnder> Under;

    KRYS_NODISCARD bool operator==(const TextEdge &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const TextEdge &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Over;
    }
    else if constexpr (I == 1)
    {
      return value.Under;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::TextEdge>
  {
    KRYS_NODISCARD Maybe<specified::TextEdge> operator()(TokenRange &, PropertyParserState &,
                                                         const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::TextEdge> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::TextEdge, 2)
