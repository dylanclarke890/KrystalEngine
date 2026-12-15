#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Align/Computed/Types/BaselinePreference.hpp"
#include "Krystal.Web/CSS/Align/Computed/Types/ContentDistribution.hpp"
#include "Krystal.Web/CSS/Align/Computed/Types/OverflowPosition.hpp"
#include "Krystal.Web/CSS/Align/Used/ContentAlignment.hpp"
#include "Krystal.Web/CSS/Align/Used/ContentDistribution.hpp"
#include "Krystal.Web/CSS/Align/Used/ContentPosition.hpp"
#include "Krystal.Web/CSS/Align/Used/OverflowAlignment.hpp"
#include "Krystal.Web/CSS/Align/Used/SelfAlignment.hpp"
#include "Krystal.Web/CSS/Align/Used/SelfPosition.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"

// The used alignments of the computed alignment types' parts, which their traits::ToUsed share.
namespace krys::web::css::used::detail
{
  KRYS_NODISCARD constexpr OverflowAlignment
    ToOverflowAlignment(Maybe<computed::OverflowPosition> overflow) noexcept
  {
    if (!overflow)
    {
      return OverflowAlignment::Default;
    }
    return *overflow == computed::OverflowPosition::Safe ? OverflowAlignment::Safe
                                                         : OverflowAlignment::Unsafe;
  }

  /// @param normal What `normal` behaves as.
  template <KeywordEnum TPosition>
  KRYS_NODISCARD SelfAlignment ToSelfAlignment(TPosition position, Maybe<computed::OverflowPosition> overflow,
                                               SelfAlignment normal,
                                               const SelfAlignmentContext &context) noexcept
  {
    auto keyword = ToKeywordId(position);
    if (keyword == KeywordId::Normal)
    {
      // `safe normal` and `unsafe normal` keep what `normal` resolves to, with their overflow alignment.
      auto alignment = normal;
      if (overflow)
      {
        alignment.SetOverflow(ToOverflowAlignment(overflow));
      }
      return alignment;
    }
    return {PositionInContext(keyword, context), ToOverflowAlignment(overflow)};
  }

  /// @brief The self-alignment of a `<baseline-position>`.
  KRYS_NODISCARD inline SelfAlignment ToSelfAlignment(computed::BaselinePreference preference) noexcept
  {
    return {preference == computed::BaselinePreference::Last ? SelfPosition::LastBaseline
                                                             : SelfPosition::Baseline};
  }

  /// @brief The content alignment of the position keyword @p position, resolved in @p context.
  template <KeywordEnum TPosition>
  KRYS_NODISCARD ContentAlignment ToContentAlignment(TPosition position,
                                                     Maybe<computed::OverflowPosition> overflow,
                                                     const ContentAlignmentContext &context) noexcept
  {
    return {PositionInContext(ToKeywordId(position), context), ContentDistribution::Default,
            ToOverflowAlignment(overflow)};
  }

  /// @brief The content alignment of a `<baseline-position>`.
  KRYS_NODISCARD inline ContentAlignment ToContentAlignment(computed::BaselinePreference preference) noexcept
  {
    return {preference == computed::BaselinePreference::Last ? ContentPosition::LastBaseline
                                                             : ContentPosition::Baseline};
  }

  KRYS_NODISCARD inline ContentAlignment
    ToContentAlignment(computed::ContentDistribution distribution) noexcept
  {
    return {ContentPosition::Normal, *FromKeywordId<ContentDistribution>(ToKeywordId(distribution))};
  }
}
