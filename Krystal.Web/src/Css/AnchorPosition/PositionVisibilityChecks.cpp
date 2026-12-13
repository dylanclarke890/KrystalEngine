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

#include "Krystal.Web/Css/AnchorPosition/PositionVisibilityChecks.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Css/Align/Specified/AlignSelf.hpp"
#include "Krystal.Web/Css/Align/Specified/JustifySelf.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/AnchorPosition/DefaultAnchor.hpp"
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
  bool IsDefaultAnchorInvisibleOrClippedByInterveningBoxes(const RenderBox &anchoredBox) noexcept
  {
    const auto *defaultAnchor = DefaultAnchorForBox(anchoredBox);
    if (!defaultAnchor)
    {
      return false;
    }

    if (css::used::Visibility(defaultAnchor->Style()) == computed::Visibility::Hidden)
    {
      return true;
    }

    const auto *anchorBox = DynamicDowncast<RenderBox>(*defaultAnchor);

    // https://drafts.csswg.org/css-anchor-position-1/#position-visibility
    // "An anchor box anchor is clipped by intervening boxes relative to a positioned box abspos relying on it
    // if anchor’s ink overflow rectangle is fully clipped by a box which is an ancestor of anchor but a
    // descendant of abspos’s containing block."

    auto localAnchorRect = [&]
    {
      if (anchorBox)
      {
        return anchorBox->VisualOverflowRect();
      }
      return Downcast<RenderInline>(*defaultAnchor).LinesVisualOverflowBoundingBox();
    }();
    const auto *anchoredContainingBlock = anchoredBox.Container();

    auto anchorRect = defaultAnchor->LocalToAbsoluteQuad(QuadF {RectF {localAnchorRect}}).BoundingBox();

    for (const auto *anchorAncestor = defaultAnchor->Container();
         anchorAncestor && anchorAncestor != anchoredContainingBlock;
         anchorAncestor = anchorAncestor->Container())
    {
      if (!anchorAncestor->HasNonVisibleOverflow())
      {
        continue;
      }
      const auto *clipAncestor = DynamicDowncast<RenderBox>(*anchorAncestor);
      if (!clipAncestor)
      {
        continue;
      }
      auto localClipRect = clipAncestor->OverflowClipRect({});
      auto clipRect = clipAncestor->LocalToAbsoluteQuad(QuadF {RectF {localClipRect}}).BoundingBox();
      if (!clipRect.Intersects(anchorRect))
      {
        return true;
      }
    }

    if (anchorBox)
    {
      // Test for chained anchors.
      if (IsDefaultAnchorInvisibleOrClippedByInterveningBoxes(*anchorBox))
      {
        return true;
      }
    }

    return false;
  }
}
