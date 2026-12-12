#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionArea.hpp"
#include "Krystal.Web/Css/Values/Generic/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <try-tactic> = flip-block || flip-inline || flip-start || flip-x || flip-y
  using TryTactic =
    Variant<keywords::FlipBlock, keywords::FlipInline, keywords::FlipStart, keywords::FlipX, keywords::FlipY>;

  /// @brief `<dashed-ident> || <try-tactic>`: the @position-try rule's name, and the tactics in the order
  /// given.
  struct TryRuleAndTactics
  {
    Maybe<DashedIdentifier> Rule;
    Maybe<SpaceSeparated<SmallList<TryTactic, 0>>> Tactics;

    KRYS_NODISCARD bool operator==(const TryRuleAndTactics &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const TryRuleAndTactics &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Rule;
    }
    else if constexpr (I == 1)
    {
      return value.Tactics;
    }
  }

  /// @brief An item of `position-try-fallbacks`, or its `none`.
  // <position-try-fallback> = [ <dashed-ident> || <try-tactic> ] | <'position-area'>
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-try-fallbacks
  struct PositionTryFallback
  {
    Variant<keywords::None, TryRuleAndTactics, PositionAreaKeywords> Value;

    KRYS_NODISCARD bool operator==(const PositionTryFallback &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(PositionTryFallback, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::TryRuleAndTactics>
  {
    KRYS_NODISCARD Maybe<specified::TryRuleAndTactics> operator()(TokenRange &, PropertyParserState &,
                                                                  const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Parse<specified::PositionTryFallback>
  {
    KRYS_NODISCARD Maybe<specified::PositionTryFallback> operator()(TokenRange &, PropertyParserState &,
                                                                    const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::TryRuleAndTactics> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::PositionTryFallback> = true;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::TryRuleAndTactics, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::PositionTryFallback);
