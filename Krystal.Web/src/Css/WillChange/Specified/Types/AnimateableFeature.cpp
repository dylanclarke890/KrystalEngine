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

#include "Krystal.Web/Css/WillChange/Specified/Types/AnimateableFeature.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Identifiers/CustomIdentifierExcluding.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordLookup.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::AnimateableFeature>
    Parse<specified::AnimateableFeature>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                     const NumberParsingOptions &) noexcept
  {
    switch (tokens.Peek().KeywordId())
    {
      case KeywordId::Contents:
      {
        tokens.DiscardIncludingWhitespace();
        return specified::AnimateableFeature {keywords::Contents {}};
      }
      case KeywordId::ScrollPosition:
      {
        tokens.DiscardIncludingWhitespace();
        return specified::AnimateableFeature {keywords::ScrollPosition {}};
      }
      default: break;
    }

    // The <custom-ident> excludes will-change, none, all, auto, scroll-position and contents.
    auto copy = tokens;
    auto name =
      css::Parse<CustomIdentifierExcluding<keywords::None, keywords::All, keywords::Auto,
                                           keywords::ScrollPosition, keywords::Contents>>(copy, state);
    if (!name)
    {
      return null;
    }

    PropertyId propertyId = PropertyIdFromName(name->Value.View());
    if (propertyId == PropertyId::WillChange)
    {
      return null;
    }

    tokens = copy;
    if (propertyId != PropertyId::Invalid && IsExposed(propertyId))
    {
      return specified::AnimateableFeature {PropertyIdentifier {propertyId}};
    }

    // Properties we don't recognise, but that are legal.
    return specified::AnimateableFeature {CustomIdentifier(krys::move(*name))};
  }
}
