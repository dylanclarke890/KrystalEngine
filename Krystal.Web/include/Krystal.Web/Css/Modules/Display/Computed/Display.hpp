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

#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief A box's display type: its outer and inner display, or a legacy or box-suppressing keyword.
  // <'display'> = [ <display-outside> || <display-inside> ] | <display-listitem> | <display-internal> |
  // <display-box> | <display-legacy>
  // https://drafts.csswg.org/css-display-4/#propdef-display
  enum class Display : uint8
  {
    Inline,
    Block,
    ListItem,
    InlineBlock,
    Table,
    InlineTable,
    TableRowGroup,
    TableHeaderGroup,
    TableFooterGroup,
    TableRow,
    TableColumnGroup,
    TableColumn,
    TableCell,
    TableCaption,
    Flex,
    InlineFlex,
    Contents,
    Grid,
    InlineGrid,
    GridLanes,
    InlineGridLanes,
    FlowRoot,
    Ruby,
    RubyBlock,
    RubyBase,
    RubyAnnotation,
    None,
  };

  consteval Display MaxEnumValue(Display) noexcept
  {
    return Display::None;
  }
}

namespace krys::web
{
  KRYS_NODISCARD constexpr css::ValueId ToValueId(css::computed::Display e) noexcept
  {
    switch (e)
    {
      case css::computed::Display::Inline:           return css::ValueId::Inline;
      case css::computed::Display::Block:            return css::ValueId::Block;
      case css::computed::Display::ListItem:         return css::ValueId::ListItem;
      case css::computed::Display::InlineBlock:      return css::ValueId::InlineBlock;
      case css::computed::Display::Table:            return css::ValueId::Table;
      case css::computed::Display::InlineTable:      return css::ValueId::InlineTable;
      case css::computed::Display::TableRowGroup:    return css::ValueId::TableRowGroup;
      case css::computed::Display::TableHeaderGroup: return css::ValueId::TableHeaderGroup;
      case css::computed::Display::TableFooterGroup: return css::ValueId::TableFooterGroup;
      case css::computed::Display::TableRow:         return css::ValueId::TableRow;
      case css::computed::Display::TableColumnGroup: return css::ValueId::TableColumnGroup;
      case css::computed::Display::TableColumn:      return css::ValueId::TableColumn;
      case css::computed::Display::TableCell:        return css::ValueId::TableCell;
      case css::computed::Display::TableCaption:     return css::ValueId::TableCaption;
      case css::computed::Display::Flex:             return css::ValueId::Flex;
      case css::computed::Display::InlineFlex:       return css::ValueId::InlineFlex;
      case css::computed::Display::Grid:             return css::ValueId::Grid;
      case css::computed::Display::InlineGrid:       return css::ValueId::InlineGrid;
      case css::computed::Display::GridLanes:        return css::ValueId::GridLanes;
      case css::computed::Display::InlineGridLanes:  return css::ValueId::InlineGridLanes;
      case css::computed::Display::None:             return css::ValueId::None;
      case css::computed::Display::Contents:         return css::ValueId::Contents;
      case css::computed::Display::FlowRoot:         return css::ValueId::FlowRoot;
      case css::computed::Display::Ruby:             return css::ValueId::Ruby;
      case css::computed::Display::RubyBlock:        return css::ValueId::BlockRuby;
      case css::computed::Display::RubyBase:         return css::ValueId::RubyBase;
      case css::computed::Display::RubyAnnotation:   return css::ValueId::RubyText;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }

  template <>
  KRYS_NODISCARD constexpr css::computed::Display FromValueId(css::ValueId valueID) noexcept
  {
    switch (valueID)
    {
      case css::ValueId::Inline:           return css::computed::Display::Inline;
      case css::ValueId::Block:            return css::computed::Display::Block;
      case css::ValueId::ListItem:         return css::computed::Display::ListItem;
      case css::ValueId::InlineBlock:      return css::computed::Display::InlineBlock;
      case css::ValueId::Table:            return css::computed::Display::Table;
      case css::ValueId::InlineTable:      return css::computed::Display::InlineTable;
      case css::ValueId::TableRowGroup:    return css::computed::Display::TableRowGroup;
      case css::ValueId::TableHeaderGroup: return css::computed::Display::TableHeaderGroup;
      case css::ValueId::TableFooterGroup: return css::computed::Display::TableFooterGroup;
      case css::ValueId::TableRow:         return css::computed::Display::TableRow;
      case css::ValueId::TableColumnGroup: return css::computed::Display::TableColumnGroup;
      case css::ValueId::TableColumn:      return css::computed::Display::TableColumn;
      case css::ValueId::TableCell:        return css::computed::Display::TableCell;
      case css::ValueId::TableCaption:     return css::computed::Display::TableCaption;
      case css::ValueId::Flex:             return css::computed::Display::Flex;
      case css::ValueId::InlineFlex:       return css::computed::Display::InlineFlex;
      case css::ValueId::Grid:             return css::computed::Display::Grid;
      case css::ValueId::InlineGrid:       return css::computed::Display::InlineGrid;
      case css::ValueId::GridLanes:        return css::computed::Display::GridLanes;
      case css::ValueId::InlineGridLanes:  return css::computed::Display::InlineGridLanes;
      case css::ValueId::None:             return css::computed::Display::None;
      case css::ValueId::Contents:         return css::computed::Display::Contents;
      case css::ValueId::FlowRoot:         return css::computed::Display::FlowRoot;
      case css::ValueId::Ruby:             return css::computed::Display::Ruby;
      case css::ValueId::BlockRuby:        return css::computed::Display::RubyBlock;
      case css::ValueId::RubyBase:         return css::computed::Display::RubyBase;
      case css::ValueId::RubyText:         return css::computed::Display::RubyAnnotation;
      default:                             break;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::computed::Display::Inline;
  }
}
