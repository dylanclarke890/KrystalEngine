/*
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

#include "Krystal.Web/Css/Shapes/Specified/Types/XywhFunction.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Shapes/ShapesParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::traits
{
  void Serialise<specified::Xywh>::operator()(StringBuilder &builder, const specified::Xywh &value) noexcept
  {
    // @grammar <xywh()> = xywh( <length-percentage>{2} <length-percentage [0,∞]>{2} [ round <'border-radius'> ]? )

    css::Serialise(builder, value.Location);
    builder.Append(u8" ");
    css::Serialise(builder, value.Size);
    SerialiseRound(builder, value.Radii);
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::Xywh> Parse<specified::Xywh>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                            const NumberParsingOptions &options) noexcept
  {
    auto copy = tokens;
    auto location = css::Parse<specified::Xywh::LocationType>(copy, state, options);
    if (!location)
    {
      return null;
    }
    auto size = css::Parse<specified::Xywh::SizeType>(copy, state, options);
    if (!size)
    {
      return null;
    }
    auto radii = parse_property::ConsumeRound(copy, state);
    if (!radii)
    {
      return null;
    }

    tokens = copy;
    return specified::Xywh {
      .Location = krys::move(*location), .Size = krys::move(*size), .Radii = krys::move(*radii)};
  }
}
