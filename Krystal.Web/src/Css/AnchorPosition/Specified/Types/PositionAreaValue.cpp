/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Igalia S.L.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/AnchorPosition/Specified/Types/PositionAreaValue.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordVariant.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"

namespace krys::web::css::specified
{
  namespace
  {
    /// @brief Up to two keywords as an area of two axes, @p TFirst's and @p TSecond's, in either order.
    /// A keyword that fits either axis is placed once the others are, in whichever is left.
    template <typename TArea, typename TFirst, typename TSecond>
    KRYS_NODISCARD Maybe<TArea> ParsePositionAreaAxes(TokenRange &tokens, PropertyParserState &state) noexcept
    {
      Maybe<TFirst> first;
      Maybe<TSecond> second;
      Maybe<krys::Pair<TFirst, TSecond>> eitherAxis[2];
      auto eitherAxisCount = 0uz;
      for (auto i = 0uz; i < 2 && !tokens.IsAtEnd(); ++i)
      {
        auto asFirstTokens = tokens;
        auto asFirst = css::Parse<TFirst>(asFirstTokens, state);
        auto asSecondTokens = tokens;
        auto asSecond = css::Parse<TSecond>(asSecondTokens, state);
        if (asFirst && asSecond)
        {
          eitherAxis[eitherAxisCount++] = krys::Pair<TFirst, TSecond> {*asFirst, *asSecond};
          tokens = asFirstTokens;
        }
        else if (asFirst && !first)
        {
          first = asFirst;
          tokens = asFirstTokens;
        }
        else if (asSecond && !second)
        {
          second = asSecond;
          tokens = asSecondTokens;
        }
        else
        {
          break;
        }
      }

      for (auto i = 0uz; i < eitherAxisCount; ++i)
      {
        if (!first)
        {
          first = eitherAxis[i]->first;
        }
        else
        {
          second = eitherAxis[i]->second;
        }
      }

      if (!first && !second)
      {
        return null;
      }
      return TArea {krys::move(first), krys::move(second)};
    }

    KRYS_NODISCARD bool IsExplicitAboutAxis(KeywordId keyword) noexcept
    {
      return keyword != KeywordId::Center && keyword != KeywordId::SpanAll;
    }

    template <typename TArea>
    void SerialisePositionAreaAxes(StringBuilder &builder, const TArea &value) noexcept
    {
      const auto &first = value.template Get<0>();
      const auto &second = value.template Get<1>();
      if (!first || !second)
      {
        builder.Append(ToString(first ? css::ToKeywordId(*first) : css::ToKeywordId(*second)));
        return;
      }

      auto firstKeyword = css::ToKeywordId(*first);
      auto secondKeyword = css::ToKeywordId(*second);
      if (firstKeyword == secondKeyword
          || (secondKeyword == KeywordId::SpanAll && IsExplicitAboutAxis(firstKeyword)))
      {
        builder.Append(ToString(firstKeyword));
        return;
      }
      if (firstKeyword == KeywordId::SpanAll && IsExplicitAboutAxis(secondKeyword))
      {
        builder.Append(ToString(secondKeyword));
        return;
      }
      builder.Append(ToString(firstKeyword));
      builder.Append(u8' ');
      builder.Append(ToString(secondKeyword));
    }

    template <typename TArea>
    void SerialisePositionAreaSequence(StringBuilder &builder, const TArea &value) noexcept
    {
      auto firstKeyword = css::ToKeywordId(value.First());
      builder.Append(ToString(firstKeyword));
      if (value.Second())
      {
        if (auto secondKeyword = css::ToKeywordId(*value.Second()); secondKeyword != firstKeyword)
        {
          builder.Append(u8' ');
          builder.Append(ToString(secondKeyword));
        }
      }
    }
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::PositionAreaValue>
    Parse<specified::PositionAreaValue>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                    const NumberParsingOptions &) noexcept
  {
    // Each keyword other than center and span-all belongs to one alternative, so the alternative that takes
    // the most keywords is the one they belong to. A value of only center and span-all fits every alternative
    // equally, and is taken as the first, an AmbiguousArea.
    Maybe<specified::PositionAreaValue> best;
    auto bestTokens = tokens;
    auto consider = [&](auto area, const TokenRange &rest)
    {
      if (area && (!best || rest.Size() < bestTokens.Size()))
      {
        best = specified::PositionAreaValue {krys::move(*area)};
        bestTokens = rest;
      }
    };

    auto ambiguousTokens = tokens;
    consider(css::Parse<specified::AmbiguousArea>(ambiguousTokens, state), ambiguousTokens);
    auto physicalTokens = tokens;
    consider(specified::ParsePositionAreaAxes<specified::PhysicalArea, specified::PhysicalAreaX,
                                              specified::PhysicalAreaY>(physicalTokens, state),
             physicalTokens);
    auto logicalTokens = tokens;
    consider(specified::ParsePositionAreaAxes<specified::LogicalArea, specified::LogicalAreaBlock,
                                              specified::LogicalAreaInline>(logicalTokens, state),
             logicalTokens);
    auto selfLogicalTokens = tokens;
    consider(specified::ParsePositionAreaAxes<specified::SelfLogicalArea, specified::SelfLogicalAreaBlock,
                                              specified::SelfLogicalAreaInline>(selfLogicalTokens, state),
             selfLogicalTokens);
    auto selfAmbiguousTokens = tokens;
    consider(css::Parse<specified::SelfAmbiguousArea>(selfAmbiguousTokens, state), selfAmbiguousTokens);

    if (best)
    {
      tokens = bestTokens;
    }
    return best;
  }

  void Serialise<specified::PhysicalArea>::operator()(StringBuilder &builder,
                                                      const specified::PhysicalArea &value) noexcept
  {
    specified::SerialisePositionAreaAxes(builder, value);
  }

  void Serialise<specified::LogicalArea>::operator()(StringBuilder &builder,
                                                     const specified::LogicalArea &value) noexcept
  {
    specified::SerialisePositionAreaAxes(builder, value);
  }

  void Serialise<specified::SelfLogicalArea>::operator()(StringBuilder &builder,
                                                         const specified::SelfLogicalArea &value) noexcept
  {
    specified::SerialisePositionAreaAxes(builder, value);
  }

  void Serialise<specified::AmbiguousArea>::operator()(StringBuilder &builder,
                                                       const specified::AmbiguousArea &value) noexcept
  {
    specified::SerialisePositionAreaSequence(builder, value);
  }

  void Serialise<specified::SelfAmbiguousArea>::operator()(StringBuilder &builder,
                                                           const specified::SelfAmbiguousArea &value) noexcept
  {
    specified::SerialisePositionAreaSequence(builder, value);
  }
}
