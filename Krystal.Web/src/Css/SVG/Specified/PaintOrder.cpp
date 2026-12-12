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

#include "Krystal.Web/Css/SVG/Specified/PaintOrder.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::PaintOrder> Parse<specified::PaintOrder>::operator()(TokenRange &tokens,
                                                                        PropertyParserState &,
                                                                        const NumberParsingOptions &) noexcept
  {
    using specified::PaintOrder;
    if (parse_property::ConsumeIdent<KeywordId::Normal>(tokens))
    {
      return PaintOrder {keywords::Normal {}};
    }

    auto copy = tokens;
    // The order matters, so the keywords are kept as given.
    SmallList<KeywordId, 3uz> order;
    while (!copy.IsAtEnd())
    {
      auto id = parse_property::ConsumeIdent<KeywordId::Fill, KeywordId::Stroke, KeywordId::Markers>(copy);
      if (!id)
      {
        return null;
      }
      for (auto seen : order)
      {
        if (seen == *id)
        {
          return null;
        }
      }
      order.push_back(*id);
    }
    if (order.empty())
    {
      return null;
    }

    auto keyword = [](KeywordId id) -> specified::PaintOrderKeyword
    {
      switch (id)
      {
        case KeywordId::Fill:   return keywords::Fill {};
        case KeywordId::Stroke: return keywords::Stroke {};
        default:                return keywords::Markers {};
      }
    };

    // The second is kept only when it isn't the one that follows the first by default.
    specified::PaintOrderKeywords paintOrder {.First = keyword(order[0])};
    if (order.size() > 1uz
        && (order[0] == KeywordId::Markers ? order[1] == KeywordId::Stroke : order[1] == KeywordId::Markers))
    {
      paintOrder.Second = keyword(order[1]);
    }
    tokens = copy;
    return PaintOrder {krys::move(paintOrder)};
  }
}
