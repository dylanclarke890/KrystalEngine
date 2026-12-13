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

#include "Krystal.Web/Css/AnchorPosition/AnchorResolution.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Css/Align/Specified/AlignSelf.hpp"
#include "Krystal.Web/Css/Align/Specified/JustifySelf.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/AnchorPosition/DefaultAnchor.hpp"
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

namespace krys::web::css
{
  static const RenderElement *PenultimateContainingBlockChainElement(const RenderElement &descendant,
                                                                     const RenderElement *ancestor) noexcept
  {
    const auto *currentElement = &descendant;
    for (const auto *nextElement = currentElement->Container(); nextElement;
         nextElement = nextElement->Container())
    {
      if (nextElement == ancestor)
      {
        return currentElement;
      }
      currentElement = nextElement;
    }
    return nullptr;
  }

  static bool FirstChildPrecedesSecondChild(const RenderObject *firstChild, const RenderObject *secondChild,
                                            const RenderObject *containingBlock) noexcept
  {
    HashSet<const RenderObject *> firstAncestorChain;

    for (const auto *first = firstChild; first; first = first->Parent())
    {
      firstAncestorChain.insert(first);
      if (first == containingBlock)
      {
        break;
      }
    }

    const auto *second = secondChild;
    for (; second != containingBlock; second = second->Parent())
    {
      if (firstAncestorChain.contains(second->Parent()))
      {
        for (const auto *sibling = second->PreviousSibling(); sibling; sibling = sibling->PreviousSibling())
        {
          if (firstAncestorChain.contains(sibling))
          {
            return true;
          }
        }
        return false;
      }
    }
    return false;
  }

  // Given an element and its anchor name, locate the closest ancestor (*) element that establishes an anchor
  // scope affecting this anchor name, and return the pointer to such element. If no ancestor establishes an
  // anchor scope affecting this name, returns nullptr.
  // (*): an anchor element can also establish an anchor scope containing itself. In this case, the return
  // value is itself.
  static const web::Element *AnchorScopeForAnchorName(const RenderBoxModelObject &renderer,
                                                      const ResolvedScopedName &anchorName) noexcept
  {
    // Traverse up the composed tree through itself and each ancestor.
    const web::Element *anchorElement = renderer.GetElement();
    krys_debug_assert(anchorElement);
    for (const auto *currentAncestor = anchorElement; currentAncestor;
         currentAncestor = currentAncestor->ParentElementInComposedTree())
    {
      const auto *currentAncestorStyle = currentAncestor->BoxStyle();
      if (!currentAncestorStyle)
      {
        continue;
      }
      const auto &currentAncestorAnchorScope = currentAncestorStyle->AnchorScope();

      if (computed::NameScope::Type::None == currentAncestorAnchorScope.Type)
      {
        continue;
      }

      const auto *styleScope =
        StyleScope::ForOrdinal(*currentAncestor, currentAncestorAnchorScope.ScopeOrdinal);
      krys_debug_assert(styleScope);
      if (!styleScope || anchorName.GetScopeIdentifier() != styleScope->Identifier())
      {
        continue;
      }

      if (computed::NameScope::Type::All == currentAncestorAnchorScope.Type
          || currentAncestorAnchorScope.Names.contains(CustomIdentifier {anchorName.Name()}))
      {
        return currentAncestor;
      }
    }

    return nullptr;
  }

  enum class TopLayerStatus : uint8
  {
    Same,
    Lower,
    Higher,
  };

