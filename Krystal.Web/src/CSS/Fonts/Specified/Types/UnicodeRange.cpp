/*
 * Copyright (C) 2008 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/Syntax/Parsing/UnicodeRange.hpp"
#include "Krystal.Core/Strings/HexNumber.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/UnicodeRanges.hpp"
#include "Krystal.Web/CSS/Syntax/ParserMode.hpp"
#include "Krystal.Web/CSS/Syntax/Token.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/Graphics/Fonts/FontTaggedSettings.hpp"

namespace krys::web::css::traits
{
  void Serialise<specified::UnicodeRange>::operator()(StringBuilder &builder,
                                                      const specified::UnicodeRange &value) noexcept
  {
    builder.Append(u8"U+", Hex(value.From, HexConversionMode::Lowercase));
    if (value.From != value.To)
    {
      builder.Append(u8'-', Hex(value.To, HexConversionMode::Lowercase));
    }
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::UnicodeRange>
    Parse<specified::UnicodeRange>::operator()(TokenRange &tokens, PropertyParserState &,
                                               const NumberParsingOptions &) noexcept
  {
    return parse_property::ConsumeUnicodeRangeToken(tokens);
  }
}
