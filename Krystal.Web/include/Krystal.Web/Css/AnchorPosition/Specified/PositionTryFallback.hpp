#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionAreaKeywords.hpp"
#include "Krystal.Web/Css/Values/Generic/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  /// @brief One of `<try-tactic>`'s flips.
  struct TryTacticKeyword : OneOf<keywords::FlipBlock, keywords::FlipInline, keywords::FlipStart,
                                  keywords::FlipX, keywords::FlipY>
  {
    using OneOf::OneOf;
  };

  /// @brief The flips to try, each at most once, in the order given, which they're composed in.
  /// @note Not an `AnyOf`, which serialises its parts in the grammar's order: here the order is significant.
  // <try-tactic> = flip-block || flip-inline || flip-start || flip-x || flip-y
  // https://drafts.csswg.org/css-anchor-position-1/#typedef-position-try-fallbacks-try-tactic
  struct TryTactic
  {
    SpaceSeparated<SmallList<TryTacticKeyword, 0>> Keywords;

    KRYS_NODISCARD bool operator==(const TryTactic &) const noexcept = default;
  };

  /// @brief An @position-try rule to try, its flips, or both.
  // <dashed-ident> || <try-tactic>
  struct TryRuleAndTactic : AnyOf<DashedIdentifier, TryTactic>
  {
    using AnyOf::AnyOf;

    KRYS_NODISCARD constexpr const Maybe<DashedIdentifier> &Rule() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD constexpr const Maybe<TryTactic> &Tactic() const noexcept
    {
      return Get<1>();
    }
  };

  /// @brief An item of `position-try-fallbacks`, or its `none`, which is only valid on its own.
  // [ <dashed-ident> || <try-tactic> ] | <position-area>, an entry of <'position-try-fallbacks'>
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-try-fallbacks
  struct PositionTryFallback : OneOf<keywords::None, TryRuleAndTactic, PositionAreaKeywords>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css::traits
{
  /// @brief The flips given, each at most once.
  template <>
  struct Parse<specified::TryTactic>
  {
    KRYS_NODISCARD Maybe<specified::TryTactic> operator()(TokenRange &, PropertyParserState &,
                                                          const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::TryTactic>
  {
    void operator()(StringBuilder &builder, const specified::TryTactic &value) noexcept
    {
      css::Serialise(builder, value.Keywords);
    }
  };

  /// @brief Depends on no computed style.
  template <>
  struct CollectDependencies<specified::TryTactic>
  {
    void operator()(ComputedStyleDependencies &, const specified::TryTactic &) noexcept
    {
    }
  };

  /// @brief An item, without `none`, which the property takes on its own.
  template <>
  struct Parse<specified::PositionTryFallback>
  {
    KRYS_NODISCARD Maybe<specified::PositionTryFallback> operator()(TokenRange &, PropertyParserState &,
                                                                    const NumberParsingOptions &) noexcept;
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::PositionTryFallback> = true;
}
