/*
 * Copyright (C) 2016-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::BackgroundSizeLengths>
    Parse<specified::BackgroundSizeLengths>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                        const NumberParsingOptions &options) noexcept
  {
    auto width = css::Parse<specified::BackgroundSizeLength>(tokens, state, options);
    if (!width)
    {
      return null;
    }

    auto height = css::Parse<specified::BackgroundSizeLength>(tokens, state, options);
    // `auto auto` is `auto`.
    if (height && HoldsAlternative<keywords::Auto>(*width) && HoldsAlternative<keywords::Auto>(*height))
    {
      height = null;
    }
    return specified::BackgroundSizeLengths {.Width = krys::move(*width), .Height = krys::move(height)};
  }

  Maybe<specified::BackgroundSize>
    Parse<specified::BackgroundSize>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                 const NumberParsingOptions &options) noexcept
  {
    auto size = css::Parse<decltype(specified::BackgroundSize::Value)>(tokens, state, options);
    if (!size)
    {
      return null;
    }

    // A lone length is followed by `auto`.
    if (auto *lengths = std::get_if<specified::BackgroundSizeLengths>(&*size);
        lengths && !lengths->Height && !HoldsAlternative<keywords::Auto>(lengths->Width))
    {
      lengths->Height = specified::BackgroundSizeLength {keywords::Auto {}};
    }
    return specified::BackgroundSize {krys::move(*size)};
  }
}
