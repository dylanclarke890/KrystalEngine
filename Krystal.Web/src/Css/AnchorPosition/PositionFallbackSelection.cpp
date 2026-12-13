/*
 * Copyright (C) 2024-2025 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 * ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/AnchorPosition/PositionFallbackSelection.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Css/Align/Specified/AlignSelf.hpp"
#include "Krystal.Web/Css/Align/Specified/JustifySelf.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/AnchorPosition/Used/PositionArea.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/Css/Display/Used/Visibility.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/Css/Resolution/Styleable.hpp"
#include "Krystal.Web/Css/Resolution/StyleScope.hpp"
#include "Krystal.Web/Css/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordVariant.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Dom/Nodes/PseudoElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLElement.hpp"
#include "Krystal.Web/Html/Interaction/PopoverData.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/FrameViewLayoutContext.hpp"
#include "Krystal.Web/Rendering/Fragmentation/RenderFragmentedFlow.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerCompositor.hpp"
#include "Krystal.Web/Rendering/PositionedLayoutConstraints.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include <algorithm>
#include <ranges>

namespace krys::web::css
{
  bool OverflowsInsetModifiedContainingBlock(const RenderBox &anchoredBox) noexcept
  {
    if (!anchoredBox.IsOutOfFlowPositioned())
    {
      return false;
    }

    auto inlineConstraints = PositionedLayoutConstraints {anchoredBox, LogicalBoxAxis::Inline};
    auto blockConstraints = PositionedLayoutConstraints {anchoredBox, LogicalBoxAxis::Block};
    inlineConstraints.ComputeInsets();
    blockConstraints.ComputeInsets();

    auto anchorInlineSize = anchoredBox.LogicalWidth() + anchoredBox.MarginStart() + anchoredBox.MarginEnd();
    auto anchorBlockSize =
      anchoredBox.LogicalHeight() + anchoredBox.MarginBefore() + anchoredBox.MarginAfter();

    return inlineConstraints.InsetModifiedContainingSize() < anchorInlineSize
           || blockConstraints.InsetModifiedContainingSize() < anchorBlockSize;
  }

  HashMap<AnchorPositionedKey, size_t, AnchorPositionedKeyHash>
    RecordLastSuccessfulPositionOptions(const HashSet<const RenderBox *> &positionTryBoxes) noexcept
  {
    HashMap<AnchorPositionedKey, size_t, AnchorPositionedKeyHash> lastSuccessfulPositionOptionMap;

    for (const auto *positionTryBox : positionTryBoxes)
    {
      auto styleable = Styleable::FromRenderer(*positionTryBox);
      krys_debug_assert(styleable);
      if (!styleable)
      {
        continue;
      }

      if (auto usedPositionOptionIndex = positionTryBox->Style().UsedPositionOptionIndex())
      {
        lastSuccessfulPositionOptionMap.emplace(
          AnchorPositionedKey {ShareRefPtr<const web::Element>(&styleable->Element),
                               styleable->PseudoElementIdentifier},
          *usedPositionOptionIndex);
      }
    }

    return lastSuccessfulPositionOptionMap;
  }
}
