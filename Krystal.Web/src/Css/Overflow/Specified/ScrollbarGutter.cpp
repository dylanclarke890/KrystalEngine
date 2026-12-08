/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Overflow/Specified/ScrollbarGutter.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::ScrollbarGutter>
    Parse<specified::ScrollbarGutter>::operator()(TokenRange &tokens, PropertyParserState &,
                                                  const NumberParsingOptions &) noexcept
  {
    using specified::ScrollbarGutter;

    if (parse_property::ConsumeIdent<ValueId::Auto>(tokens))
    {
      return ScrollbarGutter {keywords::Auto {}};
    }

    auto copy = tokens;
    bool bothEdges = parse_property::ConsumeIdent<ValueId::BothEdges>(copy).has_value();
    if (!parse_property::ConsumeIdent<ValueId::Stable>(copy))
    {
      return null;
    }
    bothEdges = bothEdges || parse_property::ConsumeIdent<ValueId::BothEdges>(copy).has_value();

    tokens = copy;
    if (!bothEdges)
    {
      return ScrollbarGutter {keywords::Stable {}};
    }
    return ScrollbarGutter {CreateSpaceSeparated(keywords::Stable {}, keywords::BothEdges {})};
  }
}
