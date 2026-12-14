#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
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
  struct TextEdge : Sequence<TextEdgeOver, Maybe<TextEdgeUnder>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const TextEdgeOver &Over() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<TextEdgeUnder> &Under() const noexcept
    {
      return Get<1>();
    }
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::TextEdge>
  {
    KRYS_NODISCARD Maybe<specified::TextEdge> operator()(TokenRange &, PropertyParserState &,
                                                         const NumberParsingOptions &) noexcept;
  };
}