  static TopLayerStatus ComputeTopLayerStatus(const RenderBox &anchored,
                                              const RenderBoxModelObject &anchor) noexcept
  {
    // Two elements are in the same top layer if they have the same top layer root (including if both are
    // none). An element A is in a higher top layer than an element B if A has a top layer root, and either B
    // has a top layer root earlier in the top layer than A’s, or B doesn’t have a top layer root at all.
    // https://drafts.csswg.org/css-position-4/#top-layer

    if (!anchored.GetDocument().HasTopLayerElement())
    {
      return TopLayerStatus::Same;
    }

    auto topLayerRoot = [&](const RenderObject &renderer) -> const RenderLayerModelObject *
    {
      for (auto *layer = renderer.EnclosingLayer(); layer; layer = layer->Parent())
      {
        if (layer->EstablishesTopLayer())
        {
          return &layer->Renderer();
        }
      }
      return nullptr;
    };

    const auto *anchoredRoot = topLayerRoot(anchored);
    const auto *anchorRoot = topLayerRoot(anchor);
    if (anchoredRoot == anchorRoot)
    {
      return TopLayerStatus::Same;
    }
    if (!anchoredRoot)
    {
      return TopLayerStatus::Lower;
    }
    if (!anchorRoot)
    {
      return TopLayerStatus::Higher;
    }

    for (const auto &topLayerElement : anchored.GetDocument().TopLayerElements())
    {
      if (topLayerElement.get() == anchoredRoot->GetElement())
      {
        return TopLayerStatus::Lower;
      }
      if (topLayerElement.get() == anchorRoot->GetElement())
      {
        return TopLayerStatus::Higher;
      }
    }
    return TopLayerStatus::Lower;
  }

  // See: https://drafts.csswg.org/css-anchor-position-1/#acceptable-anchor-element
  static bool IsAcceptableAnchorElement(const RenderBoxModelObject &anchorRenderer,
                                        const web::Element &anchorPositionedElement,
                                        const Maybe<ResolvedScopedName> &anchorName = null) noexcept
  {
    // "Possible anchor is either an element or a fully styleable tree-abiding pseudo-element."
    // This always have an associated Element (for ::before/::after it is PseudoElement).
    if (!anchorRenderer.GetElement())
    {
      return false;
    }

    const auto *anchorPositionedRenderer = DynamicDowncast<RenderBox>(anchorPositionedElement.Renderer());
    krys_debug_assert(anchorPositionedRenderer);
    if (!anchorPositionedRenderer)
    {
      return false;
    }

    if (anchorName)
    {
      // Check that anchorRenderer has the specified name.
      krys_debug_assert(std::ranges::any_of(anchorRenderer.Style().AnchorNames(), [&](const auto &scopedName)
                                            { return scopedName.Name == anchorName->Name(); }));

      // The anchor and anchor-positioned element must be in the same scope.
      const auto *anchorScopeElement = AnchorScopeForAnchorName(anchorRenderer, *anchorName);
      const auto *anchorPositionedScopeElement =
        AnchorScopeForAnchorName(*anchorPositionedRenderer, *anchorName);
      if (anchorScopeElement != anchorPositionedScopeElement)
      {
        return false;
      }
    }

    const auto *containingBlock = anchorPositionedRenderer->Container();
    krys_debug_assert(containingBlock);

    // "possible anchor is laid out strictly before positioned el, aka one of the following is true:"
    auto topLayerStatus = ComputeTopLayerStatus(*anchorPositionedRenderer, anchorRenderer);
    switch (topLayerStatus)
    {
      case TopLayerStatus::Higher:
        // "- positioned el is in a higher top layer than possible anchor"
        return true;
      case TopLayerStatus::Same:
      {
        // "- Both elements are in the same top layer..."
        const auto *penultimateElement =
          PenultimateContainingBlockChainElement(anchorRenderer, containingBlock);
        if (!penultimateElement)
        {
          return false;
        }

        if (!penultimateElement->IsOutOfFlowPositioned())
        {
          return true;
        }

        return FirstChildPrecedesSecondChild(penultimateElement, anchorPositionedRenderer, containingBlock);
      }
      case TopLayerStatus::Lower: return false;
    }
    krys_debug_assert(false);
    return false;
  }

