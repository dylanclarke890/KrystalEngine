/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Page/Scrolling/ScrollAnchoringController.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Contain/Used/Contain.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollMargin.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollPadding.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/HTML/Elements/HTMLHtmlElement.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Scrolling/ElementScroller.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollTree.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderLayerModelObject.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include <algorithm>
#include <utility>

namespace krys::web
{
  namespace
  {
    /// @brief Whether it's known that @p element's box and all that's in it are outside @p rect, in the
    /// document.
    KRYS_NODISCARD bool IsAllOutside(const Element &element, const RectI &rect,
                                     bool goesByLastLayout) noexcept
    {
      auto *view = element.NodeDocument().View();
      const auto *placement =
        goesByLastLayout && view ? view->LastPlacement() : painting::PlacementOf(element);
      const auto placed =
        placement ? placement->FragmentsOf(element) : Span<const painting::PlacedFragment> {};
      // Layers in it may be anywhere, and only block containers say how far what's in them reaches.
      if (placed.size() != 1 || !placed.front().IsBox() || !placed.front().Fragment->HoldsOnlyFlow
          || placed.front().Fragment->ScrollableOverflow.IsEmpty())
      {
        return false;
      }
      auto reach = placed.front().Fragment->ScrollableOverflow;
      reach.Unite(LayoutRect({}, placed.front().Fragment->BorderBoxRect.Size()));
      auto inSpace = RectF(reach);
      inSpace.MoveBy(placed.front().Rect.Location());
      auto bounds = placement->ToView(placed.front(), inSpace).BoundingBox();
      bounds.MoveBy(PointF(view->GetScrollPosition()));
      return !EnclosingRectI(bounds).Intersects(rect);
    }

    /// @brief The box layout's bounding box of @p element in the document, or its renderer's if that isn't in
    /// use. With @p goesByLastLayout, it's that of the last layout.
    KRYS_NODISCARD RectI AbsoluteBoundsOf(const Element &element, bool goesByLastLayout) noexcept
    {
      auto *view = element.NodeDocument().View();
      const auto *placement =
        goesByLastLayout && view ? view->LastPlacement() : painting::PlacementOf(element);
      if (!placement)
      {
        const auto *renderer = element.Renderer();
        return renderer ? renderer->AbsoluteBoundingBoxRect() : RectI();
      }
      auto bounds = Maybe<RectF> {};
      for (const auto &quad : placement->QuadsOf(element))
      {
        auto box = quad.BoundingBox();
        if (bounds)
        {
          bounds->UniteEvenIfEmpty(box);
        }
        else
        {
          bounds = box;
        }
      }
      if (!bounds)
      {
        return {};
      }
      bounds->MoveBy(PointF(view->GetScrollPosition()));
      return SnappedRectI(LayoutRect(*bounds));
    }

    /// @brief @p element's box in the layout, or in the last one; null if the box layout isn't in use.
    KRYS_NODISCARD const layout::Box *LaidOutBoxOf(const Element &element, bool goesByLastLayout) noexcept
    {
      auto *view = element.NodeDocument().View();
      const auto *placement =
        goesByLastLayout && view ? view->LastPlacement() : painting::PlacementOf(element);
      return placement ? placement->Tree().BoxOf(element) : nullptr;
    }

    /// @brief Whether @p element is an inline box, which is on lines with what's around it.
    KRYS_NODISCARD bool IsInlineInText(const Element &element, bool goesByLastLayout) noexcept
    {
      if (const auto *box = LaidOutBoxOf(element, goesByLastLayout))
      {
        return box->IsInlineLevelBox() && !box->IsAtomicInlineBox();
      }
      const auto *renderer = element.Renderer();
      return renderer && renderer->IsInline() && !renderer->IsAtomicInlineLevelBox();
    }

