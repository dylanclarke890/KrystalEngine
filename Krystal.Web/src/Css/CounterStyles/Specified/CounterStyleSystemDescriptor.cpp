/*
 * Copyright (C) 2016-2022 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSystemDescriptor.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::CounterStyleSystemDescriptor>
    Parse<specified::CounterStyleSystemDescriptor>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                               const NumberParsingOptions &) noexcept
  {
    using specified::CounterStyleSystemDescriptor;
    auto create = [](auto system) -> Maybe<CounterStyleSystemDescriptor>
    {
      return CounterStyleSystemDescriptor {krys::move(system)};
    };

    if (auto keyword = css::Parse<keywords::Cyclic, keywords::Numeric, keywords::Alphabetic,
                                  keywords::Symbolic, keywords::Additive>(tokens, state))
    {
      return krys::SwitchOn(*keyword, create);
    }

    if (IsUASheetBehavior(state.Context.Mode))
    {
      if (auto keyword =
            css::Parse<keywords::InternalDisclosureClosed, keywords::InternalDisclosureOpen,
                       keywords::InternalSimplifiedChineseInformal, keywords::InternalSimplifiedChineseFormal,
                       keywords::InternalTraditionalChineseInformal,
                       keywords::InternalTraditionalChineseFormal, keywords::InternalEthiopicNumeric>(tokens,
                                                                                                      state))
      {
        return krys::SwitchOn(*keyword, create);
      }
    }

    if (auto fixed = css::Parse<specified::FixedCounterStyleSystem>(tokens, state))
    {
      return create(krys::move(*fixed));
    }
    auto extends = css::Parse<specified::ExtendsCounterStyleSystem>(tokens, state);
    return extends ? create(krys::move(*extends)) : null;
  }
}
