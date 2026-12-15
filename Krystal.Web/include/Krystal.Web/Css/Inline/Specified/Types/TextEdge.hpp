#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Inline/Specified/Types/TextEdgeOver.hpp"
#include "Krystal.Web/Css/Inline/Specified/Types/TextEdgeUnder.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  // <text-edge> = [ text | cap | ex | ideographic | ideographic-ink ]
  //               [ text | alphabetic | ideographic | ideographic-ink ]?
  // https://drafts.csswg.org/css-inline-3/#typedef-text-edge
  /// @brief The over edge, and the under edge when it isn't the one the over edge implies (text for cap and
  /// ex, otherwise the same keyword).
  // FIXME: The draft is inconsistent: its grammar takes `cap` and `ex` only with an under edge, while its
  // prose fills in a missing one, and its changes say both are now required. Follow it once it settles.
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
