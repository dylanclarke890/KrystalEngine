/*
 * Copyright (C) 2021 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/BoxLayout/Inline/Display/InlineDisplayContent.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineFormattingConstraints.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineLineBox.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineRect.hpp"
#include "Krystal.Web/BoxLayout/Inline/LineLayoutResult.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::layout
{
  struct AncestorStack;
  class BoxGeometry;
  struct DisplayBoxTree;
  class ElementBox;
  class InlineFormattingContext;
  struct IsFirstLastIndex;

  /// @brief Builds the display boxes of a line from its line layout result and line box, in visual order, and
  /// sets the geometry of the boxes on the line.
  class InlineDisplayContentBuilder
  {
  private:
    InlineFormattingContext &_formattingContext;
    const ConstraintsForInlineContent &_constraints;
    const LineBox &_lineBox;
    const inline_display::Line &_displayLine;
    SizeI _initialContaingBlockSize;
    // FIXME: This should take inline_display::Line::IsFullyTruncatedInBlockDirection() for non-prefixed
    // line-clamp.
    bool _lineIsFullyTruncatedInBlockDirection {false};
    bool _contentHasInkOverflow {false};
    bool _hasSeenTextDecoration {false};
    bool _hasSeenNestedInlineBoxesWithDifferentFontCascade {false};
    bool _hasSeenRubyBase {false};

  public:
    InlineDisplayContentBuilder(InlineFormattingContext &formattingContext,
                                const ConstraintsForInlineContent &constraints, const LineBox &lineBox,
                                const inline_display::Line &displayLine) noexcept;

    /// @param boxes An empty list to put them in, which may have room.
    KRYS_NODISCARD inline_display::Boxes Build(const LineLayoutResult &lineLayoutResult,
                                               inline_display::Boxes boxes = {}) noexcept;

  private:
    void ProcessNonBidiContent(const LineLayoutResult &lineLayoutResult,
                               inline_display::Boxes &boxes) noexcept;

    void ProcessBidiContent(const LineLayoutResult &lineLayoutResult, inline_display::Boxes &boxes) noexcept;

    void CollectInkOverflowForInlineBoxes(inline_display::Boxes &boxes) noexcept;

    void CollectInkOverflowForTextDecorations(inline_display::Boxes &boxes) noexcept;

    void AppendTextDisplayBox(const Line::Run &lineRun, const InlineRect &textRunRect,
                              inline_display::Boxes &boxes) noexcept;

    void AppendSoftLineBreakDisplayBox(const Line::Run &lineRun, const InlineRect &softLineBreakRunRect,
                                       inline_display::Boxes &boxes) noexcept;

    void AppendHardLineBreakDisplayBox(const Line::Run &lineRun, const InlineRect &lineBreakBoxRect,
                                       inline_display::Boxes &boxes) noexcept;

    void AppendAtomicInlineLevelDisplayBox(const Line::Run &lineRun, const InlineRect &borderBoxRect,
                                           inline_display::Boxes &boxes) noexcept;

    void AppendBlockLevelDisplayBox(const Line::Run &lineRun, const InlineRect &borderBoxRect,
                                    inline_display::Boxes &boxes) noexcept;

    void AppendRootInlineBoxDisplayBox(const InlineRect &rootInlineBoxVisualRect, bool lineHasContent,
                                       inline_display::Boxes &boxes) noexcept;

    void AppendInlineBoxDisplayBox(const Line::Run &lineRun, const InlineLevelBox &inlineBox,
                                   const InlineRect &inlineBoxBorderBox,
                                   inline_display::Boxes &boxes) noexcept;

    void AppendInlineDisplayBoxAtBidiBoundary(const Box &layoutBox, inline_display::Boxes &boxes) noexcept;

    void InsertRubyAnnotationBox(const Box &annotationBox, size_t insertionPosition,
                                 const InlineRect &borderBoxRect, inline_display::Boxes &boxes) noexcept;

    KRYS_NODISCARD size_t ProcessRubyBase(size_t rubyBaseStart, inline_display::Boxes &displayBoxes,
                                          List<IndexRange> &interlinearRubyColumnRangeList,
                                          List<size_t> &rubyBaseStartIndexListWithAnnotation) noexcept;

    void ProcessRubyContent(inline_display::Boxes &displayBoxes,
                            const LineLayoutResult &lineLayoutResult) noexcept;

    KRYS_NODISCARD static InlineRect MapInlineRectLogicalToVisual(const InlineRect &logicalRect,
                                                                  const InlineRect &containerLogicalRect,
                                                                  WritingMode writingMode) noexcept;

    /// @brief Takes a piece of @p inlineBox at @p logicalRect into its geometry, @p boxGeometry on its line.
    void SetInlineBoxGeometry(const Box &inlineBox, BoxGeometry &boxGeometry, const InlineRect &logicalRect,
                              bool isFirstInlineBoxFragment) noexcept;

    void AdjustVisualGeometryForDisplayBox(
      size_t displayBoxNodeIndex, InlineLayoutUnit &contentLineRightEdge, InlineLayoutUnit lineBoxLogicalTop,
      const DisplayBoxTree &displayBoxTree, inline_display::Boxes &boxes,
      const HashMap<const Box *, IsFirstLastIndex> &isFirstLastIndexesMap) noexcept;

    KRYS_NODISCARD size_t EnsureDisplayBoxForContainer(const ElementBox &elementBox,
                                                       DisplayBoxTree &displayBoxTree,
                                                       AncestorStack &ancestorStack,
                                                       inline_display::Boxes &boxes) noexcept;

    static void SetLogicalLeft(inline_display::Box &box, InlineLayoutUnit logicalLeft,
                               WritingMode writingMode) noexcept;

    void SetGeometryForBlockLevelOutOfFlowBoxes(const List<size_t> &indexList, const Line::RunList &lineRuns,
                                                const List<int32> &visualOrderList = {}) noexcept;

    /// @brief The top of the out-of-flow boxes on the line that come before its content.
    KRYS_NODISCARD LayoutUnit OutOfFlowBoxTop() const noexcept;

    /// @brief How far below the line's top the margins of the blocks before it reach, which are left if it
    /// has no content to take them up.
    KRYS_NODISCARD LayoutUnit MarginBefore() const noexcept;

    KRYS_NODISCARD bool IsLineFullyTruncatedInBlockDirection() const noexcept
    {
      return _lineIsFullyTruncatedInBlockDirection;
    }

    KRYS_NODISCARD bool IsFirstFormattedLine() const noexcept
    {
      return GetLineBox().IsFirstFormattedLine();
    }

    KRYS_NODISCARD const LineBox &GetLineBox() const noexcept
    {
      return _lineBox;
    }

    KRYS_NODISCARD size_t LineIndex() const noexcept
    {
      return GetLineBox().LineIndex();
    }

    KRYS_NODISCARD const ConstraintsForInlineContent &GetConstraints() const noexcept
    {
      return _constraints;
    }

    KRYS_NODISCARD const ElementBox &Root() const noexcept;

    KRYS_NODISCARD InlineRect LogicalRectForInlineBoxOnBlockLine(
      const Box &inlineBox, const LineLayoutResult &lineLayoutResult) const noexcept;

    KRYS_NODISCARD InlineFormattingContext &GetFormattingContext() noexcept
    {
      return _formattingContext;
    }

    KRYS_NODISCARD const InlineFormattingContext &GetFormattingContext() const noexcept
    {
      return _formattingContext;
    }
  };
}
