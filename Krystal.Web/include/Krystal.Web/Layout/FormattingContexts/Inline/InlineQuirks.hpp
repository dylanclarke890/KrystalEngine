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
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineLine.hpp"
#include "Krystal.Web/Layout/LayoutUnits.hpp"

namespace krys::web::layout
{
  class InlineFormattingContext;
  class InlineLevelBox;
  class LineBox;

  /// @brief The quirks mode behaviours of inline layout.
  class InlineQuirks
  {
  private:
    const InlineFormattingContext &_inlineFormattingContext;

  public:
    explicit InlineQuirks(const InlineFormattingContext &inlineFormattingContext) noexcept;

    KRYS_NODISCARD static bool TrailingNonBreakingSpaceNeedsAdjustment(bool isInIntrinsicWidthMode,
                                                                       bool lineHasOverflow) noexcept;

    KRYS_NODISCARD InlineLayoutUnit InitialLineHeight() const noexcept;

    KRYS_NODISCARD bool InlineBoxAffectsLineBox(const InlineLevelBox &inlineLevelBox) const noexcept;

    KRYS_NODISCARD static bool LineBreakBoxAffectsParentInlineBox(const LineBox &lineBox) noexcept;

    KRYS_NODISCARD Maybe<LayoutUnit>
      InitialLetterAlignmentOffset(const Box &floatBox,
                                   const css::ComputedStyle &lineBoxStyle) const noexcept;

    /// @brief Whether lines don't break before or after images, when measured by @p intrinsicWidthMode: those
    /// of a table cell with an auto width, for its minimum width.
    /// @see https://quirks.spec.whatwg.org/#the-table-cell-width-calculation-quirk
    KRYS_NODISCARD bool ImagesStickToContent(Maybe<IntrinsicWidthMode> intrinsicWidthMode) const noexcept;

    KRYS_NODISCARD bool ShouldCollapseLineBoxHeight(const Line::RunList &lineContent,
                                                    size_t numberOfOutsideListMarkers) const noexcept;

  private:
    KRYS_NODISCARD const InlineFormattingContext &GetFormattingContext() const noexcept
    {
      return _inlineFormattingContext;
    }
  };
}
