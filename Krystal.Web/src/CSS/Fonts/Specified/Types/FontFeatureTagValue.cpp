/*
 * Copyright (C) 2016 The Chromium Authors. All rights reserved
 * Copyright (C) 2021 Metrological Group B.V.
 * Copyright (C) 2021 Igalia S.L.
 * Copyright (C) 2023-2024 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontFeatureSettings.hpp"
#include "Krystal.Web/CSS/Syntax/ParserMode.hpp"
#include "Krystal.Web/CSS/Syntax/Parsing/UnicodeRange.hpp"
#include "Krystal.Web/CSS/Syntax/Token.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/Graphics/Fonts/FontTaggedSettings.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::FontFeatureTagValue>
    Parse<specified::FontFeatureTagValue>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                      const NumberParsingOptions &options) noexcept
  {
    auto tag = css::Parse<specified::FontOpentypeTag>(tokens, state, options);
    if (!tag)
    {
      return null;
    }

    specified::FontFeatureTagValue feature {.Tag = krys::move(*tag)};
    if (css::Parse<keywords::Off>(tokens, state, options))
    {
      feature.Value = specified::Integer<NonNegative> {specified::Integer<NonNegative>::Literal {0}};
    }
    else if (!css::Parse<keywords::On>(tokens, state, options))
    {
      // 1 is the default, so it's left out.
      auto value = css::Parse<specified::Integer<NonNegative>>(tokens, state, options);
      if (auto literal = value ? value->GetLiteral() : null; !literal || literal->Value != 1)
      {
        feature.Value = krys::move(value);
      }
    }
    return feature;
  }
}
