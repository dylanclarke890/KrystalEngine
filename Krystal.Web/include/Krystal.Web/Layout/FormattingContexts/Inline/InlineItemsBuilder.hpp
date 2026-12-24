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
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineContentCache.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineItem.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Inline/InlineLineTypes.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"

namespace krys::web::layout
{
  class InlineTextBox;

  /// @brief Turns the content of an inline formatting context into its flat list of inline items, splits
  /// them at bidi boundaries, measures the text items and caches the result.
  class InlineItemsBuilder
  {
    KRYS_NON_COPY_MOVABLE(InlineItemsBuilder);

    using LayoutQueue = SmallList<const Box *, 8>;

  private:
    InlineContentCache &_inlineContentCache;
    const ElementBox &_root;

    bool _contentRequiresVisualReordering {false};
    bool _hasTextAutospace;

    /// @brief Whether the items are for the first line, with the text that has.
    bool _isForFirstLine;

    Maybe<bool> _textContentPopulatedFromCache;

  public:
    InlineItemsBuilder(InlineContentCache &inlineContentCache, const ElementBox &root,
                       bool isForFirstLine = false) noexcept;

    void Build(InlineItemPosition startPosition) noexcept;

    static void PopulateBreakingPositionCache(const InlineItemList &inlineItemList) noexcept;

  private:
    void CollectInlineItems(InlineItemList &inlineItemList, InlineItemPosition startPosition) noexcept;

    KRYS_NODISCARD LayoutQueue InitializeLayoutQueue(InlineItemPosition startPosition) noexcept;

    KRYS_NODISCARD LayoutQueue TraverseUntilDamaged(const Box &firstDamagedLayoutBox) noexcept;

    void BreakAndComputeBidiLevels(InlineItemList &inlineItemList) noexcept;

    KRYS_NODISCARD InlineContentCache::InlineItems::ContentAttributes
      ComputeContentAttributesAndInlineTextItemWidths(InlineItemList &inlineItemList,
                                                      InlineItemPosition damagePosition,
                                                      const InlineItemList &damagedItemList) noexcept;

    void HandleTextContent(const InlineTextBox &inlineTextBox, InlineItemList &inlineItemList,
                           Maybe<size_t> partialContentOffset) noexcept;

    KRYS_NODISCARD static bool
      BuildInlineItemListForTextFromBreakingPositionsCache(const InlineTextBox &inlineTextBox,
                                                           InlineItemList &inlineItemList) noexcept;

    void HandleInlineBoxStart(const Box &inlineBox, InlineItemList &inlineItemList) noexcept;

    void HandleInlineBoxEnd(const Box &inlineBox, InlineItemList &inlineItemList) noexcept;

    static void HandleInlineLevelBox(const Box &layoutBox, InlineItemList &inlineItemList) noexcept;

    KRYS_NODISCARD bool ContentRequiresVisualReordering() const noexcept
    {
      return _contentRequiresVisualReordering;
    }

    void ComputeInlineBoxBoundaryTextSpacings(const InlineItemList &inlineItemList) noexcept;

    KRYS_NODISCARD const ElementBox &Root() const noexcept
    {
      return _root;
    }

    KRYS_NODISCARD InlineContentCache &GetInlineContentCache() noexcept
    {
      return _inlineContentCache;
    }
  };
}
