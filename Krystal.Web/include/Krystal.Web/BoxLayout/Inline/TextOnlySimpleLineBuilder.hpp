/*
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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
#include "Krystal.Web/BoxLayout/Inline/AbstractLineBuilder.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineContentCache.hpp"

namespace krys::web::layout
{
  struct CandidateTextContent;
  struct TextOnlyLineBreakResult;

  /// @brief A faster line builder for content that is only text and line breaks with simple style.
  class TextOnlySimpleLineBuilder final : public AbstractLineBuilder
  {
  private:
    InlineLayoutUnit _trimmedTrailingWhitespaceWidth {0.f};
    Maybe<InlineLayoutUnit> _overflowContentLogicalWidth;

    /// @brief Where the line would start without floats, and how much further on the first of them has it.
    InlineLayoutUnit _initialLogicalLeft {0.f};
    InlineLayoutUnit _intrusiveFloatsWidth {0.f};

    /// @brief The sides on which floats narrow the line.
    EnumSet<css::used::FloatSide> _sidesWithFloats;

    /// @brief Whether floats leave no room for even the first of the content.
    bool _hasNoRoom {false};

  public:
    TextOnlySimpleLineBuilder(InlineFormattingContext &inlineFormattingContext, const ElementBox &rootBox,
                              HorizontalConstraints rootHorizontalConstraints,
                              const InlineItemList &inlineItemList) noexcept;

    KRYS_NODISCARD LineLayoutResult LayoutInlineContent(const LineInput &lineInput,
                                                        const Maybe<PreviousLine> &previousLine,
                                                        bool isFirstFormattedLineCandidate) noexcept final;

    /// @brief Lays out a line that may have floats beside it, or gives null if it's one for `LineBuilder`, as
    /// they leave no room for any content.
    KRYS_NODISCARD Maybe<LineLayoutResult>
      LayoutLineBesideFloats(const LineInput &lineInput, const Maybe<PreviousLine> &previousLine,
                             bool isFirstFormattedLineCandidate) noexcept;

    KRYS_NODISCARD static bool
      IsEligibleForSimplifiedTextOnlyInlineLayoutByContent(const InlineContentCache::InlineItems &inlineItems,
                                                           bool isBesideFloats) noexcept;

    KRYS_NODISCARD static bool IsEligibleForSimplifiedInlineLayoutByStyle(const Box &box) noexcept;

  private:
    /// @brief Lays out the line that `Initialize` started.
    KRYS_NODISCARD LineLayoutResult LayoutLine(const InlineItemRange &layoutRange,
                                               bool isFirstFormattedLineCandidate) noexcept;

    KRYS_NODISCARD InlineItemPosition PlaceInlineTextContent(const css::ComputedStyle &rootStyle,
                                                             const InlineItemRange &layoutRange) noexcept;

    KRYS_NODISCARD InlineItemPosition PlaceNonWrappingInlineTextContent(
      const css::ComputedStyle &rootStyle, const InlineItemRange &layoutRange) noexcept;

    KRYS_NODISCARD Maybe<LineLayoutResult>
      PlaceSingleCharacterContentIfApplicable(const LineInput &lineInput,
                                              bool isFirstFormattedLineCandidate) noexcept;

    KRYS_NODISCARD TextOnlyLineBreakResult HandleOverflowingTextContent(
      const css::ComputedStyle &rootStyle, const InlineContentBreaker::ContinuousContent &candidateContent,
      const InlineItemRange &layoutRange) noexcept;

    KRYS_NODISCARD TextOnlyLineBreakResult CommitCandidateContent(
      const css::ComputedStyle &rootStyle, const CandidateTextContent &candidateContent,
      const InlineItemRange &layoutRange) noexcept;

    void Initialize(const InlineItemRange &layoutRange, const InlineRect &initialLogicalRect,
                    const Maybe<PreviousLine> &previousLine, bool isFirstFormattedLineCandidate) noexcept;

    void HandleLineEnding(const css::ComputedStyle &rootStyle, InlineItemPosition placedContentEnd,
                          size_t layoutRangeEndIndex) noexcept;

    KRYS_NODISCARD size_t RevertToTrailingItem(const css::ComputedStyle &rootStyle,
                                               const InlineItemRange &layoutRange,
                                               const InlineTextItem &trailingInlineItem) noexcept;

    KRYS_NODISCARD size_t RevertToLastNonOverflowingItem(const css::ComputedStyle &rootStyle,
                                                         const InlineItemRange &layoutRange) noexcept;

    KRYS_NODISCARD InlineLayoutUnit AvailableWidth() const noexcept;
  };
}
