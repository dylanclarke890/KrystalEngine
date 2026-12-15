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

#include "Krystal.Web/CSS/Content/Specified/Content.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Parsing/Ident.hpp"
#include "Krystal.Web/CSS/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::Content> Parse<specified::Content>::operator()(TokenRange &tokens,
                                                                  PropertyParserState &state,
                                                                  const NumberParsingOptions &) noexcept
  {
    using specified::Content;
    if (parse_property::ConsumeIdent<KeywordId::Normal>(tokens))
    {
      return Content {keywords::Normal {}};
    }
    if (parse_property::ConsumeIdent<KeywordId::None>(tokens))
    {
      return Content {keywords::None {}};
    }

    auto copy = tokens;
    specified::ContentList content;
    do
    {
      auto item = css::Parse<specified::ContentItem>(copy, state);
      if (!item)
      {
        return null;
      }
      content.Items->push_back(krys::move(*item));
    } while (!copy.IsAtEnd() && !(copy.Peek().Type() == TokenType::Delim && copy.Peek().Delimiter() == U'/'));

    if (parse_property::ConsumeSlash(copy))
    {
      auto &altText = content.AltText.emplace();
      do
      {
        auto item = css::Parse<specified::AltTextItem>(copy, state);
        if (!item)
        {
          return null;
        }
        altText->push_back(krys::move(*item));
      } while (!copy.IsAtEnd());
    }

    tokens = copy;
    return Content {krys::move(content)};
  }
}