    KRYS_NODISCARD bool IsScrollContainer(const Element &element, bool goesByLastLayout) noexcept
    {
      if (const auto *box = LaidOutBoxOf(element, goesByLastLayout))
      {
        return box->IsScrollContainer();
      }
      const auto *renderer = DynamicDowncast<RenderBox>(element.Renderer());
      return renderer && renderer->HasPotentiallyScrollableOverflow();
    }

    /// @brief What keeps the anchor that @p element is in, if its scroller, or the one around that, has
    /// chosen one; or else the view's.
    KRYS_NODISCARD ScrollAnchoringController *AnchoringControllerAround(const Element &element) noexcept
    {
      for (const auto *around = &element; around; around = around->ParentElementInComposedTree())
      {
        const auto *scroller = around->ExistingScroller();
        auto *controller = scroller ? scroller->GetScrollAnchoringController() : nullptr;
        if (controller && controller->ChosenAnchorElement())
        {
          return controller;
        }
      }
      auto *view = element.NodeDocument().View();
      return view ? view->GetScrollAnchoringController() : nullptr;
    }

    KRYS_NODISCARD bool ElementIsScrollableArea(const Element &element, const ScrollableArea &scrollableArea)
    {
      if (const auto *scroller = DynamicDowncast<ElementScroller>(scrollableArea))
      {
        return &scroller->ScrolledElement() == &element;
      }
      auto *box = element.GetRenderBox();
      return box && box->Layer() && box->Layer()->GetScrollableArea() == &scrollableArea;
    }

    /// @brief The element whose box scrolls: the document element for the frame view.
    KRYS_NODISCARD Element *ElementForScrollableArea(ScrollableArea &scrollableArea)
    {
      if (auto *scroller = DynamicDowncast<ElementScroller>(scrollableArea))
      {
        return &scroller->ScrolledElement();
      }
      if (auto *layerScrollableArea = DynamicDowncast<RenderLayerScrollableArea>(scrollableArea))
      {
        return layerScrollableArea->Layer().Renderer().GetElement();
      }
      if (auto *document = Downcast<web::FrameView>(scrollableArea).Frame().Document())
      {
        return dom::TreeQueries::DocumentElement(*document);
      }
      return nullptr;
    }

    /// @brief The scroller's rect in absolute coordinates: the layout viewport for the frame view.
    KRYS_NODISCARD RectI BoundingRectForScrollableArea(ScrollableArea &scrollableArea, bool goesByLastLayout)
    {
      if (auto *scroller = DynamicDowncast<ElementScroller>(scrollableArea))
      {
        return AbsoluteBoundsOf(scroller->ScrolledElement(), goesByLastLayout);
      }
      if (auto *layerScrollableArea = DynamicDowncast<RenderLayerScrollableArea>(scrollableArea))
      {
        return layerScrollableArea->Layer().Renderer().AbsoluteBoundingBoxRect();
      }
      return SnappedRectI(Downcast<web::FrameView>(scrollableArea).LayoutViewportRect());
    }

    /// @brief The element itself or its closest ancestor that's a box: what a priority candidate anchors to.
    KRYS_NODISCARD RefPtr<Element> AnchorElementForPriorityCandidate(Element *element, bool goesByLastLayout)
    {
      while (element)
      {
        if (element->BoxStyle() && !IsInlineInText(*element, goesByLastLayout))
        {
          return ShareRefPtr(element);
        }
        element = element->ParentElement();
      }
      return nullptr;
    }

    KRYS_NODISCARD ScrollAnchoringController *ScrollAnchoringControllerForElement(const Element &element)
    {
      if (painting::PlacementOf(element))
      {
        const auto *tree = element.NodeDocument().View()->ScrollContainers();
        const auto *scroller = tree->NodeOf(element) ? element.ExistingScroller() : nullptr;
        return scroller ? scroller->GetScrollAnchoringController() : nullptr;
      }
      auto *renderer = DynamicDowncast<RenderLayerModelObject>(element.Renderer());
      if (renderer && renderer->HasLayer())
      {
        if (auto *scrollableArea = renderer->Layer()->GetScrollableArea())
        {
          return scrollableArea->GetScrollAnchoringController();
        }
      }
      return nullptr;
    }