  static RefPtr<web::Element> FindImplicitAnchor(const web::Element &anchorPositionedElement) noexcept
  {
    auto find = [&]() -> RefPtr<web::Element>
    {
      // "The implicit anchor element of a pseudo-element is its originating element, unless otherwise
      // specified." https://drafts.csswg.org/css-anchor-position-1/#implicit
      if (const auto *pseudoElement = DynamicDowncast<PseudoElement>(anchorPositionedElement))
      {
        return ShareRefPtr(pseudoElement->HostElement());
      }

      // https://html.spec.whatwg.org/multipage/popover.html#the-popover-attribute
      // 24. Set element's implicit anchor element to invoker.
      if (auto *popoverData = anchorPositionedElement.GetPopoverData())
      {
        return ShareRefPtr<web::Element>(popoverData->Invoker());
      }

      return nullptr;
    };

    if (auto implicitAnchorElement = find())
    {
      // "If [a spec] defines is an implicit anchor element for query el which is an acceptable anchor element
      // for query el, return that element." https://drafts.csswg.org/css-anchor-position-1/#target
      const auto *anchor = DynamicDowncast<RenderBoxModelObject>(implicitAnchorElement->Renderer());
      if (anchor && IsAcceptableAnchorElement(*anchor, anchorPositionedElement))
      {
        return implicitAnchorElement;
      }
    }

    return nullptr;
  }

  static RefPtr<web::Element>
    FindLastAcceptableAnchorWithName(const ResolvedScopedName &anchorName,
                                     const web::Element &anchorPositionedElement,
                                     const AnchorsForAnchorName &anchorsForAnchorName) noexcept
  {
    if (anchorName.Name() == detail::ImplicitAnchorElementName().Name)
    {
      return FindImplicitAnchor(anchorPositionedElement);
    }

    auto it = anchorsForAnchorName.find(anchorName);
    if (it == anchorsForAnchorName.end())
    {
      return nullptr;
    }

    for (const auto *anchor : it->second | std::views::reverse)
    {
      if (IsAcceptableAnchorElement(*anchor, anchorPositionedElement, anchorName))
      {
        return ShareRefPtr(anchor->GetElement());
      }
    }

    return nullptr;
  }

  static AnchorsForAnchorName CollectAnchorsForAnchorName(const Document &document) noexcept
  {
    const auto *renderView = document.GetRenderView();
    if (!renderView)
    {
      return {};
    }

    AnchorsForAnchorName anchorsForAnchorName;

    for (const auto *anchorRenderer : renderView->Anchors())
    {
      const auto *anchorElement = anchorRenderer->GetElement();
      krys_debug_assert(anchorElement);
      if (!anchorElement)
      {
        continue;
      }

      for (const auto &scopedName : anchorRenderer->Style().AnchorNames())
      {
        auto resolvedScopedName = ResolvedScopedName::CreateFromScopedName(*anchorElement, scopedName);
        anchorsForAnchorName[resolvedScopedName].push_back(anchorRenderer);
      }
    }

    // Sort them in tree order.
    for (auto &[name, anchors] : anchorsForAnchorName)
    {
      std::ranges::sort(anchors,
                        [](const RenderBoxModelObject *a, const RenderBoxModelObject *b)
                        {
                          // FIXME: Figure out anonymous pseudo-elements.
                          if (!a->GetElement() || !b->GetElement())
                          {
                            return !!b->GetElement();
                          }
                          return std::is_lt(
                            dom::TreeOrder<dom::TreeType::ComposedTree>(*a->GetElement(), *b->GetElement()));
                        });
    }

    return anchorsForAnchorName;
  }

  static AnchorElements
    FindAnchorsForAnchorPositionedElement(const web::Element &anchorPositionedElement,
                                          const HashSet<ResolvedScopedName> &anchorNames,
                                          const AnchorsForAnchorName &anchorsForAnchorName) noexcept
  {
    AnchorElements anchorElements;

    for (const auto &anchorName : anchorNames)
    {
      auto anchor =
        FindLastAcceptableAnchorWithName(anchorName, anchorPositionedElement, anchorsForAnchorName);
      anchorElements.try_emplace(anchorName, CreateWeakPtr(anchor.get()));
    }

    return anchorElements;
  }

