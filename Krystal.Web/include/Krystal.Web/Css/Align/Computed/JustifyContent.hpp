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
  struct JustifyContent;
}

namespace krys::web::css::computed
{
  /// @brief How a box's content is aligned in it, in the inline axis. In a byte.
  // <'justify-content'> = normal | <content-distribution>
  //                       | <overflow-position>? [ <content-position> | left | right ]
  // https://drafts.csswg.org/css-align/#propdef-justify-content
  struct JustifyContent
  {
    /// @brief Which of the grammar's alternatives it is.
    enum class Kind : uint8
    {
      Positioned,
      Normal,
      Distribution,
    };

    friend consteval Kind MaxEnumValue(Kind) noexcept
    {
      return Kind::Distribution;
    }

    /// @brief What `<overflow-position>? [ <content-position> | left | right ]` positions by.
    enum class Position : uint8
    {
      Center,
      Start,
      End,
      FlowStart,
      FlowEnd,
      Left,
      Right,
    };

    friend consteval Position MaxEnumValue(Position) noexcept
    {
      return Position::Right;
    }

    friend consteval auto EnumKeywords(Position) noexcept
    {
      return KeywordTable<Position>({
        {Position::Center, KeywordId::Center},
        {Position::Start, KeywordId::Start},
        {Position::End, KeywordId::End},
        {Position::FlowStart, KeywordId::FlowStart},
        {Position::FlowEnd, KeywordId::FlowEnd},
        {Position::Left, KeywordId::Left},
        {Position::Right, KeywordId::Right},
        // Legacy value aliases.
        {Position::FlowStart, KeywordId::FlexStart},
        {Position::FlowEnd, KeywordId::FlexEnd},
      });
    }

  private:
    using Encoding = detail::AlignmentEncoding<Kind, Position>;

    /// @brief The alternative, and the position if it's positioned (see `AlignmentEncoding`).
    uint8 _value : 4;
    /// @brief The overflow position if it's positioned or the `ContentDistribution` if it's distributed.
    uint8 _modifier : 2 {0};

  public:
    constexpr JustifyContent(keywords::Normal) noexcept : _value {Encoding::Encode(Kind::Normal)}
    {
    }

    constexpr JustifyContent(Position position, Maybe<OverflowPosition> overflow = null) noexcept
        : _value {Encoding::Encode(position)}, _modifier {detail::EncodeOptional(overflow)}
    {
    }

    template <KeywordId C>
    requires detail::IsKeywordOf<Position, C>
    constexpr JustifyContent(Keyword<C> position) noexcept : JustifyContent(FromKeyword<Position>(position))
    {
    }

    template <KeywordId C, KeywordId O>
    requires(detail::IsKeywordOf<Position, C> && detail::IsKeywordOf<OverflowPosition, O>)
    constexpr JustifyContent(Keyword<C> position, Keyword<O> overflow) noexcept
        : JustifyContent(FromKeyword<Position>(position), FromKeyword<OverflowPosition>(overflow))
    {
    }

    constexpr JustifyContent(ContentDistribution distribution) noexcept
        : _value {Encoding::Encode(Kind::Distribution)}, _modifier {ToUnderlying(distribution)}
    {
    }

    template <KeywordId C>
    requires detail::IsKeywordOf<ContentDistribution, C>
    constexpr JustifyContent(Keyword<C> distribution) noexcept
        : JustifyContent(FromKeyword<ContentDistribution>(distribution))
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

    KRYS_NODISCARD constexpr bool operator==(const JustifyContent &) const noexcept = default;
  };

  static_assert(sizeof(JustifyContent) == 1uz);
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::JustifyContent>
  {
    KRYS_NODISCARD computed::JustifyContent operator()(const specified::JustifyContent &) noexcept;
  };

  template <>
  struct Serialise<computed::JustifyContent>
  {
    void operator()(StringBuilder &builder, const computed::JustifyContent &value) noexcept;
  };

  /// @brief The used `justify-content`: `normal` behaves as the formatting context says.
  template <>
  struct ToUsed<computed::JustifyContent, used::ContentAlignment>
  {
    /// @param normal What `normal` behaves as in the formatting context.
    KRYS_NODISCARD used::ContentAlignment operator()(const computed::JustifyContent &value,
                                                     used::ContentAlignment normal) noexcept;

    /// @brief With `left`, `right` and `flow-*` resolved to start or end in @p context.
    KRYS_NODISCARD used::ContentAlignment operator()(const computed::JustifyContent &value,
                                                     used::ContentAlignment normal,
                                                     const used::ContentAlignmentContext &context) noexcept
    {
      return (*this)(value, normal).InContext(context);
    }
  };
}