    /// @brief Whether @p element, in the chain from @p priorityCandidateElement up to @p parentController's
    /// scroller, is a viable candidate, and isn't a scroller keeping an anchor of its own.
    KRYS_NODISCARD bool CanIncludeElementInPriorityCandidateChain(Element &element,
                                                                  const Element &priorityCandidateElement,
                                                                  ScrollAnchoringController &parentController)
    {
      auto candidateResult = parentController.ExamineAnchorCandidate(element);
      auto *elementsController = ScrollAnchoringControllerForElement(element);
      return !(
        candidateResult == CandidateExaminationResult::Exclude
        || (&element == &priorityCandidateElement && candidateResult == CandidateExaminationResult::Skip)
        || (elementsController && elementsController->AnchorElement()));
    }

    KRYS_NODISCARD bool AbsolutePositionedElementOutsideScroller(const Element &element,
                                                                 ScrollableArea &scroller)
    {
      if (const auto *elementScroller = DynamicDowncast<ElementScroller>(scroller))
      {
        const auto *placement = painting::PlacementOf(element);
        auto fragments =
          placement ? placement->FragmentsOf(element) : Span<const painting::PlacedFragment> {};
        if (fragments.empty())
        {
          return false;
        }
        const auto *tree = element.NodeDocument().View()->ScrollContainers();
        return !std::ranges::contains(
          tree->ElementsFrom(tree->IndexAround(fragments.front().GeneratingBox())),
          &elementScroller->ScrolledElement());
      }
      auto *layerScrollableArea = DynamicDowncast<RenderLayerScrollableArea>(scroller);
      auto *layerModelObject = DynamicDowncast<RenderLayerModelObject>(element.Renderer());
      if (layerScrollableArea && layerModelObject && layerModelObject->HasLayer())
      {
        return !layerModelObject->Layer()->AncestorLayerIsInContainingBlockChain(
          layerScrollableArea->Layer());
      }
      return false;
    }

    KRYS_NODISCARD bool CanDescendIntoElement(const Element &element)
    {
      if (auto *scrollAnchoringController = ScrollAnchoringControllerForElement(element))
      {
        return !scrollAnchoringController->AnchorElement();
      }
      return false;
    }

    /// @brief Whether typing in @p element can move what's around it: a text control or editable content.
    KRYS_NODISCARD bool IsEditablePriorityCandidate(const Element &element)
    {
      return element.IsTextField() || element.HasEditableStyle();
    }
  }

  ScrollAnchoringController::ScrollAnchoringController(ScrollableArea &owningScrollableArea) noexcept
      : _owningScrollableArea(owningScrollableArea)
  {
  }

  web::FrameView &ScrollAnchoringController::FrameView() const noexcept
  {
    if (auto *scroller = DynamicDowncast<ElementScroller>(_owningScrollableArea))
    {
      return *scroller->ScrolledElement().NodeDocument().View();
    }
    if (auto *layerScrollableArea = DynamicDowncast<RenderLayerScrollableArea>(_owningScrollableArea))
    {
      return layerScrollableArea->Layer().Renderer().View().FrameView();
    }
    return Downcast<web::FrameView>(_owningScrollableArea);
  }

