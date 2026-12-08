/*
 * Copyright (C) 2016-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/ScrollSnap/Specified/ScrollSnapType.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::ScrollSnapTypeAxis>
    Parse<specified::ScrollSnapTypeAxis>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                     const NumberParsingOptions &options) noexcept
  {
    auto axis = css::Parse<decltype(specified::ScrollSnapTypeAxis::Axis)>(tokens, state, options);
    if (!axis)
    {
      return null;
    }

    // The default strictness, proximity, is left out so that the value serialises canonically.
    specified::ScrollSnapTypeAxis type {.Axis = krys::move(*axis)};
    if (auto strictness = parse_property::ConsumeIdent<ValueId::Mandatory, ValueId::Proximity>(tokens);
        strictness == ValueId::Mandatory)
    {
      type.Strictness = keywords::Mandatory {};
    }
    return type;
  }
}
