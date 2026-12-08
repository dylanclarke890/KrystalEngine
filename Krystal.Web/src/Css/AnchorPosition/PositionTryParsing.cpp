/*
 * Copyright (c) 2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/AnchorPosition/PositionTryParsing.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/AnchorPosition/AnchorPositionParsing.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionArea.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionTryFallback.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::parse_property
{
  Maybe<CommaSeparated<SmallList<css::specified::PositionTryFallback, 0>>>
    ConsumePositionTryFallbacks(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'position-try-fallbacks'> = none | [ [<dashed-ident> || <try-tactic>] | <'position-area'> ]#
    // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-try-fallbacks

    if (ConsumeIdent<ValueId::None>(tokens))
    {
      return CommaSeparated<SmallList<css::specified::PositionTryFallback, 0>> {
        {css::specified::PositionTryFallback {keywords::None {}}}};
    }

    auto ConsumeFallback = [&](TokenRange &tokens) -> Maybe<css::specified::PositionTryFallback>
    {
      // Try to parse <'position-area'>
      auto rangeCopy = tokens;
      // consumePositionArea accepts 'none', so detect and reject it beforehand.
      if (tokens.Peek().ValueId() == ValueId::None)
      {
        return null;
      }

      if (auto positionArea = ConsumePositionArea(tokens, state))
      {
        const auto *keywords = std::get_if<css::specified::PositionAreaKeywords>(&positionArea->Value);
        if (!keywords)
        {
          return null;
        }
        return css::specified::PositionTryFallback {*keywords};
      }

      tokens = rangeCopy;

      // Try to parse [<dashed-ident> || <try-tactic>]
      // <try-tactic> = flip-block || flip-inline || flip-start || flip-x || flip-y
      auto tryRuleIdent = ConsumeDashedIdent(tokens);

      // The tactics keep their order, which they're applied in.
      css::SpaceSeparated<SmallList<css::specified::TryTactic, 0>> tactics;
      while (auto tactic = Parse<keywords::FlipBlock, keywords::FlipInline, keywords::FlipStart,
                                 keywords::FlipX, keywords::FlipY>(tokens, state))
      {
        for (const auto &seen : tactics)
        {
          if (seen.index() == tactic->index())
          {
            return null;
          }
        }
        tactics->push_back(krys::move(*tactic));
      }

      if (!tryRuleIdent)
      {
        tryRuleIdent = ConsumeDashedIdent(tokens);
      }

      // At least one @position-try rule ident or tactic must be present.
      if (!tryRuleIdent && tactics.empty())
      {
        return null;
      }

      css::specified::TryRuleAndTactics fallback;
      if (tryRuleIdent)
      {
        fallback.Rule = CustomIdentifier {CSSOMStringAtom {*tryRuleIdent}};
      }
      if (!tactics.empty())
      {
        fallback.Tactics = krys::move(tactics);
      }
      return css::specified::PositionTryFallback {krys::move(fallback)};
    };

    return ConsumeCommaSeparatedList(tokens, ConsumeFallback);
  }
}