  void ScrollAnchoringController::InvalidateAnchorElement() noexcept
  {
    if (_midUpdatingScrollPositionForAnchorElement)
    {
      return;
    }
    if (!_anchorElement)
    {
      if (auto *element = ElementForScrollableArea(_owningScrollableArea))
      {
        if (element->NodeDocument().GetSettings().UsesBoxLayout)
        {
          auto *controller = AnchoringControllerAround(*element);
          if (controller && controller != this && controller->IsInAnchorChain(*element))
          {
            controller->InvalidateAnchorElement();
          }
        }
        else if (auto *renderer = element->Renderer())
        {
          auto *controller = RenderObject::SearchParentChainForScrollAnchoringController(*renderer);
          if (controller && controller != this && controller->IsInScrollAnchoringAncestorChain(*renderer))
          {
            controller->InvalidateAnchorElement();
          }
        }
      }
    }
    _anchorElement = nullptr;
    _lastOffsetForAnchorElement = {};
    _isQueuedForScrollPositionUpdate = false;
    _isChoicePending = false;
    if (auto *scroller = DynamicDowncast<ElementScroller>(_owningScrollableArea);
        scroller && !scroller->ScrolledElement().NodeDocument().View())
    {
      return;
    }
    FrameView().DequeueScrollableAreaForScrollAnchoringUpdate(_owningScrollableArea);
  }

  PointF ScrollAnchoringController::ComputeOffsetFromOwningScroller(const Element &candidate) const noexcept
  {
    return PointF(AbsoluteBoundsOf(candidate, _goesByLastLayout).Location()
                  - BoundingRectForScrollableArea(_owningScrollableArea, _goesByLastLayout).Location());
  }

  void ScrollAnchoringController::NotifyChildHadSuppressingStyleChange() noexcept
  {
    _shouldSuppressScrollPositionUpdate = true;
  }

  bool ScrollAnchoringController::IsInAnchorChain(const Element &element) const noexcept
  {
    for (const auto *around = _anchorElement.get(); around; around = around->ParentElementInComposedTree())
    {
      if (around == &element)
      {
        return true;
      }
      if (ElementIsScrollableArea(*around, _owningScrollableArea))
      {
        break;
      }
    }
    return false;
  }

  bool ScrollAnchoringController::IsInScrollAnchoringAncestorChain(const RenderObject &object) const noexcept
  {
    RefPtr<Element> element = ShareRefPtr(_anchorElement.get());
    while (element)
    {
      if (element->Renderer() == &object)
      {
        return true;
      }
      if (ElementIsScrollableArea(*element, _owningScrollableArea))
      {
        break;
      }
      element = ShareRefPtr(element->ParentElementInComposedTree());
    }
    return false;
  }

  bool ScrollAnchoringController::IsAnchorMovedByLayer() const noexcept
  {
    for (auto element = ShareRefPtr(_anchorElement.get()); element;
         element = ShareRefPtr(element->ParentElementInComposedTree()))
    {
      if (css::Styleable(*element, null).IsRunningAcceleratedTransformRelatedAnimation())
      {
        return true;
      }
      if (ElementIsScrollableArea(*element, _owningScrollableArea))
      {
        break;
      }
    }
    return false;
  }

  bool ScrollAnchoringController::DidFindPriorityCandidate(Document &document) noexcept
  {
    auto *scrollerElement = ElementForScrollableArea(_owningScrollableArea);
    auto viablePriorityCandidateForElement = [&](Element *element) -> RefPtr<Element>
    {
      RefPtr<Element> candidateElement = AnchorElementForPriorityCandidate(element, _goesByLastLayout);
      if (!candidateElement || candidateElement.get() == scrollerElement)
      {
        return nullptr;
      }

      RefPtr<Element> ancestor = candidateElement;
      while (ancestor && ancestor.get() != scrollerElement)
      {
        if (!CanIncludeElementInPriorityCandidateChain(*ancestor, *candidateElement, *this))
        {
          return nullptr;
        }
        ancestor = ShareRefPtr(ancestor->ParentElement());
      }

      // The candidate must be inside the scroller.
      if (ancestor.get() != scrollerElement)
      {
        return nullptr;
      }
      return candidateElement;
    };

    // Find-in-page's active match isn't a candidate: there's no find-in-page.
    auto *focusedElement = document.FocusedElement();
    if (!focusedElement || !IsEditablePriorityCandidate(*focusedElement))
    {
      return false;
    }
    if (RefPtr<Element> priorityCandidate = viablePriorityCandidateForElement(focusedElement))
    {
      _anchorElement = CreateWeakPtr(priorityCandidate.get());
      _lastOffsetForAnchorElement = ComputeOffsetFromOwningScroller(*priorityCandidate);
      return true;
    }
    return false;
  }

