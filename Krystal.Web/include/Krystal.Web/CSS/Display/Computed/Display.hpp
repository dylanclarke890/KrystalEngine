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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css::computed
{
  /// @brief A box's display type: its outer and inner display, or a legacy or box-suppressing keyword.
  /// @see https://drafts.csswg.org/css-display-4/#propdef-display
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

  consteval auto EnumKeywords(Display) noexcept
  {
    return KeywordTable<Display>({
      {Display::Inline, KeywordId::Inline},
      {Display::Block, KeywordId::Block},
      {Display::ListItem, KeywordId::ListItem},
      {Display::InlineBlock, KeywordId::InlineBlock},
      {Display::Table, KeywordId::Table},
      {Display::InlineTable, KeywordId::InlineTable},
      {Display::TableRowGroup, KeywordId::TableRowGroup},
      {Display::TableHeaderGroup, KeywordId::TableHeaderGroup},
      {Display::TableFooterGroup, KeywordId::TableFooterGroup},
      {Display::TableRow, KeywordId::TableRow},
      {Display::TableColumnGroup, KeywordId::TableColumnGroup},
      {Display::TableColumn, KeywordId::TableColumn},
      {Display::TableCell, KeywordId::TableCell},
      {Display::TableCaption, KeywordId::TableCaption},
      {Display::Flex, KeywordId::Flex},
      {Display::InlineFlex, KeywordId::InlineFlex},
      {Display::Contents, KeywordId::Contents},
      {Display::Grid, KeywordId::Grid},
      {Display::InlineGrid, KeywordId::InlineGrid},
      {Display::GridLanes, KeywordId::GridLanes},
      {Display::InlineGridLanes, KeywordId::InlineGridLanes},
      {Display::FlowRoot, KeywordId::FlowRoot},
      {Display::Ruby, KeywordId::Ruby},
      {Display::RubyBlock, KeywordId::BlockRuby},
      {Display::RubyBase, KeywordId::RubyBase},
      {Display::RubyAnnotation, KeywordId::RubyText},
      {Display::None, KeywordId::None},
    });
  }

  // What kinds of box a `display` value generates.
  /// @see https://drafts.csswg.org/css-display-3/#the-display-properties

  /// @brief Whether @p display generates a box: it isn't `none` or `contents`.
  KRYS_NODISCARD constexpr bool GeneratesBox(Display display) noexcept
  {
    return display != Display::None && display != Display::Contents;
  }

  /// @brief Whether @p display is inline-level.
  KRYS_NODISCARD constexpr bool IsInlineType(Display display) noexcept
  {
    switch (display)
    {
      case Display::Inline:
      case Display::InlineBlock:
      case Display::InlineFlex:
      case Display::InlineGrid:
      case Display::InlineGridLanes:
      case Display::InlineTable:
      case Display::Ruby:
      case Display::RubyBase:
      case Display::RubyAnnotation:  return true;
      default:                       return false;
    }
  }

  /// @brief Whether @p display is block-level.
  KRYS_NODISCARD constexpr bool IsBlockType(Display display) noexcept
  {
    switch (display)
    {
      case Display::Block:
      case Display::Flex:
      case Display::FlowRoot:
      case Display::Grid:
      case Display::GridLanes:
      case Display::ListItem:
      case Display::Table:
      case Display::RubyBlock: return true;
      default:                 return false;
    }
  }

  /// @brief Whether @p display makes a flex or grid (or grid lanes) container.
  KRYS_NODISCARD constexpr bool IsFlexOrGridContainer(Display display) noexcept
  {
    switch (display)
    {
      case Display::Flex:
      case Display::InlineFlex:
      case Display::Grid:
      case Display::InlineGrid:
      case Display::GridLanes:
      case Display::InlineGridLanes: return true;
      default:                       return false;
    }
  }

  /// @brief Whether @p display makes a box that regions can flow through.
  KRYS_NODISCARD constexpr bool IsRegionType(Display display) noexcept
  {
    return display == Display::Block || display == Display::InlineBlock || display == Display::TableCell
           || display == Display::TableCaption || display == Display::ListItem;
  }

  /// @brief Whether @p display makes a table or a part of one.
  KRYS_NODISCARD constexpr bool IsTableOrTablePart(Display display) noexcept
  {
    switch (display)
    {
      case Display::Table:
      case Display::InlineTable:
      case Display::TableCell:
      case Display::TableCaption:
      case Display::TableRowGroup:
      case Display::TableHeaderGroup:
      case Display::TableFooterGroup:
      case Display::TableRow:
      case Display::TableColumnGroup:
      case Display::TableColumn:      return true;
      default:                        return false;
    }
  }

  /// @brief Whether @p display makes an internal table box: a part of a table other than its caption.
  /// @see https://drafts.csswg.org/css-display-3/#internal-table-box
  KRYS_NODISCARD constexpr bool IsInternalTableBox(Display display) noexcept
  {
    return IsTableOrTablePart(display) && display != Display::Table && display != Display::InlineTable
           && display != Display::TableCaption;
  }

  /// @brief Whether @p display makes a ruby container or an internal ruby box.
  KRYS_NODISCARD constexpr bool IsRubyContainerOrInternalRubyBox(Display display) noexcept
  {
    return display == Display::Ruby || display == Display::RubyBase || display == Display::RubyAnnotation;
  }

  /// @brief Whether @p display makes a block container.
  /// @see https://drafts.csswg.org/css-display-3/#block-container
  KRYS_NODISCARD constexpr bool GeneratesBlockContainer(Display display) noexcept
  {
    return display == Display::Block || display == Display::InlineBlock || display == Display::FlowRoot
           || display == Display::ListItem || display == Display::TableCell
           || display == Display::TableCaption;
  }

  /// @brief The block-level display type @p display blockifies to.
  /// @see https://drafts.csswg.org/css-display-4/#blockify
  KRYS_NODISCARD constexpr Display Blockify(Display display) noexcept
  {
    switch (display)
    {
      case Display::InlineTable:     return Display::Table;
      case Display::InlineFlex:      return Display::Flex;
      case Display::InlineGrid:      return Display::Grid;
      case Display::InlineGridLanes: return Display::GridLanes;
      case Display::Ruby:            return Display::RubyBlock;
      case Display::None:
      case Display::Contents:        return display;
      default:                       return IsBlockType(display) ? display : Display::Block;
    }
  }

  /// @brief The inline-level display type @p display inlinifies to.
  /// @see https://drafts.csswg.org/css-display-4/#inlinify
  KRYS_NODISCARD constexpr Display Inlinify(Display display) noexcept
  {
    switch (display)
    {
      case Display::Block:     return Display::InlineBlock;
      case Display::Table:     return Display::InlineTable;
      case Display::Flex:      return Display::InlineFlex;
      case Display::Grid:      return Display::InlineGrid;
      case Display::GridLanes: return Display::InlineGridLanes;
      case Display::RubyBlock: return Display::Ruby;
      case Display::None:
      case Display::Contents:  return display;
      // FIXME: `flow-root` should become `inline-block`, and the parts of tables shouldn't change.
      default:                 return IsInlineType(display) ? display : Display::Inline;
    }
  }

  KRYS_NODISCARD constexpr Display InitialDisplay() noexcept
  {
    return Display::Inline;
  }
}

namespace krys::web::css::traits
{
  /// @brief Discrete, except that `none` holds only at its own end.
  /// @see https://drafts.csswg.org/css-display-4/#display-animation
  template <>
  struct Blend<computed::Display>
  {
    constexpr static bool HasOwnDiscreteSteps = true;

    KRYS_NODISCARD static bool CanBlend(computed::Display, computed::Display) noexcept
    {
      return false;
    }

    KRYS_NODISCARD computed::Display operator()(computed::Display from, computed::Display to,
                                                const BlendingContext &context) noexcept;
  };
}
