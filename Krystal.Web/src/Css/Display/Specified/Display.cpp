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
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::Display> Parse<specified::Display>::operator()(TokenRange &tokens,
                                                                  PropertyParserState &state,
                                                                  const NumberParsingOptions &) noexcept
  {
    // FIXME: The grid-lanes keyword is a temporary placeholder for now, so that we can run WPT tests.

    // Parse single keyword values
    auto copy = tokens;
    auto DisplayOf = [&](ValueId value) -> Maybe<specified::Display>
    {
      auto keyword = FromValueId<specified::DisplayKeyword>(value);
      if (!keyword)
      {
        return null;
      }
      tokens = copy;
      return specified::Display {*keyword};
    };

    auto singleKeyword = parse_property::ConsumeIdent<
      // <display-box>
      ValueId::Contents, ValueId::None,
      // <display-internal>
      ValueId::TableCaption, ValueId::TableCell, ValueId::TableColumnGroup, ValueId::TableColumn,
      ValueId::TableHeaderGroup, ValueId::TableFooterGroup, ValueId::TableRow, ValueId::TableRowGroup,
      ValueId::RubyBase, ValueId::RubyText,
      // <display-legacy>
      ValueId::InlineBlock, ValueId::InlineFlex, ValueId::InlineGrid, ValueId::InlineGridLanes,
      ValueId::InlineTable,
      // No layout support for the full <display-listitem> syntax, so treat it as <display-legacy>
      ValueId::ListItem>(copy);

    auto AllowsValue = [&](ValueId value)
    {
      bool isRuby = value == ValueId::RubyBase || value == ValueId::RubyText || value == ValueId::BlockRuby
                    || value == ValueId::Ruby;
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

    ValueId nextValueId = copy.Peek().ValueId();

    // Parse [ <display-outside> || <display-inside> ]
    Maybe<ValueId> parsedDisplayOutside;
    Maybe<ValueId> parsedDisplayInside;
    while (!copy.IsAtEnd())
    {
      nextValueId = copy.Peek().ValueId();
      switch (nextValueId)
      {
        // <display-outside>
        case ValueId::Block:
        case ValueId::Inline:
        {
          if (parsedDisplayOutside)
          {
            return null;
          }

          parsedDisplayOutside = nextValueId;
          break;
        }
        // <display-inside>
        case ValueId::GridLanes:
        {
          KRYS_FALLTHROUGH;
        }
        case ValueId::Flex:
        case ValueId::Flow:
        case ValueId::FlowRoot:
        case ValueId::Grid:
        case ValueId::Table:
        case ValueId::Ruby:
        {
          if (parsedDisplayInside)
          {
            return null;
          }

          parsedDisplayInside = nextValueId;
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
    ValueId displayInside = parsedDisplayInside.value_or(ValueId::Flow);

    auto SelectShortValue = [&]() -> ValueId
    {
      if (!parsedDisplayOutside || *parsedDisplayOutside == ValueId::Inline)
      {
        if (displayInside == ValueId::Ruby)
        {
          return ValueId::Ruby;
        }
      }

      if (!parsedDisplayOutside || *parsedDisplayOutside == ValueId::Block)
      {
        // Alias display: flow to display: block
        if (displayInside == ValueId::Flow)
        {
          return ValueId::Block;
        }

        if (displayInside == ValueId::Ruby)
        {
          return ValueId::BlockRuby;
        }

        return displayInside;
      }

      // Convert `display: inline <display-inside>` to the equivalent short value
      switch (displayInside)
      {
        case ValueId::Flex:
        {
          return ValueId::InlineFlex;
        }
        case ValueId::Flow:
        {
          return ValueId::Inline;
        }
        case ValueId::FlowRoot:
        {
          return ValueId::InlineBlock;
        }
        case ValueId::Grid:
        {
          return ValueId::InlineGrid;
        }
        case ValueId::GridLanes:
        {
          return ValueId::InlineGridLanes;
        }
        case ValueId::Table:
        {
          return ValueId::InlineTable;
        }
        default:
        {
          krys_debug_assert(false);
          return ValueId::Inline;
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