  void UpdateAnchorPositioningStatesAfterInterleavedLayout(
    Document &document, AnchorPositionedStates &anchorPositionedStates) noexcept
  {
    if (anchorPositionedStates.empty())
    {
      return;
    }

    // FIXME: Make the code below oeprate on renderers (boxes) rather than elements.
    auto anchorsForAnchorName = CollectAnchorsForAnchorName(document);

    for (auto &[key, statePtr] : anchorPositionedStates)
    {
      auto &state = *statePtr;

      switch (state.Stage)
      {
        case AnchorPositionResolutionStage::FindAnchors:
        {
          RefPtr<const web::Element> element = key.first;
          if (key.second)
          {
            element = element->PseudoElementIfExists(*key.second);
          }

          auto *renderer = element ? element->Renderer() : nullptr;
          if (renderer)
          {
            // FIXME: Remove the redundant anchorElements member. The mappings are available in
            // anchorPositionedToAnchorMap.
            state.AnchorElements =
              FindAnchorsForAnchorPositionedElement(*element, state.AnchorNames, anchorsForAnchorName);
            if (IsLayoutTimeAnchorPositioned(renderer->Style()))
            {
              renderer->SetNeedsLayout();
            }

            List<ResolvedAnchor> anchors;
            for (const auto &[anchorName, anchorElement] : state.AnchorElements)
            {
              auto *anchorRenderer =
                anchorElement ? DynamicDowncast<RenderBoxModelObject>(anchorElement->Renderer()) : nullptr;
              anchors.push_back(
                ResolvedAnchor {.Renderer = CreateWeakPtr(anchorRenderer), .Name = anchorName});
            }
            document.StyleScope().AnchorPositionedToAnchorMap().insert_or_assign(
              element.get(), AnchorPositionedToAnchorEntry {
                               .Element = CreateWeakPtr(const_cast<web::Element *>(element.get())),
                               .PseudoElementIdentifier = key.second,
                               .Anchors = krys::move(anchors)});
          }
          state.Stage = renderer && renderer->Style().UsesAnchorFunctions()
                          ? AnchorPositionResolutionStage::ResolveAnchorFunctions
                          : AnchorPositionResolutionStage::Resolved;
          break;
        }

        case AnchorPositionResolutionStage::ResolveAnchorFunctions:
        case AnchorPositionResolutionStage::Resolved:
          if (auto *anchored = key.first->Renderer())
          {
            if (auto *anchoredBox = DynamicDowncast<RenderBox>(anchored))
            {
              CaptureScrollSnapshots(*anchoredBox, false);
            }
          }
          state.Stage = AnchorPositionResolutionStage::Positioned;
          break;

        case AnchorPositionResolutionStage::Positioned: break;
      }
    }
  }

  AnchorToAnchorPositionedMap
    MakeAnchorPositionedForAnchorMap(AnchorPositionedToAnchorMap &toAnchorMap) noexcept
  {
    AnchorToAnchorPositionedMap map;

    for (auto &[address, entry] : toAnchorMap)
    {
      auto *anchorPositionedElement = entry.Element.get();
      if (!anchorPositionedElement)
      {
        continue;
      }
      for (auto &anchor : entry.Anchors)
      {
        if (!anchor.Renderer)
        {
          continue;
        }
        map[anchor.Renderer.get()].push_back(ShareRef(*anchorPositionedElement));
      }
    }
    return map;
  }

  bool IsAnchorPositioned(const ComputedStyle &style) noexcept
  {
    return IsStyleTimeAnchorPositioned(style) || IsLayoutTimeAnchorPositioned(style);
  }

  bool IsStyleTimeAnchorPositioned(const ComputedStyle &style) noexcept
  {
    if (!css::computed::GeneratesBox(style.Display()) || !css::IsOutOfFlow(style.Position()))
    {
      return false;
    }

    return style.UsesAnchorFunctions();
  }

  bool IsLayoutTimeAnchorPositioned(const ComputedStyle &style) noexcept
  {
    if (!css::computed::GeneratesBox(style.Display()) || !css::IsOutOfFlow(style.Position()))
    {
      return false;
    }

    if (!style.PositionArea().IsNone())
    {
      return true;
    }

    return style.JustifySelf().IsAnchorCenter() || style.AlignSelf().IsAnchorCenter();
  }

  bool IsAnchor(const ComputedStyle &style) noexcept
  {
    if (!style.AnchorNames().IsNone())
    {
      return true;
    }

    return IsImplicitAnchor(style);
  }
}
