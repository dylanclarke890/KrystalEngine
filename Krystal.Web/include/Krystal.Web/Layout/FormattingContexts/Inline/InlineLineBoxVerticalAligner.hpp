/*
 * Copyright (C) 2021 Apple Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include <algorithm>

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineFormattingUtils.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineLineBox.hpp"

namespace krys::web::layout
{
  class InlineFormattingContext;
  class InlineLayoutState;

  /// @brief Computes the height of a line box and vertically aligns its inline level boxes.
  class LineBoxVerticalAligner
  {
    friend class RubyFormattingContext;

    struct LineBoxAlignmentContent
    {
      struct TopAndBottomAlignedMaximumHeight
      {
        Maybe<InlineLayoutUnit> Top;
        Maybe<InlineLayoutUnit> Bottom;
      };

      InlineLayoutUnit NonLineBoxRelativeAlignedMaximumHeight {0};
      TopAndBottomAlignedMaximumHeight TopAndBottomAlignedMaximumHeightValue {};
      bool HasTextEmphasis {false};

      KRYS_NODISCARD InlineLayoutUnit Height() const noexcept
      {
        return std::max({NonLineBoxRelativeAlignedMaximumHeight,
                         TopAndBottomAlignedMaximumHeightValue.Top.value_or(0.f),
                         TopAndBottomAlignedMaximumHeightValue.Bottom.value_or(0.f)});
      }
    };

    enum class IsInlineLevelBoxAlignment : bool
    {
      No,
      Yes,
    };

  private:
    const InlineFormattingContext &_inlineFormattingContext;

  public:
    explicit LineBoxVerticalAligner(const InlineFormattingContext &inlineFormattingContext) noexcept;

    KRYS_NODISCARD InlineLayoutUnit ComputeLogicalHeightAndAlign(LineBox &lineBox) const noexcept;

  private:
    KRYS_NODISCARD static InlineLayoutUnit SimplifiedVerticalAlignment(LineBox &lineBox) noexcept;

    KRYS_NODISCARD LineBoxAlignmentContent ComputeLineBoxLogicalHeight(LineBox &lineBox) const noexcept;

    void ComputeRootInlineBoxVerticalPosition(
      LineBox &lineBox, const LineBoxAlignmentContent &lineBoxAlignmentContent) const noexcept;

    void AlignInlineLevelBoxes(LineBox &lineBox, InlineLayoutUnit lineBoxLogicalHeight) const noexcept;

    KRYS_NODISCARD static InlineLayoutUnit
      AdjustForAnnotationIfNeeded(LineBox &lineBox, InlineLayoutUnit lineBoxHeight) noexcept;

    KRYS_NODISCARD Maybe<InlineLevelBox::AscentAndDescent>
      LayoutBoundsForInlineBoxSubtree(const LineBox::InlineLevelBoxList &nonRootInlineLevelBoxes,
                                      size_t inlineBoxIndex) const noexcept;

    KRYS_NODISCARD static InlineLayoutUnit LogicalTopOffsetFromParentBaseline(
      const InlineLevelBox &inlineLevelBox, const InlineLevelBox &parentInlineBox,
      IsInlineLevelBoxAlignment isInlineLevelBoxAlignment = IsInlineLevelBoxAlignment::No) noexcept;

    KRYS_NODISCARD const InlineFormattingUtils &FormattingUtils() const noexcept;

    KRYS_NODISCARD const InlineFormattingContext &GetFormattingContext() const noexcept
    {
      return _inlineFormattingContext;
    }

    KRYS_NODISCARD const ElementBox &RootBox() const noexcept;

    KRYS_NODISCARD const InlineLayoutState &GetLayoutState() const noexcept;
  };
}