  CandidateExaminationResult ScrollAnchoringController::ExamineAnchorCandidate(Element &element) noexcept
  {
    auto *scrollerElement = ElementForScrollableArea(_owningScrollableArea);
    if (scrollerElement == &element)
    {
      return CandidateExaminationResult::Skip;
    }

    // The scrollport, less its scroll padding.
    auto containingRect = BoundingRectForScrollableArea(_owningScrollableArea, _goesByLastLayout);
    if (const auto *scrollerStyle = scrollerElement ? scrollerElement->BoxStyle() : nullptr)
    {
      LayoutRect paddedLayerBounds(containingRect);
      Contract(paddedLayerBounds, css::ExtentForRect(scrollerStyle->GetScrollPaddingBox(), paddedLayerBounds,
                                                     scrollerStyle->UsedZoomForLength()));
      containingRect = SnappedRectI(paddedLayerBounds);
    }

    const auto *boxStyle = element.BoxStyle();
    if (!boxStyle)
    {
      return CandidateExaminationResult::Skip;
    }

    auto boxRect = AbsoluteBoundsOf(element, _goesByLastLayout);
    bool intersects = containingRect.Intersects(boxRect);

    // The excluded subtrees.
    const auto &style = *boxStyle;
    if (style.OverflowAnchor() == css::computed::OverflowAnchor::None
        || style.Position() == css::computed::PositionType::Sticky
        || style.Position() == css::computed::PositionType::Fixed || Is<PseudoElement>(element)
        || (style.Position() == css::computed::PositionType::Absolute
            && AbsolutePositionedElementOutsideScroller(element, _owningScrollableArea))
        || (!intersects && css::used::Contain(style).Contains(css::computed::ContainValue::Paint)))
    {
      return CandidateExaminationResult::Exclude;
    }

    auto *document = FrameView().Frame().Document();
    if ((document && &element == document->BodyOrFrameset()) || Is<HTMLHtmlElement>(element)
        || IsInlineInText(element, _goesByLastLayout))
    {
      return CandidateExaminationResult::Skip;
    }
    if (!boxRect.Width() || !boxRect.Height())
    {
      return CandidateExaminationResult::Skip;
    }
    if (containingRect.Contains(boxRect))
    {
      return CandidateExaminationResult::Select;
    }
    const auto isScrollingNode = IsScrollContainer(element, _goesByLastLayout);
    if (intersects)
    {
      return !isScrollingNode || CanDescendIntoElement(element) ? CandidateExaminationResult::Descend
                                                                : CandidateExaminationResult::Select;
    }
    if (isScrollingNode || IsAllOutside(element, containingRect, _goesByLastLayout))
    {
      return CandidateExaminationResult::Exclude;
    }
    return CandidateExaminationResult::Skip;
  }

  Element *ScrollAnchoringController::FindAnchorElementRecursive(Element *element) noexcept
  {
    if (!element)
    {
      return nullptr;
    }

    auto result = ExamineAnchorCandidate(*element);
    switch (result)
    {
      case CandidateExaminationResult::Select:  return element;
      case CandidateExaminationResult::Exclude: return nullptr;
      case CandidateExaminationResult::Skip:
      case CandidateExaminationResult::Descend:
        for (auto *child = element->FirstElementChild().get(); child;
             child = child->NextElementSibling().get())
        {
          if (auto *anchorElement = FindAnchorElementRecursive(child))
          {
            return anchorElement;
          }
        }
        break;
    }
    return result == CandidateExaminationResult::Skip ? nullptr : element;
  }

