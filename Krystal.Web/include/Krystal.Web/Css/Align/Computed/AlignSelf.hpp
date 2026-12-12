/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/Css/Align/Computed/Types/BaselinePreference.hpp"
#include "Krystal.Web/Css/Align/Computed/Types/OverflowPosition.hpp"
#include "Krystal.Web/Css/Align/Used/SelfAlignment.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"

namespace krys::web::css::specified
{
  struct AlignSelf;
}

namespace krys::web::css::computed
{
  /// @brief How a box is aligned in its container, in the block axis, in a byte. `flex-start` and `flex-end`
  /// compute to `flow-start` and `flow-end`.
  // <'align-self'> = auto | <overflow-position>? [ normal | <self-position> ] | stretch | <baseline-position>
  //                  | anchor-center
  // https://drafts.csswg.org/css-align/#propdef-align-self
  // https://drafts.csswg.org/css-anchor-position-1/#valdef-justify-self-anchor-center
  struct AlignSelf
  {
    /// @brief Which of the grammar's alternatives it is.
    enum class Kind : uint8
    {
      Auto,
      Positioned,
      Stretch,
      Baseline,
      AnchorCenter,
    };

    friend consteval Kind MaxEnumValue(Kind) noexcept
    {
      return Kind::AnchorCenter;
    }

    /// @brief What `<overflow-position>? [ normal | <self-position> ]` positions by.
    enum class Position : uint8
    {
      Normal,
      Center,
      Start,
      End,
      SelfStart,
      SelfEnd,
      FlowStart,
      FlowEnd,
    };

    friend consteval Position MaxEnumValue(Position) noexcept
    {
      return Position::FlowEnd;
    }

    friend consteval auto EnumKeywords(Position) noexcept
    {
      return KeywordTable<Position>({
        {Position::Normal, KeywordId::Normal},
        {Position::Center, KeywordId::Center},
        {Position::Start, KeywordId::Start},
        {Position::End, KeywordId::End},
        {Position::SelfStart, KeywordId::SelfStart},
        {Position::SelfEnd, KeywordId::SelfEnd},
        {Position::FlowStart, KeywordId::FlowStart},
        {Position::FlowEnd, KeywordId::FlowEnd},
        // Legacy value aliases.
        {Position::FlowStart, KeywordId::FlexStart},
        {Position::FlowEnd, KeywordId::FlexEnd},
      });
    }

  private:
    uint8 _kind : 3;
    /// @brief The `Position`, if it's positioned.
    uint8 _position : 3 {0};
    /// @brief The overflow position if it's positioned (1 + `OverflowPosition`, or 0 for none), or the
    /// `BaselinePreference` if it's a baseline.
    uint8 _modifier : 2 {0};

    template <KeywordId C>
    constexpr static bool IsPositionKeyword = FromKeywordId<Position>(C).has_value();

  public:
    constexpr AlignSelf(keywords::Auto) noexcept : _kind {ToUnderlying(Kind::Auto)}
    {
    }

    constexpr AlignSelf(keywords::Stretch) noexcept : _kind {ToUnderlying(Kind::Stretch)}
    {
    }

    constexpr AlignSelf(keywords::AnchorCenter) noexcept : _kind {ToUnderlying(Kind::AnchorCenter)}
    {
    }

    constexpr AlignSelf(Position position, Maybe<OverflowPosition> overflow = null) noexcept
        : _kind {ToUnderlying(Kind::Positioned)}, _position {ToUnderlying(position)},
          _modifier {static_cast<uint8>(overflow ? 1 + ToUnderlying(*overflow) : 0)}
    {
    }

    template <KeywordId C>
    requires IsPositionKeyword<C>
    constexpr AlignSelf(Keyword<C> position) noexcept : AlignSelf(FromKeyword<Position>(position))
    {
    }

    template <KeywordId C, KeywordId O>
    requires(IsPositionKeyword<C> && FromKeywordId<OverflowPosition>(O).has_value())
    constexpr AlignSelf(Keyword<C> position, Keyword<O> overflow) noexcept
        : AlignSelf(FromKeyword<Position>(position), FromKeyword<OverflowPosition>(overflow))
    {
    }

    constexpr AlignSelf(keywords::Baseline,
                        BaselinePreference preference = BaselinePreference::First) noexcept
        : _kind {ToUnderlying(Kind::Baseline)}, _modifier {ToUnderlying(preference)}
    {
    }

    template <KeywordId P>
    requires(FromKeywordId<BaselinePreference>(P).has_value())
    constexpr AlignSelf(keywords::Baseline baseline, Keyword<P> preference) noexcept
        : AlignSelf(baseline, FromKeyword<BaselinePreference>(preference))
    {
    }

    /// @brief Which of the grammar's alternatives it is.
    KRYS_NODISCARD constexpr Kind Alternative() const noexcept
    {
      return static_cast<Kind>(_kind);
    }

    /// @brief What it's positioned by, if it's positioned.
    KRYS_NODISCARD constexpr Maybe<Position> Positioned() const noexcept
    {
      return Alternative() == Kind::Positioned ? Maybe<Position> {static_cast<Position>(_position)} : null;
    }

    /// @brief The overflow position, if it's positioned with one.
    KRYS_NODISCARD constexpr Maybe<OverflowPosition> Overflow() const noexcept
    {
      if (Alternative() != Kind::Positioned || !_modifier)
      {
        return null;
      }
      return static_cast<OverflowPosition>(_modifier - 1);
    }

    /// @brief The baseline it aligns by, if it's a baseline.
    KRYS_NODISCARD constexpr Maybe<BaselinePreference> Baseline() const noexcept
    {
      return Alternative() == Kind::Baseline
               ? Maybe<BaselinePreference> {static_cast<BaselinePreference>(_modifier)}
               : null;
    }

    KRYS_NODISCARD constexpr bool IsAuto() const noexcept
    {
      return Alternative() == Kind::Auto;
    }

    KRYS_NODISCARD constexpr bool IsNormal() const noexcept
    {
      return Positioned() == Position::Normal;
    }

    KRYS_NODISCARD constexpr bool IsStretch() const noexcept
    {
      return Alternative() == Kind::Stretch;
    }

    KRYS_NODISCARD constexpr bool IsBaseline() const noexcept
    {
      return Alternative() == Kind::Baseline;
    }

    KRYS_NODISCARD constexpr bool IsFirstBaseline() const noexcept
    {
      return Baseline() == BaselinePreference::First;
    }

    KRYS_NODISCARD constexpr bool IsAnchorCenter() const noexcept
    {
      return Alternative() == Kind::AnchorCenter;
    }

    /// @brief The alignment for layout.
    /// @param valueForDefault What `auto` and `normal` resolve to, if not themselves.
    // FIXME: Replace with traits::ToUsed, which resolves every keyword.
    KRYS_NODISCARD used::SelfAlignment
      Resolve(Maybe<used::SelfAlignment> valueForDefault = null) const noexcept;

    KRYS_NODISCARD constexpr bool operator==(const AlignSelf &) const noexcept = default;
  };

  static_assert(sizeof(AlignSelf) == 1uz);
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::AlignSelf>
  {
    KRYS_NODISCARD computed::AlignSelf operator()(const specified::AlignSelf &) noexcept;
  };

  template <>
  struct Serialise<computed::AlignSelf>
  {
    void operator()(StringBuilder &builder, const computed::AlignSelf &value) noexcept;
  };
}
