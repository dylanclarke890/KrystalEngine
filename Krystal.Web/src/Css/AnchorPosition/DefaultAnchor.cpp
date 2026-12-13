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

#include "Krystal.Web/Css/AnchorPosition/DefaultAnchor.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Css/Align/Specified/AlignSelf.hpp"
#include "Krystal.Web/Css/Align/Specified/JustifySelf.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/AnchorPosition/Internals/ImplicitAnchorElementName.hpp"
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

namespace krys::web::css::detail
{
  const computed::ScopedName &ImplicitAnchorElementName() noexcept
  {
    // User specified anchor names start with "--".
    static NeverDestroyed<computed::ScopedName> name {
      computed::ScopedName {CSSOMStringAtom(u8"implicit-anchor-element")}};
    return name;
  }
}

namespace krys::web::css
{
  void UpdateAnchorPositionedStateForDefaultAnchorAndPositionVisibility(
    web::Element &element, const ComputedStyle &style, AnchorPositionedStates &states) noexcept
  {
    auto shouldResolveDefaultAnchor = IsAnchorPositioned(style);

    // `position-visibility: no-overflow` should also work for non-anchor positioned out-of-flow boxes. Create
    // an empty anchor positioning state for it so we perform the required layout interleaving.
    auto hasPositionVisibilityNoOverflow =
      css::computed::GeneratesBox(style.Display()) && css::IsOutOfFlow(style.Position())
      && style.PositionVisibility().contains(computed::PositionVisibilityValue::NoOverflow);

    if (!shouldResolveDefaultAnchor && !hasPositionVisibilityNoOverflow)
    {
      return;
    }

    auto &state = states[{ShareRefPtr<const web::Element>(&element), style.GetPseudoElementIdentifier()}];
    if (!state)
    {
      state = CreateUnique<AnchorPositionedState>();
    }

    if (shouldResolveDefaultAnchor)
    {
      // Always resolve the default anchor. Even if nothing is anchored to it we need it to compute the scroll
      // compensation.
      auto resolvedDefaultAnchor =
        ResolvedScopedName::CreateFromScopedName(element, DefaultAnchorName(style));
      if (state->AnchorNames.insert(resolvedDefaultAnchor).second)
      {
        // If anchor resolution has progressed past FindAnchors, and we pick up a new anchor name, set the
        // stage back to FindAnchors. This restarts the resolution process to resolve newly added names.
        state->Stage = AnchorPositionResolutionStage::FindAnchors;
      }
    }
  }

  bool IsImplicitAnchor(const ComputedStyle &style) noexcept
  {
    // The invoker is an implicit anchor for the popover.
    // https://drafts.csswg.org/css-anchor-position-1/#implicit
    if (style.IsPopoverInvoker())
    {
      return true;
    }

    // "The implicit anchor element of a pseudo-element is its originating element, unless otherwise
    // specified." https://drafts.csswg.org/css-anchor-position-1/#implicit
    auto isImplicitAnchorForPseudoElement = [&](css::PseudoElementType pseudoElementType)
    {
      const auto *pseudoElementStyle = style.GetCachedPseudoStyle({pseudoElementType});
      if (!pseudoElementStyle)
      {
        return false;
      }
      // If we have an explicit anchor name then there is no need for an implicit anchor.
      if (!pseudoElementStyle->PositionAnchor().IsAuto())
      {
        return false;
      }

      return pseudoElementStyle->UsesAnchorFunctions() || IsLayoutTimeAnchorPositioned(*pseudoElementStyle);
    };
    return isImplicitAnchorForPseudoElement(css::PseudoElementType::Before)
           || isImplicitAnchorForPseudoElement(css::PseudoElementType::After);
  }

  computed::ScopedName DefaultAnchorName(const ComputedStyle &style) noexcept
  {
    if (auto name = style.PositionAnchor().TryName())
    {
      return *name;
    }
    return detail::ImplicitAnchorElementName();
  }

  RenderBoxModelObject *DefaultAnchorForBox(const RenderBox &box) noexcept
  {
    auto *element = box.GetElement();
    if (!element)
    {
      return nullptr;
    }

    auto &anchorPositionedMap = box.GetDocument().StyleScope().AnchorPositionedToAnchorMap();
    auto it = anchorPositionedMap.find(element);
    if (it == anchorPositionedMap.end() || it->second.Element.get() != element)
    {
      return nullptr;
    }

    auto anchorName = ResolvedScopedName::CreateFromScopedName(*element, DefaultAnchorName(box.Style()));

    for (auto &anchor : it->second.Anchors)
    {
      if (anchorName == anchor.Name)
      {
        return anchor.Renderer.get();
      }
    }
    return nullptr;
  }
}
