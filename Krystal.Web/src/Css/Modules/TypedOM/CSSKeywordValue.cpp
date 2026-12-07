/*
 * Copyright (C) 2021 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials
 *    provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER “AS IS” AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/TypedOM/CSSKeywordValue.hpp"
#include "Krystal.Web/Css/Internals/KeywordLookup.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Markup.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenBuilder.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParser.hpp"

namespace krys::web
{
  Ref<CSSKeywordValue> CSSKeywordValue::RectifyKeywordish(CSSKeywordish keywordish) noexcept
  {
    // https://drafts.css-houdini.org/css-typed-om/#rectify-a-keywordish-value
    return krys::SwitchOn(
      keywordish, [](const CSSOMString &string) { return AdoptRef(*new CSSKeywordValue(string)); },
      [](RefPtr<CSSKeywordValue> &value) -> Ref<CSSKeywordValue>
      {
        krys_assert(value);
        return krys::move(value);
      });
  }

  ExceptionOr<Ref<CSSKeywordValue>> CSSKeywordValue::Create(const CSSOMString &value) noexcept
  {
    if (value.empty())
    {
      return Exception {ExceptionCode::TypeError};
    }

    return AdoptRef(*new CSSKeywordValue(value));
  }

  ExceptionOr<void> CSSKeywordValue::SetValue(const CSSOMString &value) noexcept
  {
    if (value.empty())
    {
      return Exception {ExceptionCode::TypeError};
    }

    _value = value;
    return {};
  }

  void CSSKeywordValue::Serialise(StringBuilder &builder, EnumSet<SerialisationArguments>) const noexcept
  {
    // https://drafts.css-houdini.org/css-typed-om/#keywordvalue-serialization
    css::SerialiseIdentifier(_value, builder);
  }

  Maybe<css::Property> CSSKeywordValue::ToDeclaration(css::PropertyId property) const noexcept
  {
    css::TokenBuilder tokens;
    tokens.AppendIdent(_value);
    return css::PropertyParser::ParseStylePropertyLonghand(property, tokens.Range(),
                                                           css::StrictParserContext());
  }
}
