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

#include "Krystal.Web/Css/Display/Specified/Display.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordVariant.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::Display> Parse<specified::Display>::operator()(TokenRange &tokens,
                                                                  PropertyParserState &state,
                                                                  const NumberParsingOptions &) noexcept
  {
    // FIXME: The grid-lanes keyword is a temporary placeholder for now, so that we can run WPT tests.

    // Parse single keyword values
    auto copy = tokens;
    auto DisplayOf = [&](KeywordId value) -> Maybe<specified::Display>
    {
      auto keyword = FromKeywordId<specified::DisplayKeyword>(value);
      if (!keyword)
      {
        return null;
      }
      tokens = copy;
      return specified::Display {*keyword};
    };

    auto singleKeyword = parse_property::ConsumeIdent<
      // <display-box>
      KeywordId::Contents, KeywordId::None,
      // <display-internal>
      KeywordId::TableCaption, KeywordId::TableCell, KeywordId::TableColumnGroup, KeywordId::TableColumn,
      KeywordId::TableHeaderGroup, KeywordId::TableFooterGroup, KeywordId::TableRow, KeywordId::TableRowGroup,
      KeywordId::RubyBase, KeywordId::RubyText,
      // <display-legacy>
      KeywordId::InlineBlock, KeywordId::InlineFlex, KeywordId::InlineGrid, KeywordId::InlineGridLanes,
      KeywordId::InlineTable,
      // No layout support for the full <display-listitem> syntax, so treat it as <display-legacy>
      KeywordId::ListItem>(copy);

    auto AllowsValue = [&](KeywordId value)
    {
      bool isRuby = value == KeywordId::RubyBase || value == KeywordId::RubyText
                    || value == KeywordId::BlockRuby || value == KeywordId::Ruby;
      return !isRuby || IsUASheetBehavior(state.Context.Mode);
    };

    if (singleKeyword)
    {
      return AllowsValue(*singleKeyword) ? DisplayOf(*singleKeyword) : null;
    }

    // Empty value, stop parsing
    if (copy.IsAtEnd())
    {
      return null;
    }

    KeywordId nextKeywordId = copy.Peek().KeywordId();

    // Parse [ <display-outside> || <display-inside> ]
    Maybe<KeywordId> parsedDisplayOutside;
    Maybe<KeywordId> parsedDisplayInside;
    while (!copy.IsAtEnd())
    {
      nextKeywordId = copy.Peek().KeywordId();
      switch (nextKeywordId)
      {
        // <display-outside>
        case KeywordId::Block:
        case KeywordId::Inline:
        {
          if (parsedDisplayOutside)
          {
            return null;
          }

          parsedDisplayOutside = nextKeywordId;
          break;
        }
        // <display-inside>
        case KeywordId::GridLanes:
        {
          KRYS_FALLTHROUGH;
        }
        case KeywordId::Flex:
        case KeywordId::Flow:
        case KeywordId::FlowRoot:
        case KeywordId::Grid:
        case KeywordId::Table:
        case KeywordId::Ruby:
        {
          if (parsedDisplayInside)
          {
            return null;
          }

          parsedDisplayInside = nextKeywordId;
          break;
        }
        default:
        {
          return null;
        }
      }

      parse_property::DiscardIdent(copy);
    }

    // Set defaults when one of the two values are unspecified
    KeywordId displayInside = parsedDisplayInside.value_or(KeywordId::Flow);

    auto SelectShortValue = [&]() -> KeywordId
    {
      if (!parsedDisplayOutside || *parsedDisplayOutside == KeywordId::Inline)
      {
        if (displayInside == KeywordId::Ruby)
        {
          return KeywordId::Ruby;
        }
      }

      if (!parsedDisplayOutside || *parsedDisplayOutside == KeywordId::Block)
      {
        // Alias display: flow to display: block
        if (displayInside == KeywordId::Flow)
        {
          return KeywordId::Block;
        }

        if (displayInside == KeywordId::Ruby)
        {
          return KeywordId::BlockRuby;
        }

        return displayInside;
      }

      // Convert `display: inline <display-inside>` to the equivalent short value
      switch (displayInside)
      {
        case KeywordId::Flex:
        {
          return KeywordId::InlineFlex;
        }
        case KeywordId::Flow:
        {
          return KeywordId::Inline;
        }
        case KeywordId::FlowRoot:
        {
          return KeywordId::InlineBlock;
        }
        case KeywordId::Grid:
        {
          return KeywordId::InlineGrid;
        }
        case KeywordId::GridLanes:
        {
          return KeywordId::InlineGridLanes;
        }
        case KeywordId::Table:
        {
          return KeywordId::InlineTable;
        }
        default:
        {
          krys_debug_assert(false);
          return KeywordId::Inline;
        }
      }
    };

    auto shortValue = SelectShortValue();
    if (!AllowsValue(shortValue))
    {
      return null;
    }

    return DisplayOf(shortValue);
  }
}
