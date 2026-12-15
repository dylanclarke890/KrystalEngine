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

#include "Krystal.Web/Css/Transitions/Specified/SingleTransitionProperty.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Identifiers/CustomIdentifierExcluding.hpp"
#include "Krystal.Web/Css/Values/Identifiers/PropertyIdentifier.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include <algorithm>

namespace krys::web::css::traits
{
  Maybe<specified::SingleTransitionProperty>
    Parse<specified::SingleTransitionProperty>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                           const NumberParsingOptions &) noexcept
  {
    // "The <custom-ident> production in <single-transition-property> also excludes the keyword
    // none, in addition to the keywords always excluded from <custom-ident>."
    //
    // @grammar <single-transition-property> = all | <custom-ident>;
    // @see https://drafts.csswg.org/css-transitions-1/#single-transition-property

    auto &token = tokens.Peek();
    if (token.Type() != TokenType::Ident)
    {
      return null;
    }

    using specified::SingleTransitionProperty;
    if (parse_property::ConsumeIdent<KeywordId::All>(tokens))
    {
      return SingleTransitionProperty {keywords::All {}};
    }

    if (auto property = token.PropertyId(); property != PropertyId::Invalid)
    {
      tokens.DiscardIncludingWhitespace();

      return SingleTransitionProperty {PropertyIdentifier {property}};
    }

    // The keyword `none` is excluded from the <custom-ident>.
    if (auto name = css::Parse<CustomIdentifierExcluding<keywords::None>>(tokens, state))
    {
      return SingleTransitionProperty {CustomIdentifier(krys::move(*name))};
    }
    return null;
  }
}
