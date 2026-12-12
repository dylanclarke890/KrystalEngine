#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Align/Computed/Types/BaselinePreference.hpp"
#include "Krystal.Web/Css/Align/Computed/Types/ContentDistribution.hpp"
#include "Krystal.Web/Css/Align/Computed/Types/OverflowPosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/OverflowPosition.hpp"
#include "Krystal.Web/Css/Align/Used/ContentAlignment.hpp"
#include "Krystal.Web/Css/Align/Used/ContentDistribution.hpp"
#include "Krystal.Web/Css/Align/Used/ContentPosition.hpp"
#include "Krystal.Web/Css/Align/Used/ItemPosition.hpp"
#include "Krystal.Web/Css/Align/Used/OverflowAlignment.hpp"
#include "Krystal.Web/Css/Align/Used/SelfAlignment.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"

// What the computed alignment types share in converting, serialising and resolving.
namespace krys::web::css::computed::detail
{
  KRYS_NODISCARD inline Maybe<OverflowPosition>
    ComputedOverflow(const Maybe<specified::OverflowPosition> &overflow) noexcept
  {
    if (!overflow)
    {
      return null;
    }
    return css::ToComputed<OverflowPosition>(*overflow);
  }

  /// @brief The @p T for a specified `<overflow-position>? <position>`. `flex-start` and `flex-end` compute
  /// to `flow-start` and `flow-end` through the keyword table of @p T's `Position`.
  template <typename T, typename TPositional>
  KRYS_NODISCARD T ComputedPositioned(const TPositional &value) noexcept
  {
    return T {css::ToComputed<typename T::Position>(value.Position()), ComputedOverflow(value.Overflow())};
  }

  KRYS_NODISCARD inline BaselinePreference
    ComputedBaselinePreference(const specified::BaselinePosition &value) noexcept
  {
    if (!value.Preference())
    {
      return BaselinePreference::First;
    }
    return css::ToComputed<BaselinePreference>(*value.Preference());
  }

  template <KeywordEnum TPosition>
  void SerialisePositioned(StringBuilder &builder, TPosition position,
                           Maybe<OverflowPosition> overflow) noexcept
  {
    if (overflow)
    {
      css::Serialise(builder, *overflow);
      builder.Append(u8' ');
    }
    css::Serialise(builder, position);
  }

  /// @brief `first baseline` serialises as `baseline`, its shortest form.
  inline void SerialiseBaseline(StringBuilder &builder, BaselinePreference preference) noexcept
  {
    if (preference == BaselinePreference::Last)
    {
      builder.Append(u8"last ");
    }
    builder.Append(u8"baseline");
  }

  // FIXME: The rest resolve the computed types' Resolve for layout, until traits::ToUsed replaces it.

  KRYS_NODISCARD constexpr used::OverflowAlignment UsedOverflow(Maybe<OverflowPosition> overflow) noexcept
  {
    if (!overflow)
    {
      return used::OverflowAlignment::Default;
    }
    return *overflow == OverflowPosition::Safe ? used::OverflowAlignment::Safe
                                               : used::OverflowAlignment::Unsafe;
  }

  /// @param valueForNormal What `normal` resolves to, if not itself.
  template <KeywordEnum TPosition>
  KRYS_NODISCARD used::SelfAlignment UsedSelfAlignment(TPosition position, Maybe<OverflowPosition> overflow,
                                                       Maybe<used::SelfAlignment> valueForNormal) noexcept
  {
    auto keyword = ToKeywordId(position);
    if (keyword == KeywordId::Normal)
    {
      // `safe normal` and `unsafe normal` keep what `normal` resolves to, with their overflow alignment.
      auto alignment = valueForNormal.value_or(used::ItemPosition::Normal);
      if (overflow)
      {
        alignment.SetOverflow(UsedOverflow(overflow));
      }
      return alignment;
    }
    return {*FromKeywordId<used::ItemPosition>(keyword), UsedOverflow(overflow)};
  }

  KRYS_NODISCARD inline used::SelfAlignment UsedSelfAlignment(BaselinePreference preference) noexcept
  {
    return {preference == BaselinePreference::Last ? used::ItemPosition::LastBaseline
                                                   : used::ItemPosition::Baseline};
  }

  template <KeywordEnum TPosition>
  KRYS_NODISCARD used::ContentAlignment UsedContentAlignment(TPosition position,
                                                             Maybe<OverflowPosition> overflow) noexcept
  {
    return {*FromKeywordId<used::ContentPosition>(ToKeywordId(position)), used::ContentDistribution::Default,
            UsedOverflow(overflow)};
  }

  KRYS_NODISCARD inline used::ContentAlignment UsedContentAlignment(BaselinePreference preference) noexcept
  {
    return {preference == BaselinePreference::Last ? used::ContentPosition::LastBaseline
                                                   : used::ContentPosition::Baseline};
  }

  KRYS_NODISCARD inline used::ContentAlignment UsedContentAlignment(ContentDistribution distribution) noexcept
  {
    return {used::ContentPosition::Normal,
            *FromKeywordId<used::ContentDistribution>(ToKeywordId(distribution))};
  }
}
