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
#include "Krystal.Web/Css/Align/Computed/Internals/AlignmentEncoding.hpp"
#include "Krystal.Web/Css/Align/Computed/Types/BaselinePreference.hpp"
#include "Krystal.Web/Css/Align/Computed/Types/ContentDistribution.hpp"
#include "Krystal.Web/Css/Align/Computed/Types/OverflowPosition.hpp"
#include "Krystal.Web/Css/Align/Used/ContentAlignment.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/Css/Values/Traits/ToUsed.hpp"

namespace krys::web::css::specified
{
  struct AlignContent;
}

namespace krys::web::css::computed
{
  /// @brief How a box's content is aligned in it, in the block axis. In a byte.
  // <'align-content'> = normal | <baseline-position> | <content-distribution>
  //                     | <overflow-position>? <content-position>
  // https://drafts.csswg.org/css-align/#propdef-align-content
  struct AlignContent
  {
    /// @brief Which of the grammar's alternatives it is.
    enum class Kind : uint8
    {
      Positioned,
      Normal,
      Baseline,
      Distribution,
    };

    friend consteval Kind MaxEnumValue(Kind) noexcept
    {
      return Kind::Distribution;
    }

    /// @brief What `<overflow-position>? <content-position>` positions by.
    enum class Position : uint8
    {
      Center,
      Start,
      End,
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
        {Position::Center, KeywordId::Center},
        {Position::Start, KeywordId::Start},
        {Position::End, KeywordId::End},
        {Position::FlowStart, KeywordId::FlowStart},
        {Position::FlowEnd, KeywordId::FlowEnd},
        // Legacy value aliases.
        {Position::FlowStart, KeywordId::FlexStart},
        {Position::FlowEnd, KeywordId::FlexEnd},
      });
    }

  private:
    using Encoding = detail::AlignmentEncoding<Kind, Position>;

    /// @brief The alternative, and the position if it's positioned (see `AlignmentEncoding`).
    uint8 _value : 4;
    /// @brief The overflow position if it's positioned, the `BaselinePreference` if it's a baseline or the
    /// `ContentDistribution` if it's distributed.
    uint8 _modifier : 2 {0};

  public:
    constexpr AlignContent(keywords::Normal) noexcept : _value {Encoding::Encode(Kind::Normal)}
    {
    }

    constexpr AlignContent(Position position, Maybe<OverflowPosition> overflow = null) noexcept
        : _value {Encoding::Encode(position)}, _modifier {detail::EncodeOptional(overflow)}
    {
    }

    template <KeywordId C>
    requires detail::IsKeywordOf<Position, C>
    constexpr AlignContent(Keyword<C> position) noexcept : AlignContent(FromKeyword<Position>(position))
    {
    }

    template <KeywordId C, KeywordId O>
    requires(detail::IsKeywordOf<Position, C> && detail::IsKeywordOf<OverflowPosition, O>)
    constexpr AlignContent(Keyword<C> position, Keyword<O> overflow) noexcept
        : AlignContent(FromKeyword<Position>(position), FromKeyword<OverflowPosition>(overflow))
    {
    }

    constexpr AlignContent(keywords::Baseline,
                           BaselinePreference preference = BaselinePreference::First) noexcept
        : _value {Encoding::Encode(Kind::Baseline)}, _modifier {ToUnderlying(preference)}
    {
    }

    template <KeywordId P>
    requires detail::IsKeywordOf<BaselinePreference, P>
    constexpr AlignContent(keywords::Baseline baseline, Keyword<P> preference) noexcept
        : AlignContent(baseline, FromKeyword<BaselinePreference>(preference))
    {
    }

    constexpr AlignContent(ContentDistribution distribution) noexcept
        : _value {Encoding::Encode(Kind::Distribution)}, _modifier {ToUnderlying(distribution)}
    {
    }

    template <KeywordId C>
    requires detail::IsKeywordOf<ContentDistribution, C>
    constexpr AlignContent(Keyword<C> distribution) noexcept
        : AlignContent(FromKeyword<ContentDistribution>(distribution))
    {
    }

    /// @brief Which of the grammar's alternatives it is.
    KRYS_NODISCARD constexpr Kind Alternative() const noexcept
    {
      return Encoding::KindOf(_value);
    }

    /// @brief What it's positioned by, if it's positioned.
    KRYS_NODISCARD constexpr Maybe<Position> Positioned() const noexcept
    {
      return Encoding::PositionOf(_value);
    }

    /// @brief The overflow position, if it's positioned with one.
    KRYS_NODISCARD constexpr Maybe<OverflowPosition> Overflow() const noexcept
    {
      return Alternative() == Kind::Positioned ? detail::DecodeOptional<OverflowPosition>(_modifier) : null;
    }

    /// @brief The baseline it aligns by, if it's a baseline.
    KRYS_NODISCARD constexpr Maybe<BaselinePreference> Baseline() const noexcept
    {
      if (Alternative() != Kind::Baseline)
      {
        return null;
      }
      return static_cast<BaselinePreference>(_modifier);
    }

    /// @brief How the space is distributed, if it's distributed.
    KRYS_NODISCARD constexpr Maybe<ContentDistribution> Distribution() const noexcept
    {
      if (Alternative() != Kind::Distribution)
      {
        return null;
      }
      return static_cast<ContentDistribution>(_modifier);
    }

    KRYS_NODISCARD constexpr bool IsNormal() const noexcept
    {
      return Alternative() == Kind::Normal;
    }

    KRYS_NODISCARD constexpr bool IsBaseline() const noexcept
    {
      return Alternative() == Kind::Baseline;
    }

    KRYS_NODISCARD constexpr bool IsFirstBaseline() const noexcept
    {
      return Baseline() == BaselinePreference::First;
    }

    KRYS_NODISCARD constexpr bool operator==(const AlignContent &) const noexcept = default;
  };

  static_assert(sizeof(AlignContent) == 1uz);
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::AlignContent>
  {
    KRYS_NODISCARD computed::AlignContent operator()(const specified::AlignContent &) noexcept;
  };

  template <>
  struct Serialise<computed::AlignContent>
  {
    void operator()(StringBuilder &builder, const computed::AlignContent &value) noexcept;
  };

  /// @brief The used `align-content`: `normal` behaves as the formatting context says.
  template <>
  struct ToUsed<computed::AlignContent, used::ContentAlignment>
  {
    /// @param normal What `normal` behaves as in the formatting context.
    KRYS_NODISCARD used::ContentAlignment operator()(const computed::AlignContent &value,
                                                     used::ContentAlignment normal) noexcept;

    /// @brief With `left`, `right` and `flow-*` resolved to start or end in @p context.
    KRYS_NODISCARD used::ContentAlignment operator()(const computed::AlignContent &value,
                                                     used::ContentAlignment normal,
                                                     const used::ContentAlignmentContext &context) noexcept
    {
      return (*this)(value, normal).InContext(context);
    }
  };
}
