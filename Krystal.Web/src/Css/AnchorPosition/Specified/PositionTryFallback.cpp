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

#include "Krystal.Web/Css/AnchorPosition/Specified/PositionTryFallback.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include <algorithm>

namespace krys::web::css::traits
{
  Maybe<specified::TryRuleAndTactics>
    Parse<specified::TryRuleAndTactics>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                    const NumberParsingOptions &options) noexcept
  {
    auto copy = tokens;
    auto rule = css::Parse<DashedIdentifier>(copy, state, options);

    // The tactics keep their order, which they're applied in.
    SpaceSeparated<SmallList<specified::TryTactic, 0>> tactics;
    while (auto tactic = css::Parse<specified::TryTactic>(copy, state, options))
    {
      if (std::ranges::contains(tactics, *tactic))
      {
        return null;
      }
      tactics->push_back(krys::move(*tactic));
    }

    if (!rule)
    {
      rule = css::Parse<DashedIdentifier>(copy, state, options);
    }
    if (!rule && tactics.empty())
    {
      return null;
    }

    tokens = copy;
    specified::TryRuleAndTactics fallback {.Rule = krys::move(rule)};
    if (!tactics.empty())
    {
      fallback.Tactics = krys::move(tactics);
    }
    return fallback;
  }

  Maybe<specified::PositionTryFallback>
    Parse<specified::PositionTryFallback>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                      const NumberParsingOptions &options) noexcept
  {
    // `none` is only valid on its own, which the property checks.
    auto fallback =
      css::Parse<specified::TryRuleAndTactics, specified::PositionAreaKeywords>(tokens, state, options);
    if (!fallback)
    {
      return null;
    }
    return krys::SwitchOn(krys::move(*fallback), [](auto value) -> Maybe<specified::PositionTryFallback>
                          { return specified::PositionTryFallback {krys::move(value)}; });
  }
}
