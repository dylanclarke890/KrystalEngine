/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/CSSOM/Markup.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::traits
{
  // MARK: - Serialisation

  void Serialise<css::specified::Url>::operator()(StringBuilder &builder,
                                                  const css::specified::Url &value) noexcept
  {
    // https://drafts.csswg.org/cssom/#serialize-a-url

    builder.Append(ToLower(ValueId::Url));
    builder.Append(u8'(');

    SerialiseString(value.Specified, builder);

    if (value.Modifiers.CrossOrigin)
    {
      builder.Append(u8' ');
      css::Serialise(builder, *value.Modifiers.CrossOrigin);
    }
    if (value.Modifiers.Integrity)
    {
      builder.Append(u8' ');
      css::Serialise(builder, *value.Modifiers.Integrity);
    }
    if (value.Modifiers.ReferrerPolicy)
    {
      builder.Append(u8' ');
      css::Serialise(builder, *value.Modifiers.ReferrerPolicy);
    }

    builder.Append(u8')');
  }
}

namespace krys::web::css::parse_property
{
  // <url> = <url()> | <src()>
  // <url()> = url( <string> <url-modifier>* ) | <url-token>
  // <src()> = src( <string> <url-modifier>* )
  // https://drafts.csswg.org/css-values-4/#urls
  // FIXME: Support src().
  Maybe<specified::Url> ConsumeUrl(TokenRange &tokens, PropertyParserState &state,
                                   AllowedUrlModifiers allowed) noexcept
  {
    auto copy = tokens;
    if (copy.Peek().Type() == TokenType::Url)
    {
      auto url = specified::CompleteUrl(CSSOMString {copy.ConsumeIncludingWhitespace().IdentCodePoints()},
                                        state.Context);
      if (url)
      {
        tokens = copy;
      }
      return url;
    }
    if (copy.Peek().FunctionId() != ValueId::Url)
    {
      return null;
    }

    auto args = ConsumeFunction(copy);
    auto string = Parse<CSSOMString>(args, state);
    auto url = string ? specified::CompleteUrl(*string, state.Context) : null;
    if (!url)
    {
      return null;
    }

    if (!args.IsAtEnd())
    {
      auto modifiers = Parse<specified::UrlModifiers>(args, state);
      if (!modifiers || !args.IsAtEnd()
          || (modifiers->CrossOrigin && !allowed.contains(AllowedUrlModifier::CrossOrigin))
          || (modifiers->Integrity && !allowed.contains(AllowedUrlModifier::Integrity))
          || (modifiers->ReferrerPolicy && !allowed.contains(AllowedUrlModifier::ReferrerPolicy)))
      {
        return null;
      }
      url->Modifiers = krys::move(*modifiers);
    }

    tokens = copy;
    return url;
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::Url> Parse<specified::Url>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                          const NumberParsingOptions &) noexcept
  {
    return parse_property::ConsumeUrl(tokens, state, {});
  }
}

namespace krys::web::css
{
  // MARK: Operations

  namespace
  {
    css::specified::Url CompleteUrl(const CSSOMString &string, const net::Url &baseUrl) noexcept
    {
      if (string.empty() || string.starts_with(u8'#'))
      {
        return css::specified::Url {.Specified = string, .Resolved = net::Url {string}, .Modifiers = {}};
      }
      if (baseUrl.IsNull() || baseUrl.IsAboutBlank())
      {
        return css::specified::Url {.Specified = string, .Resolved = net::Url {}, .Modifiers = {}};
      }
      return css::specified::Url {
        .Specified = string, .Resolved = net::Url {baseUrl, string}, .Modifiers = {}};
    }
  }
}

namespace krys::web::css::specified
{
  Maybe<Url> CompleteUrl(const CSSOMString &string, const ParserContext &context) noexcept
  {
    // Upstream also rejects non-`data:` URLs in WebVTT mode, which isn't supported.
    return css::CompleteUrl(string, context.BaseUrl);
  }
}

namespace krys::web::css::specified
{
  css::specified::Url Resolve(css::specified::Url &&url) noexcept
  {
    if (url.Resolved.IsNull())
    {
      url.Resolved = net::Url {url.Specified};
    }
    return krys::move(url);
  }
}

namespace krys::web::css::specified
{
  bool MayDependOnBaseUrl(const Url &url) noexcept
  {
    return !url.Specified.empty() && !url.Specified.starts_with(u8'#') && !url.Resolved.ProtocolIsData();
  }
}