  void ScrollAnchoringController::ChooseAnchorElement(Document &document) noexcept
  {
    // `overflow-anchor: none` on the scroller (the root, for the view) opts it out, as in Chrome.
    auto *scrollerElement = ElementForScrollableArea(_owningScrollableArea);
    const auto *scrollerStyle = scrollerElement ? scrollerElement->BoxStyle() : nullptr;
    if (!scrollerStyle || scrollerStyle->OverflowAnchor() == css::computed::OverflowAnchor::None)
    {
      return;
    }
    if (DidFindPriorityCandidate(document))
    {
      return;
    }
    if (_anchorElement)
    {
      return;
    }

    auto *anchorElement = FindAnchorElementRecursive(scrollerElement);
    if (!anchorElement)
    {
      return;
    }
    _anchorElement = CreateWeakPtr(anchorElement);
    _lastOffsetForAnchorElement = ComputeOffsetFromOwningScroller(*anchorElement);
  }

  void ScrollAnchoringController::UpdateAnchorElement() noexcept
  {
    if (_owningScrollableArea.GetScrollPosition().IsZero() || _isQueuedForScrollPositionUpdate
        || _isChoicePending
        || FrameView().LayoutContext().GetLayoutPhase() != FrameViewLayoutContext::LayoutPhase::OutsideLayout)
    {
      return;
    }
    auto &view = FrameView();
    if (!_anchorElement)
    {
      // Where elements are now is what's gone by later.
      (void)view.UpdateFragmentsIfPossible();
      _isChoicePending = true;
      view.QueueScrollableAreaForAnchorChoice(_owningScrollableArea);
      return;
    }
    _isQueuedForScrollPositionUpdate = true;
    view.QueueScrollableAreaForScrollAnchoringUpdate(_owningScrollableArea);
  }

  void ScrollAnchoringController::ChoosePendingAnchorElement() noexcept
  {
    if (!std::exchange(_isChoicePending, false))
    {
      return;
    }
    RefPtr<web::Document> document = ShareRefPtr(FrameView().Frame().Document());
    if (!document || _owningScrollableArea.GetScrollPosition().IsZero())
    {
      return;
    }
    {
      SetForScope goesByLastLayout(_goesByLastLayout, true);
      ChooseAnchorElement(*document);
    }
    if (!_anchorElement)
    {
      return;
    }
    _isQueuedForScrollPositionUpdate = true;
    FrameView().QueueScrollableAreaForScrollAnchoringUpdate(_owningScrollableArea);
  }

  void ScrollAnchoringController::AdjustScrollPositionForAnchoring() noexcept
  {
    auto queued = std::exchange(_isQueuedForScrollPositionUpdate, false);
    auto suppressed = std::exchange(_shouldSuppressScrollPositionUpdate, false);
    if (!_anchorElement || !queued)
    {
      return;
    }
    if (!_anchorElement->BoxStyle() || suppressed || IsAnchorMovedByLayer())
    {
      InvalidateAnchorElement();
      UpdateAnchorElement();
      return;
    }
    SizeF adjustment = ComputeOffsetFromOwningScroller(*_anchorElement) - _lastOffsetForAnchorElement;
    if (adjustment.IsZero())
    {
      return;
    }
    SetForScope midUpdatingScrollPositionForAnchorElement(_midUpdatingScrollPositionForAnchorElement, true);
    auto newScrollPosition =
      _owningScrollableArea.GetScrollPosition()
      + SizeI(static_cast<int32>(adjustment.Width()), static_cast<int32>(adjustment.Height()));
    auto oldScrollType = _owningScrollableArea.CurrentScrollType();
    _owningScrollableArea.SetCurrentScrollType(ScrollType::Programmatic);
    if (!_owningScrollableArea.RequestScrollToPosition(newScrollPosition,
                                                       ScrollPositionChangeOptions::CreateProgrammatic()))
    {
      (void)_owningScrollableArea.ScrollToPositionWithoutAnimation(newScrollPosition);
    }
    _owningScrollableArea.SetCurrentScrollType(oldScrollType);
  }
}
