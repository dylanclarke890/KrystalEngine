/*
 * Copyright (C) 2006-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2013 Google Inc. All rights reserved.
 * Copyright (C) 2006 Alexey Proskuryakov (ap@webkit.org)
 * Copyright (C) 2012 Digia Plc. and/or its subsidiary(-ies)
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Input/Internals/EventHandler.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/CSS/UI/Computed/Cursor.hpp"
#include "Krystal.Web/CSS/UI/Used/UserSelect.hpp"
#include "Krystal.Web/DOM/Events/EventDispatcher.hpp"
#include "Krystal.Web/DOM/Events/EventNames.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/TreeQueries.hpp"
#include "Krystal.Web/Editing/Editing.hpp"
#include "Krystal.Web/Editing/EditingBehavior.hpp"
#include "Krystal.Web/Editing/Editor.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Editing/Selection/PositionAtPoint.hpp"
#include "Krystal.Web/Editing/Selection/VisibleSelection.hpp"
#include "Krystal.Web/Editing/TextIterator.hpp"
#include "Krystal.Web/HTML/Elements/HTMLAnchorElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLHtmlElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/HTML/Interaction/CloseWatcher/CloseWatcherManager.hpp"
#include "Krystal.Web/HTML/Interaction/DragAndDrop/DataTransfer.hpp"
#include "Krystal.Web/HTML/Interaction/DragAndDrop/DragController.hpp"
#include "Krystal.Web/HTML/Interaction/DragAndDrop/DragEvent.hpp"
#include "Krystal.Web/HTML/Interaction/DragAndDrop/DragState.hpp"
#include "Krystal.Web/HTML/Interaction/Focus/FocusAlgorithms.hpp"
#include "Krystal.Web/HTML/Window.hpp"
#include "Krystal.Web/Input/Internals/AutoscrollController.hpp"
#include "Krystal.Web/Input/Internals/BoxResizing.hpp"
#include "Krystal.Web/Input/Internals/MouseEventWithHitTestResults.hpp"
#include "Krystal.Web/Input/Internals/ScrollLatchingController.hpp"
#include "Krystal.Web/Input/Internals/WheelEventDeltaFilter.hpp"
#include "Krystal.Web/Input/PointerEvents/PointerCaptureController.hpp"
#include "Krystal.Web/Input/PointerEvents/PointerEvent.hpp"
#include "Krystal.Web/Input/PointerEvents/WheelEvent.hpp"
#include "Krystal.Web/Input/PointerLock/PointerLockController.hpp"
#include "Krystal.Web/Input/TouchEvents/TouchEvent.hpp"
#include "Krystal.Web/Input/UIEvents/KeyboardEvent.hpp"
#include "Krystal.Web/Input/UIEvents/TextEvent.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Scrolling/ElementScroller.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollTree.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Platform/Pasteboard/Pasteboard.hpp"
#include "Krystal.Web/Platform/Pasteboard/StaticPasteboard.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollableArea.hpp"
#include "Krystal.Web/Platform/Scrolling/Scrollbar.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderListBox.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestRequest.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestSource.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTextElement.hpp"
#include <algorithm>
#include <ranges>

namespace krys::web
{
  namespace
  {
    /// @brief What dragging from @p pointInDocument, over @p node, resizes in the box layout: the element of
    /// @p node, or around it if it's text. It's null if that's nothing.
    KRYS_NODISCARD Element *ElementResizedAt(Node *node, PointF pointInDocument) noexcept
    {
      auto *element = DynamicDowncast<Element>(node);
      if (!element && node)
      {
        element = node->ParentElementInComposedTree();
      }
      return element && IsOverResizer(*element, pointInDocument) ? element : nullptr;
    }

    /// @brief The scrollable area a box scrolls with: a list box's own, or its layer's.
    KRYS_NODISCARD ScrollableArea *ScrollableAreaForBox(RenderBox &box) noexcept
    {
      auto *element = box.GetElement();
      if (auto *scroller = element ? box.View().FrameView().ScrollerOf(*element) : nullptr)
      {
        return scroller;
      }
      if (auto *renderListBox = DynamicDowncast<RenderListBox>(box))
      {
        return renderListBox;
      }
      return box.HasLayer() ? box.Layer()->GetScrollableArea() : nullptr;
    }

    // Match key code of composition keydown event on windows.
    // IE sends VK_PROCESSKEY which has value 229;
    constexpr int32 CompositionEventKeyCode = 229;

    /// @brief The largest a cursor image can be, in CSS pixels each way, as in Chrome.
    constexpr float MaximumCursorSize = 128;
    // It's pretty unlikely that a scale of less than one would ever be used. But all we really need to ensure
    // is that it can't be zero and that there's no possibility of integer overflow.
    constexpr float MinimumCursorScale = 0.001f;

    /// @brief The element key events go to in @p document: its focused element, or its body.
    // FIXME: A fullscreen video, once there is one.
    // https://html.spec.whatwg.org/multipage/interaction.html#focus-processing-model
    // (The target node of a routed key event.)
    KRYS_NODISCARD Element *EventTargetElementForDocument(Document *document) noexcept
    {
      if (!document)
      {
        return nullptr;
      }
      // 3. Let target node be target area's DOM anchor.
      Element *element = document->FocusedElement();
      // 4. If target node is a Document that has a body element, then let target node be the body element of
      //    that Document.
      if (!element && Is<HTMLDocument>(*document))
      {
        element = document->BodyOrFrameset();
      }
      // Otherwise, if target node is a Document object that has a non-null document element, then let
      // target node be that document element.
      if (!element)
      {
        element = document->DocumentElement().get();
      }
      return element;
    }

    KRYS_NODISCARD PointD DocumentPointForWindowPoint(Frame &frame, const PointD &windowPoint) noexcept
    {
      auto *view = frame.View();
      if (!view)
      {
        // FIXME: Is it really OK to use the wrong coordinates here when view is 0?
        // Historically the code would just crash; this is clearly no worse than that.
        return windowPoint;
      }
      return view->WindowToContents(windowPoint);
    }

    /// @brief The nearest inclusive ancestor of @p a and @p b in the composed tree, or null if they're in
    /// different trees.
    KRYS_NODISCARD Node *CommonInclusiveAncestorInComposedTree(Node &a, Node &b) noexcept
    {
      for (Node *ancestorOfA = &a; ancestorOfA; ancestorOfA = ancestorOfA->ParentInComposedTree())
      {
        for (Node *ancestorOfB = &b; ancestorOfB; ancestorOfB = ancestorOfB->ParentInComposedTree())
        {
          if (ancestorOfA == ancestorOfB)
          {
            return ancestorOfA;
          }
        }
      }
      return nullptr;
    }

    KRYS_NODISCARD RefPtr<Node> TargetNodeForClickEvent(Node *mousePressNode, Node *mouseReleaseNode) noexcept
    {
      if (!mousePressNode || !mouseReleaseNode)
      {
        return nullptr;
      }

      if (mousePressNode == mouseReleaseNode)
      {
        return ShareRefPtr(mouseReleaseNode);
      }

      // If mousePressNode and mouseReleaseNode differ, we should fire the event at their common ancestor if
      // there is one.
      if (&mousePressNode->NodeDocument() == &mouseReleaseNode->NodeDocument())
      {
        if (auto *commonAncestor = CommonInclusiveAncestorInComposedTree(*mousePressNode, *mouseReleaseNode))
        {
          return ShareRefPtr(commonAncestor);
        }
      }

      auto *mouseReleaseShadowHost = dom::TreeTraversal::ShadowHost(*mouseReleaseNode);
      if (mouseReleaseShadowHost && mouseReleaseShadowHost == dom::TreeTraversal::ShadowHost(*mousePressNode))
      {
        // We want to dispatch the click to the shadow tree host element to give listeners the illusion that
        // the shadow tree is a single element. For example, we want to give the illusion that <input
        // type="range"> is a single element even though it is a composition of multiple shadom tree elements.
        return ShareRefPtr(mouseReleaseShadowHost);
      }

      return nullptr;
    }

    KRYS_NODISCARD bool ShouldRefetchEventTarget(const MouseEventWithHitTestResults &mouseEvent) noexcept
    {
      auto *targetNode = mouseEvent.TargetNode();
      krys_debug_assert(targetNode);
      if (!targetNode->ParentNode())
      {
        return true;
      }
      auto *shadowRoot = DynamicDowncast<ShadowRoot>(*targetNode);
      return shadowRoot && shadowRoot->Host() && Is<HTMLInputElement>(*shadowRoot->Host());
    }

    KRYS_NODISCARD html::FocusDirection FocusDirectionForKey(const DOMString &key) noexcept
    {
      if (key == u8"ArrowDown")
      {
        return html::FocusDirection::Down;
      }
      if (key == u8"ArrowUp")
      {
        return html::FocusDirection::Up;
      }
      if (key == u8"ArrowLeft")
      {
        return html::FocusDirection::Left;
      }
      if (key == u8"ArrowRight")
      {
        return html::FocusDirection::Right;
      }
      return html::FocusDirection::None;
    }

    KRYS_NODISCARD Scrollbar *ScrollbarForMouseEvent(const MouseEventWithHitTestResults &mouseEvent,
                                                     FrameView *view) noexcept
    {
      if (view)
      {
        if (auto *scrollbar = view->ScrollbarAtPoint(FlooredPointI(mouseEvent.Event().Position())))
        {
          return scrollbar;
        }
      }
      return mouseEvent.GetScrollbar();
    }

    KRYS_NODISCARD RefPtr<Element> GetElementOrAncestorElementForNode(Node *targetNode) noexcept
    {
      while (targetNode)
      {
        if (auto *asElement = DynamicDowncast<Element>(targetNode))
        {
          return ShareRefPtr(asElement);
        }
        targetNode = targetNode->ParentInComposedTree();
      }
      return nullptr;
    }
  }

  EventHandler::EventHandler(Frame &frame) noexcept
      : _frame(frame), _autoscrollController(CreateUnique<AutoscrollController>()),
        _fakeMouseMoveEventTimer(*this, &EventHandler::FakeMouseMoveEventTimerFired),
        _hoverTimer(*this, &EventHandler::HoverTimerFired)
  {
  }

  EventHandler::~EventHandler() noexcept = default;

  namespace
  {
    KRYS_NODISCARD bool HasCapturingBoundaryListenerOn(const EventTarget &target,
                                                       Span<const DOMStringAtom> types) noexcept
    {
      return std::ranges::any_of(types, [&](const DOMStringAtom &type)
                                 { return target.HasCapturingEventListener(type); });
    }

    KRYS_NODISCARD bool HasCapturingBoundaryListenerOnShadowRoot(const Element &element,
                                                                 Span<const DOMStringAtom> types) noexcept
    {
      auto &root = element.TreeScope().RootNode();
      return Is<ShadowRoot>(root) && HasCapturingBoundaryListenerOn(root, types);
    }
  }

  bool EventHandler::HasBoundaryListener(const Element &element, Span<const DOMStringAtom> types) noexcept
  {
    return std::ranges::any_of(types,
                               [&](const DOMStringAtom &type) { return element.HasEventListener(type); })
           || HasCapturingBoundaryListenerOnShadowRoot(element, types);
  }

  bool EventHandler::HasCapturingBoundaryListener(const Element &element,
                                                  Span<const DOMStringAtom> types) noexcept
  {
    return HasCapturingBoundaryListenerOn(element, types)
           || HasCapturingBoundaryListenerOnShadowRoot(element, types);
  }

  bool EventHandler::HasCapturingBoundaryListenerAbove(const Element &element,
                                                       Span<const DOMStringAtom> types) noexcept
  {
    if (HasCapturingBoundaryListenerOnShadowRoot(element, types))
    {
      return true;
    }
    for (auto *ancestor = element.ParentElementInComposedTree(); ancestor;
         ancestor = ancestor->ParentElementInComposedTree())
    {
      if (HasCapturingBoundaryListener(*ancestor, types))
      {
        return true;
      }
    }
    const auto &document = element.NodeDocument();
    if (HasCapturingBoundaryListenerOn(document, types))
    {
      return true;
    }
    auto *window = document.Window();
    return window && HasCapturingBoundaryListenerOn(*window, types);
  }

  void EventHandler::ResizeLayerDestroyed() noexcept
  {
    krys_debug_assert(_resizeLayer);
    _resizeLayer = nullptr;
  }

  void EventHandler::SetCapturingMouseEventsElement(RefPtr<Element> element) noexcept
  {
    _capturingMouseEventsElement = krys::move(element);
  }

  void EventHandler::PointerCaptureElementDidChange(Element *element) noexcept
  {
    if (_capturingMouseEventsElement.get() == element)
    {
      return;
    }

    SetCapturingMouseEventsElement(ShareRefPtr(element));

    // Click events should be aware of pointer capture, too.
    if (element && _clickNode)
    {
      _clickCaptureElement = ShareRefPtr(element);
    }

    // Since `UpdateMouseEventTargetNode` will dispatch boundary events, call it only when
    // pointer capture is received. When capture is released, the PointerCaptureController
    // already handles the appropriate boundary events (pointerout and pointerleave from
    // the captured element).
    if (element)
    {
      UpdateMouseEventTargetNode(event_names::GotPointerCapture, element, _lastPlatformMouseEvent,
                                 FireMouseOverOut::Yes);
    }
  }

  HitTestResult EventHandler::HitTestResultAtPoint(const LayoutPoint &point,
                                                   EnumSet<HitTestRequest::Type> hitType) const noexcept
  {
    Ref frame = ShareRef(_frame);

    auto result = HitTestResult {point};
    RefPtr<web::Document> document = ShareRefPtr(frame->Document());
    if (!document)
    {
      return result;
    }

    // We should always start hit testing a clean tree.
    (void)document->UpdateLayout();

    HitTestRequest request(hitType);
    document->HitTest(request, result);
    if (!request.ReadOnly())
    {
      RefPtr<Element> targetElement = ShareRefPtr(result.TargetElement());
      document->UpdateHoverActiveState(request, targetElement.get());
    }

    // (There are no image overlays; see DIFFERENCES.md.)
    if (request.DisallowsUserAgentShadowContent())
    {
      result.SetToNonUserAgentShadowAncestor();
    }

    return result;
  }

  void EventHandler::Clear() noexcept
  {
    _hoverTimer.Stop();
    _resizedElement = nullptr;
    _resizeLayer = nullptr;
    _capturingMouseEventsElement = nullptr;
    ClearElementUnderMouse();
    _lastElementUnderMouse = nullptr;
    _ancestorsOfLastElementUnderMouse.clear();
    _mouseMoveTargetOverride = nullptr;
    _lastScrollbarUnderMouse = nullptr;
    _clickCount = 0;
    _clickNode = nullptr;
    _clickCaptureElement = nullptr;
    _lastKnownMousePosition = null;
    _lastKnownMouseGlobalPosition = null;
    _mousePressNode = nullptr;
    _mousePressed = false;
    _mouseDownMayStartSelect = false;
    _mouseDownWasSingleClickInSelection = false;
    _selectionInitiationState = HaveNotStartedSelection;
    _mouseDownMayStartAutoscroll = false;
    _dragStartSelection = null;
    _dragTarget = nullptr;
    _shouldOnlyFireDragOverEvent = false;
    _capturesDragging = false;
    _maxMouseMovedDuration = {};
    _originatingTouchPointTargets.clear();
    _originatingTouchPointDocument = nullptr;
    _originatingTouchPointTargetKey = 0;
    _touchPressed = false;
    _didStartDrag = false;
    CancelFakeMouseMoveEvent();
  }

  void EventHandler::NodeWillBeRemoved(Node &nodeToBeRemoved) noexcept
  {
    auto contains = [&](Node *node)
    {
      return node && dom::TreeQueries::IsShadowIncludingInclusiveAncestor(nodeToBeRemoved, *node);
    };

    if (contains(_clickNode.get()))
    {
      _clickNode = nullptr;
    }

    if (contains(_elementUnderMouse.get()))
    {
      if (auto *elementBeingRemoved = DynamicDowncast<Element>(nodeToBeRemoved))
      {
        _mouseMoveTargetOverride = ShareRefPtr(elementBeingRemoved->ParentElementInComposedTree());
      }
    }

    if (contains(_lastElementUnderMouse.get()))
    {
      _lastElementUnderMouse = nullptr;
    }

    if (contains(_clickCaptureElement.get()))
    {
      _clickCaptureElement = nullptr;
    }

    // Ancestors are held strongly, so the removed ones are dropped here.
    std::erase_if(_ancestorsOfLastElementUnderMouse,
                  [&](const RefPtr<Element> &element) { return contains(element.get()); });
  }

  void EventHandler::SetLastKnownMousePosition(PointD position, PointD globalPosition) noexcept
  {
    _lastKnownMousePosition = position;
    _lastKnownMouseGlobalPosition = globalPosition;
  }

  bool EventHandler::HandleMousePressEvent(const PlatformMouseEvent &platformMouseEvent) noexcept
  {
    Ref frame = ShareRef(_frame);
    RefPtr<FrameView> protectedView = ShareRefPtr(frame->View());

    // FIXME: Page overlays and synthetic touch events.

    // A press is an activation-triggering input event: the window is notified before the event is dispatched.
    // https://html.spec.whatwg.org/multipage/interaction.html#activation-triggering-input-event
    if (auto *window = frame->Window())
    {
      window->NotifyActivated();
    }

    if (auto &pointerLockController = frame->GetPointerLockController(); pointerLockController.IsLocked())
    {
      pointerLockController.DispatchLockedMouseEvent(platformMouseEvent, event_names::MouseDown);
      return true;
    }

    CancelFakeMouseMoveEvent();

    _mousePressed = true;
    _capturesDragging = true;
    SetLastKnownMousePosition(platformMouseEvent.Position(), platformMouseEvent.GlobalPosition());
    _mouseDownTimestamp = platformMouseEvent.Timestamp();
    _mouseDownMayStartDrag = false;
    _mouseDownMayStartSelect = false;
    _mouseDownMayStartAutoscroll = false;
    if (auto *view = frame->View())
    {
      _mouseDownContentsPosition =
        LayoutPoint(view->WindowToContents(FlooredPointI(platformMouseEvent.Position())));
    }
    else
    {
      InvalidateClick();
      return false;
    }

    // Save the document point we generate in case the window coordinate is invalidated by what happens
    // when we dispatch the event.
    PointD documentPoint = DocumentPointForWindowPoint(*frame, platformMouseEvent.Position());
    auto *document = frame->Document();
    if (!document)
    {
      InvalidateClick();
      return false;
    }
    MouseEventWithHitTestResults mouseEvent = document->PrepareMouseEvent(
      HitTestRequest({HitTestRequest::Type::Active, HitTestRequest::Type::DisallowUserAgentShadowContent}),
      documentPoint, platformMouseEvent);

    if (!mouseEvent.TargetNode())
    {
      InvalidateClick();
      return false;
    }

    _mousePressNode = ShareRefPtr(mouseEvent.TargetNode());
    document->SetSequentialFocusNavigationStartingPoint(mouseEvent.TargetNode());

    RefPtr<Scrollbar> scrollbar = ShareRefPtr(ScrollbarForMouseEvent(mouseEvent, frame->View()));
    UpdateLastScrollbarUnderMouse(scrollbar.get(), SetOrClearLastScrollbar::Set);
    bool passedToScrollbar = scrollbar && PassMousePressEventToScrollbar(mouseEvent, scrollbar.get());

    // A press while panning only stops it: the click mustn't go on to do what it would, like follow a link.
    bool isPanScrollInProgress = PanScrollInProgress();
    StopAutoscrollTimer();
    if (isPanScrollInProgress)
    {
      InvalidateClick();
      return true;
    }

    _clickCount = platformMouseEvent.ClickCount();
    _clickNode = ShareRefPtr(mouseEvent.TargetNode());

    auto pointInDocument = PointF(mouseEvent.GetHitTestResult().PointInInnerNodeFrame());
    if (auto *element = ElementResizedAt(_clickNode.get(), pointInDocument))
    {
      _resizedElement = CreateWeakPtr(element);
      _offsetFromResizeCorner = OffsetFromResizeCorner(*element, pointInDocument);
      RefPtr<Node> resizedNode = _clickNode;
      (void)DispatchMouseEvent(event_names::MouseDown, resizedNode.get(), _clickCount, platformMouseEvent,
                               FireMouseOverOut::Yes);
      return true;
    }

    auto *layer = _clickNode && _clickNode->Renderer() ? _clickNode->Renderer()->EnclosingLayer() : nullptr;
    auto localPoint = RoundedPointI(mouseEvent.GetHitTestResult().LocalPoint());
    if (layer && layer->IsPointInResizeControl(localPoint))
    {
      layer->SetInResizeMode(true);
      _resizeLayer = CreateWeakPtr(layer);
      _offsetFromResizeCorner = LayoutSize(layer->OffsetFromResizeCorner(localPoint));
      RefPtr<Node> resizedNode = ShareRefPtr(mouseEvent.TargetNode());
      (void)DispatchMouseEvent(event_names::MouseDown, resizedNode.get(), _clickCount, platformMouseEvent,
                               FireMouseOverOut::Yes);
      return true;
    }

    _frame.Document()->Selection().SetCaretBlinkingSuspended(true);

    RefPtr<Node> targetNode = ShareRefPtr(mouseEvent.TargetNode());
    bool swallowEvent = !DispatchMouseEvent(event_names::MouseDown, targetNode.get(), _clickCount,
                                            platformMouseEvent, FireMouseOverOut::Yes);
    if (!swallowEvent || mouseEvent.GetScrollbar())
    {
      _capturesDragging = true;
    }
    else
    {
      _capturesDragging = _capturesDragging ? CapturesDragging::InabilityReason::Unknown
                                            : _capturesDragging.GetInabilityReason();
    }

    // If the hit testing originally determined the event was in a scrollbar, refetch the
    // MouseEventWithHitTestResults in case the scrollbar widget was destroyed when the mouse event was
    // handled.
    if (mouseEvent.GetScrollbar())
    {
      const bool wasLastScrollBar = mouseEvent.GetScrollbar() == _lastScrollbarUnderMouse.get();
      mouseEvent = document->PrepareMouseEvent(HitTestRequest(), documentPoint, platformMouseEvent);
      if (wasLastScrollBar && mouseEvent.GetScrollbar() != _lastScrollbarUnderMouse.get())
      {
        _lastScrollbarUnderMouse = nullptr;
      }
    }

    if (!swallowEvent && ShouldRefetchEventTarget(mouseEvent))
    {
      mouseEvent = document->PrepareMouseEvent(HitTestRequest(), documentPoint, platformMouseEvent);
    }

    if (!swallowEvent)
    {
      if (passedToScrollbar)
      {
        swallowEvent = true;
      }
      else
      {
        swallowEvent = HandleMousePressEvent(mouseEvent);
      }
    }
    return swallowEvent;
  }

  bool EventHandler::MouseMoved(const PlatformMouseEvent &event) noexcept
  {
    Ref frame = ShareRef(_frame);
    RefPtr<FrameView> protectedView = ShareRefPtr(frame->View());

    // The longest a move took to handle.
    auto start = MonotonicTime::Now();

    // FIXME: Page overlays, and telling the Krystal.Web client the mouse moved over an element.
    HitTestResult hitTestResult;
    bool result = HandleMouseMoveEvent(event, &hitTestResult);

    _maxMouseMovedDuration = std::max(_maxMouseMovedDuration, MonotonicTime::Now() - start);
    return result;
  }

  bool EventHandler::HandleMouseMoveEvent(const PlatformMouseEvent &platformMouseEvent,
                                          HitTestResult *hitTestResult) noexcept
  {
    CancelFakeMouseMoveEvent();

    Ref frame = ShareRef(_frame);
    RefPtr<FrameView> protectedView = ShareRefPtr(frame->View());

    // FIXME: Synthetic touch events, hover timers, fake mouse moves and frame set resizing.

    if (auto &pointerLockController = frame->GetPointerLockController(); pointerLockController.IsLocked())
    {
      pointerLockController.DispatchLockedMouseEvent(platformMouseEvent, event_names::MouseMove);
      return true;
    }

    SetLastKnownMousePosition(platformMouseEvent.Position(), platformMouseEvent.GlobalPosition());

    // Send events right to a scrollbar if the mouse is pressed.
    if (RefPtr<Scrollbar> lastScrollbarUnderMouse = _lastScrollbarUnderMouse;
        lastScrollbarUnderMouse && _mousePressed)
    {
      return lastScrollbarUnderMouse->MouseMoved(platformMouseEvent);
    }

    EnumSet<HitTestRequest::Type> hitType {HitTestRequest::Type::Move,
                                           HitTestRequest::Type::DisallowUserAgentShadowContent,
                                           HitTestRequest::Type::AllowFrameScrollbars};
    if (_mousePressed)
    {
      hitType.Add(HitTestRequest::Type::Active);
    }

    // Treat any mouse move events as readonly if the user is currently touching the screen.
    if (_touchPressed)
    {
      hitType.Add(HitTestRequest::Type::Active);
      hitType.Add(HitTestRequest::Type::ReadOnly);
    }

    MouseEventWithHitTestResults mouseEvent = PrepareMouseEvent(HitTestRequest(hitType), platformMouseEvent);
    if (hitTestResult)
    {
      *hitTestResult = mouseEvent.GetHitTestResult();
    }

    if (RefPtr<Element> resizedElement = ShareRefPtr(_resizedElement.get()))
    {
      auto pointInDocument =
        PointF(frame->View()->WindowToContents(FlooredPointI(platformMouseEvent.Position())));
      if (_mousePressed)
      {
        ResizeBoxTo(*resizedElement, pointInDocument, _offsetFromResizeCorner);
      }
      if (const auto *style = RenderedStyleOf(*resizedElement);
          style && css::computed::ShouldPlaceVerticalScrollbarOnLeft(*style))
      {
        // Its left edge may stay where it is, and its corner with it.
        _offsetFromResizeCorner.SetWidth(OffsetFromResizeCorner(*resizedElement, pointInDocument).Width());
      }
    }
    else if (auto *resizeLayer = _resizeLayer.get(); resizeLayer && resizeLayer->InResizeMode())
    {
      resizeLayer->Resize(platformMouseEvent, _offsetFromResizeCorner);

      if (css::computed::ShouldPlaceVerticalScrollbarOnLeft(resizeLayer->Renderer().Style()))
      {
        auto absolutePoint = frame->View()->WindowToContents(FlooredPointI(platformMouseEvent.Position()));
        auto localPoint = RoundedPointI(resizeLayer->AbsoluteToContents(LayoutPoint(absolutePoint)));
        _offsetFromResizeCorner.SetWidth(LayoutUnit(resizeLayer->OffsetFromResizeCorner(localPoint).Width()));
      }
    }
    else
    {
      RefPtr<Scrollbar> scrollbar = ShareRefPtr(mouseEvent.GetScrollbar());
      UpdateLastScrollbarUnderMouse(scrollbar.get(), _mousePressed ? SetOrClearLastScrollbar::Clear
                                                                   : SetOrClearLastScrollbar::Set);

      // Handle hover effects on platforms that support visual feedback on scrollbar hovering.
      if (!_mousePressed && scrollbar)
      {
        (void)scrollbar->MouseMoved(platformMouseEvent);
      }
    }

    if (auto *view = frame->View())
    {
      UpdateCursor(*view, mouseEvent.GetHitTestResult(), platformMouseEvent.ShiftKey());
    }

    RefPtr<Node> targetNode = ShareRefPtr(mouseEvent.TargetNode());
    bool swallowEvent = !DispatchMouseEvent(event_names::MouseMove, targetNode.get(), 0, platformMouseEvent,
                                            FireMouseOverOut::Yes);

    if (!swallowEvent
        || (!_capturesDragging
            && _capturesDragging.GetInabilityReason()
                 == CapturesDragging::InabilityReason::MouseMoveIsCancelled))
    {
      swallowEvent = HandleMouseDraggedEvent(mouseEvent);
    }

    return swallowEvent;
  }

  void EventHandler::CancelMousePress() noexcept
  {
    if (auto *document = _frame.Document())
    {
      document->Selection().SetCaretBlinkingSuspended(false);
    }
    if (AutoscrollInProgress())
    {
      StopAutoscrollTimer();
    }

    _mousePressed = false;
    _capturesDragging = false;
    _mouseDownMayStartDrag = false;
    _mouseDownMayStartSelect = false;
    _mouseDownMayStartAutoscroll = false;

    _resizedElement = nullptr;
    if (auto *resizeLayer = _resizeLayer.get())
    {
      resizeLayer->SetInResizeMode(false);
      _resizeLayer = nullptr;
    }

    InvalidateClick();
  }

  void EventHandler::InvalidateClick() noexcept
  {
    _clickCount = 0;
    _clickNode = nullptr;
    _clickCaptureElement = nullptr;
  }

  bool EventHandler::SwallowAnyClickEvent(
    const PlatformMouseEvent &platformMouseEvent, const MouseEventWithHitTestResults &mouseEvent,
    IgnoreAncestorNodesForClickEvent ignoreAncestorNodesForClickEvent) noexcept
  {
    if (!_clickCount)
    {
      return false;
    }

    RefPtr<Node> nodeToClick;
    if (ignoreAncestorNodesForClickEvent == IgnoreAncestorNodesForClickEvent::Yes)
    {
      if (mouseEvent.TargetNode() == _clickNode.get())
      {
        nodeToClick = _clickNode;
      }
    }
    else
    {
      RefPtr<Node> clickNode = _clickNode;
      nodeToClick = TargetNodeForClickEvent(clickNode.get(), mouseEvent.TargetNode());
    }

    if (!nodeToClick && !_clickCaptureElement)
    {
      return false;
    }

    // The auxclick event should only be fired for the non-primary pointer buttons.
    // In the case of right button, the auxclick event is dispatched after any contextmenu event.
    //
    // The click event should only be fired for the primary pointer button.
    bool isPrimaryPointerButton = platformMouseEvent.Button() == MouseButton::Left;
    DOMStringAtom eventName(isPrimaryPointerButton ? event_names::Click : event_names::AuxClick);

    bool swallowed = false;
    RefPtr<Element> clickCaptureElement = std::exchange(_clickCaptureElement, nullptr);
    if (clickCaptureElement)
    {
      UpdateMouseEventTargetNode(eventName, nodeToClick.get(), platformMouseEvent, FireMouseOverOut::Yes);
      swallowed =
        !DispatchAnyClickEvent(eventName, clickCaptureElement.get(), _clickCount, platformMouseEvent);
    }
    else if (nodeToClick)
    {
      swallowed = !DispatchMouseEvent(eventName, nodeToClick.get(), _clickCount, platformMouseEvent,
                                      FireMouseOverOut::No);
    }

    // FIXME: Telling the Krystal.Web client about the click (didDispatchClickEvent), once it wants to know.
    return swallowed;
  }

  bool EventHandler::DispatchAnyClickEvent(DOMStringAtom eventType, Node *clickNode, int32 clickCount,
                                           const PlatformMouseEvent &platformMouseEvent) noexcept
  {
    if (clickNode)
    {
      if (RefPtr<Element> node = ShareRefPtr(DynamicDowncast<Element>(clickNode)))
      {
        return node->DispatchMouseEvent(platformMouseEvent, krys::move(eventType), clickCount).Dispatched
               == Element::EventIsDispatched::Yes;
      }
    }
    return false;
  }

  bool EventHandler::HandleMouseReleaseEvent(const PlatformMouseEvent &platformMouseEvent) noexcept
  {
    Ref frame = ShareRef(_frame);
    RefPtr<FrameView> protectedView = ShareRefPtr(frame->View());

    frame->Document()->Selection().SetCaretBlinkingSuspended(false);

    if (auto &pointerLockController = frame->GetPointerLockController(); pointerLockController.IsLocked())
    {
      pointerLockController.DispatchLockedMouseEvent(platformMouseEvent, event_names::MouseUp);
      return true;
    }

    // FIXME: Page overlays, synthetic touch events and user gestures.

    _autoscrollController->HandleMouseReleaseEvent(platformMouseEvent);

    _mousePressed = false;
    SetLastKnownMousePosition(platformMouseEvent.Position(), platformMouseEvent.GlobalPosition());

    // FIXME: Frame set resizing and immediate actions.

    if (RefPtr<Scrollbar> lastScrollbarUnderMouse = _lastScrollbarUnderMouse)
    {
      InvalidateClick();
      (void)lastScrollbarUnderMouse->MouseUp(platformMouseEvent);
      RefPtr<Element> lastElementUnderMouse = _lastElementUnderMouse;
      return !DispatchMouseEvent(event_names::MouseUp, lastElementUnderMouse.get(), _clickCount,
                                 platformMouseEvent, FireMouseOverOut::No);
    }

    MouseEventWithHitTestResults mouseEvent = PrepareMouseEvent(
      HitTestRequest({HitTestRequest::Type::Release, HitTestRequest::Type::DisallowUserAgentShadowContent}),
      platformMouseEvent);

    // FIXME: Mouse capture.

    RefPtr<Node> targetNode = ShareRefPtr(mouseEvent.TargetNode());
    bool swallowMouseUpEvent = !DispatchMouseEvent(event_names::MouseUp, targetNode.get(), _clickCount,
                                                   platformMouseEvent, FireMouseOverOut::Yes);

    bool swallowClickEvent =
      SwallowAnyClickEvent(platformMouseEvent, mouseEvent, IgnoreAncestorNodesForClickEvent::No);

    _resizedElement = nullptr;
    if (auto *resizeLayer = _resizeLayer.get())
    {
      resizeLayer->SetInResizeMode(false);
      _resizeLayer = nullptr;
    }

    bool swallowMouseReleaseEvent = false;
    if (!swallowMouseUpEvent)
    {
      swallowMouseReleaseEvent = HandleMouseReleaseEvent(mouseEvent);
    }

    InvalidateClick();

    return swallowMouseUpEvent || swallowClickEvent || swallowMouseReleaseEvent;
  }

  MouseEventWithHitTestResults EventHandler::PrepareMouseEvent(const HitTestRequest &request,
                                                               const PlatformMouseEvent &mouseEvent) noexcept
  {
    _lastPlatformMouseEvent = mouseEvent;
    _lastKnownModifiers = mouseEvent.Modifiers();
    Ref frame = ShareRef(_frame);
    krys_assert(frame->Document());
    return frame->Document()->PrepareMouseEvent(
      request, DocumentPointForWindowPoint(*frame, mouseEvent.Position()), mouseEvent);
  }

  List<ScrollableArea *> EventHandler::ScrollableAreasEnclosing(Node *node) const noexcept
  {
    List<ScrollableArea *> areas;
    auto *frameView = _frame.View();
    if (!node || !frameView)
    {
      return areas;
    }

    if (const auto *tree = frameView->ScrollContainers())
    {
      for (auto *ancestor = node; ancestor; ancestor = ancestor->ParentInComposedTree())
      {
        auto fragments = frameView->Placement()->FragmentsOf(*ancestor);
        if (fragments.empty())
        {
          continue;
        }
        const auto *element = DynamicDowncast<Element>(*ancestor);
        auto around = element ? tree->ElementsFrom(*element) : List<Element *> {};
        if (around.empty())
        {
          around = tree->ElementsFrom(tree->IndexAround(fragments.front().GeneratingBox()));
        }
        for (auto *scrolledElement : around)
        {
          if (auto *scroller = frameView->ScrollerOf(*scrolledElement))
          {
            areas.push_back(scroller);
          }
        }
        break;
      }
      areas.push_back(frameView);
      return areas;
    }

    // The innermost scrolling layer, or list box, the node is in.
    RenderLayer *scrollableLayer = nullptr;
    for (auto *ancestor = node; ancestor; ancestor = dom::TreeTraversal::ParentOrShadowHostNode(*ancestor))
    {
      if (Is<HTMLHtmlElement>(*ancestor) || Is<Document>(*ancestor))
      {
        break;
      }

      auto *renderer = ancestor->Renderer();
      if (!renderer)
      {
        continue;
      }

      if (auto *renderListBox = DynamicDowncast<RenderListBox>(*renderer))
      {
        auto *scrollableArea = static_cast<ScrollableArea *>(renderListBox);
        if (scrollableArea->IsScrollableOrRubberbandable())
        {
          areas.push_back(scrollableArea);
          // The list box's own layer doesn't scroll it: the scrollers around it come next.
          auto *ownLayer = renderListBox->Layer();
          scrollableLayer =
            ownLayer ? ownLayer->EnclosingScrollableLayer(ExcludeSelf, CrossFrameBoundaries::No)
                     : renderListBox->EnclosingLayer()->EnclosingScrollableLayer(IncludeSelf,
                                                                                 CrossFrameBoundaries::No);
          break;
        }
      }

      auto *layer = renderer->EnclosingLayer();
      if (!layer)
      {
        return areas;
      }

      if (auto *enclosing = layer->EnclosingScrollableLayer(IncludeSelf, CrossFrameBoundaries::No);
          enclosing && !enclosing->IsRenderViewLayer())
      {
        scrollableLayer = enclosing;
        break;
      }
    }

    // Then each scroller around it, by containing block, as they clip it.
    for (auto *layer = scrollableLayer; layer && !layer->IsRenderViewLayer();
         layer = layer->EnclosingScrollableLayer(ExcludeSelf, CrossFrameBoundaries::No))
    {
      if (auto *scrollableArea = layer->GetScrollableArea())
      {
        areas.push_back(scrollableArea);
      }
    }

    areas.push_back(frameView);
    return areas;
  }

  void EventHandler::NotifyScrollableAreasOfMouseEvents(const DOMStringAtom &eventType,
                                                        Element *lastElementUnderMouse,
                                                        Element *elementUnderMouse) noexcept
  {
    auto lastAreas = ScrollableAreasEnclosing(lastElementUnderMouse);
    auto areas = ScrollableAreasEnclosing(elementUnderMouse);
    auto contains = [](const List<ScrollableArea *> &list, ScrollableArea *area)
    {
      return std::ranges::find(list, area) != list.end();
    };

    // The areas the mouse left, innermost first.
    for (auto *area : lastAreas)
    {
      if (!contains(areas, area))
      {
        area->MouseExitedContentArea();
      }
    }

    // The areas it entered, outermost first; those it was already in hear it moved.
    for (auto *area : std::ranges::reverse_view(areas))
    {
      if (!contains(lastAreas, area))
      {
        area->MouseEnteredContentArea();
      }
      else if (eventType == event_names::MouseMove)
      {
        area->MouseMovedInContentArea();
      }
    }
  }

  void EventHandler::UpdateMouseEventTargetNode(DOMStringAtom eventType, Node *targetNode,
                                                const PlatformMouseEvent &platformMouseEvent,
                                                FireMouseOverOut fireMouseOverOut) noexcept
  {
    Ref frame = ShareRef(_frame);

    // If we're capturing, we always go right to that element.
    if (_capturingMouseEventsElement)
    {
      _elementUnderMouse = _capturingMouseEventsElement;
    }
    else
    {
      // If the target node is a non-element, dispatch on the parent.
      _elementUnderMouse = GetElementOrAncestorElementForNode(targetNode);
    }

    krys_debug_assert(!_elementUnderMouse || &_elementUnderMouse->NodeDocument() == frame->Document());
    krys_debug_assert(!_lastElementUnderMouse
                      || &_lastElementUnderMouse->NodeDocument() == frame->Document());

    // Fire mouseout/mouseover if the mouse has shifted to a different node.
    if (fireMouseOverOut == FireMouseOverOut::Yes)
    {
      NotifyScrollableAreasOfMouseEvents(krys::move(eventType), _lastElementUnderMouse.get(),
                                         _elementUnderMouse.get());

      if (_lastElementUnderMouse && &_lastElementUnderMouse->NodeDocument() != frame->Document())
      {
        _lastElementUnderMouse = nullptr;
      }

      if (_lastElementUnderMouse != _elementUnderMouse)
      {
        List<Ref<Element>> leftElementsChain;
        for (Element *element = _lastElementUnderMouse.get(); element;
             element = element->ParentElementInComposedTree())
        {
          leftElementsChain.push_back(ShareRef(*element));
        }
        List<RefPtr<Element>> elementsUnderMouse;
        for (Element *element = _elementUnderMouse.get(); element;
             element = element->ParentElementInComposedTree())
        {
          elementsUnderMouse.push_back(ShareRefPtr(element));
        }

        List<RefPtr<Element>> enteredElementsChain = elementsUnderMouse;
        if (!leftElementsChain.empty() && !enteredElementsChain.empty()
            && leftElementsChain.back().get() == enteredElementsChain.back().get())
        {
          size_t minHeight = std::min(leftElementsChain.size(), enteredElementsChain.size());
          size_t i;
          for (i = 0; i < minHeight; ++i)
          {
            auto &enteredElement = enteredElementsChain[enteredElementsChain.size() - i - 1];
            if (leftElementsChain[leftElementsChain.size() - i - 1].get() != enteredElement.get())
            {
              break;
            }
          }
          leftElementsChain.erase(leftElementsChain.end() - static_cast<ptrdiff_t>(i),
                                  leftElementsChain.end());
          enteredElementsChain.erase(enteredElementsChain.end() - static_cast<ptrdiff_t>(i),
                                     enteredElementsChain.end());
        }

        // Enter and leave events (and the pointer events dispatched with them) go only to the elements a
        // listener would see them on, as they don't bubble.
        const std::array<DOMStringAtom, 2> leaveTypes {event_names::MouseLeave, event_names::PointerLeave};
        const std::array<DOMStringAtom, 2> enterTypes {event_names::MouseEnter, event_names::PointerEnter};
        RemoveBoundaryTargetsWithoutListeners(leftElementsChain, leaveTypes);
        RemoveBoundaryTargetsWithoutListeners(enteredElementsChain, enterTypes);

        if (RefPtr<Element> lastElementUnderMouse = _lastElementUnderMouse)
        {
          (void)lastElementUnderMouse->DispatchMouseEvent(platformMouseEvent, event_names::MouseOut, 0,
                                                          _elementUnderMouse.get());
        }

        for (auto &chain : leftElementsChain)
        {
          (void)chain->DispatchMouseEvent(platformMouseEvent, event_names::MouseLeave, 0,
                                          _elementUnderMouse.get());
        }

        if (RefPtr<Element> elementUnderMouse = _elementUnderMouse)
        {
          (void)elementUnderMouse->DispatchMouseEvent(platformMouseEvent, event_names::MouseOver, 0,
                                                      _lastElementUnderMouse.get());
        }

        for (auto it = enteredElementsChain.rbegin(); it != enteredElementsChain.rend(); ++it)
        {
          auto &chain = *it;
          if (!chain)
          {
            continue;
          }

          if (!IsElementAnAncestorOfLastElementUnderMouse(chain.get()))
          {
            (void)chain->DispatchMouseEvent(platformMouseEvent, event_names::MouseEnter, 0,
                                            _lastElementUnderMouse.get());
          }
        }

        if (!elementsUnderMouse.empty())
        {
          elementsUnderMouse.erase(elementsUnderMouse.begin());
        }
        _ancestorsOfLastElementUnderMouse = krys::move(elementsUnderMouse);
      }

      // Event handling may have moved the element to a different document.
      if (_elementUnderMouse && &_elementUnderMouse->NodeDocument() != frame->Document())
      {
        ClearElementUnderMouse();
      }

      _lastElementUnderMouse = _elementUnderMouse;
    }
  }

  void EventHandler::ClearElementUnderMouse() noexcept
  {
    _elementUnderMouse = nullptr;
  }

  bool EventHandler::IsElementAnAncestorOfLastElementUnderMouse(Element *element) const noexcept
  {
    if (!element)
    {
      return false;
    }

    return std::ranges::any_of(_ancestorsOfLastElementUnderMouse,
                               [&](const RefPtr<Element> &ancestor) { return ancestor.get() == element; });
  }

  bool EventHandler::DispatchMouseEvent(const DOMStringAtom &eventType, Node *targetNode, int32 clickCount,
                                        const PlatformMouseEvent &platformMouseEvent,
                                        FireMouseOverOut fireMouseOverOut) noexcept
  {
    _mouseMoveTargetOverride = nullptr;

    // FIXME: The window's last user click event (updateLastUserClickEvent).
    UpdateMouseEventTargetNode(eventType, targetNode, platformMouseEvent, fireMouseOverOut);

    bool isMouseDownEvent = eventType == event_names::MouseDown;

    RefPtr<Element> elementUnderMouse = _elementUnderMouse;
    if (eventType == event_names::MouseMove && _mouseMoveTargetOverride)
    {
      // If _mouseMoveTargetOverride is set, targetNode must have been disconnected during the execution of
      // this method. One situation this may occur is an event listener for a boundary event immediately
      // deleting the target node. In this scenario, the `mousemove` event that follows should be sent to the
      // parent node instead.
      // FIXME: Is there a more elegant way to handle this case? Should we do the same for other events
      // besides `mousemove`?
      elementUnderMouse = _mouseMoveTargetOverride;
    }

    if (elementUnderMouse)
    {
      auto result = elementUnderMouse->DispatchMouseEvent(platformMouseEvent, eventType, clickCount);
      _mouseMoveTargetOverride = nullptr;
      _capturesDragging = CapturesDragging::InabilityReason::Unknown;
      if (result.DefaultPrevented == Element::EventIsDefaultPrevented::Yes)
      {
        if (isMouseDownEvent)
        {
          _capturesDragging = CapturesDragging::InabilityReason::MousePressIsCancelled;
        }
        else if (eventType == event_names::MouseMove)
        {
          _capturesDragging = CapturesDragging::InabilityReason::MouseMoveIsCancelled;
        }
      }
      if (result.Dispatched == Element::EventIsDispatched::No)
      {
        return false;
      }
    }

    if (!isMouseDownEvent)
    {
      return true;
    }

    // If clicking on a frame scrollbar, do not make any change to which element is focused.
    if (auto *view = _frame.View();
        view && view->ScrollbarAtPoint(FlooredPointI(platformMouseEvent.Position())))
    {
      return true;
    }

    // Walk up the tree from the element under the mouse to an element to focus, or focus the viewport if
    // there's none.
    // FIXME: A press inside a selected range in the focused element doesn't move the focus, once there's a
    // selection. (Form controls are mouse focusable here, as on GTK and WPE, so the latest focus trigger
    // needs no workaround for those that aren't.)
    RefPtr<Element> element;
    if (RefPtr<Element> pressedElement = _elementUnderMouse)
    {
      element = ShareRefPtr(html::FocusAlgorithms::ClickFocusableInclusiveAncestor(*pressedElement));
    }

    // Only change the focus when clicking scrollbars if it can be transferred to a mouse focusable node.
    if (!element && IsInsideScrollbar(FlooredPointI(platformMouseEvent.Position())))
    {
      return false;
    }

    html::FocusOptions options {.Trigger = html::FocusTrigger::Click};
    if (element)
    {
      html::FocusAlgorithms::FocusingSteps(*element, nullptr, options);
    }
    else if (RefPtr<web::Document> document = ShareRefPtr(_frame.Document()))
    {
      html::FocusAlgorithms::FocusingSteps(*document, nullptr, options);
    }
    // FIXME: Selecting the contents of a shadow host's focus delegate (findTargetAndUpdateFocusAppearance).
    return true;
  }

  void EventHandler::ScheduleScrollEvent() noexcept
  {
    SetFrameWasScrolledByUser();
    if (!_frame.View())
    {
      return;
    }
    if (auto *document = _frame.Document())
    {
      document->AddPendingScrollEventTarget(*document, dom::ScrollEventType::Scroll);
    }
  }

  bool EventHandler::KeyEvent(const PlatformKeyboardEvent &keyEvent) noexcept
  {
    // FIXME: Not treating an unhandled key event as user interaction (userDidInteractWithPage, the last
    // handled user gesture), once there are user gestures.
    return InternalKeyEvent(keyEvent);
  }

  bool EventHandler::InternalKeyEvent(const PlatformKeyboardEvent &initialKeyEvent) noexcept
  {
    using Type = PlatformEvent::Type;

    // A modifier key's own event says whether it's now held.
    _lastKnownModifiers = initialKeyEvent.Modifiers();

    if (PanScrollInProgress())
    {
      // A key pressed while panning stops it, and panning swallows the keys.
      if (initialKeyEvent.GetType() == Type::KeyDown || initialKeyEvent.GetType() == Type::RawKeyDown)
      {
        StopAutoscrollTimer();
      }
      return true;
    }

    if (initialKeyEvent.GetType() == Type::KeyDown && initialKeyEvent.Key() == u8"Escape")
    {
      if (_frame.GetPointerLockController().GetElement())
      {
        _frame.GetPointerLockController().RequestPointerUnlockAndForceCursorVisible();
      }
      // Escape hides any validation message.
      _frame.GetWebClient().HideAnyValidationMessage();
    }

    // Check for cases where we are too early for events -- possible unmatched key up from pressing return in
    // the location bar.
    RefPtr<Element> element = ShareRefPtr(EventTargetElementForDocument(_frame.Document()));
    if (!element)
    {
      return false;
    }

    // A key press other than Escape is an activation-triggering input event: the window is notified before
    // the event is dispatched.
    // https://html.spec.whatwg.org/multipage/interaction.html#activation-triggering-input-event
    if (initialKeyEvent.GetType() != Type::KeyUp && initialKeyEvent.GetType() != Type::Char
        && initialKeyEvent.Key() != u8"Escape")
    {
      if (auto *window = _frame.Window())
      {
        window->NotifyActivated();
      }
    }

    // FIXME: Typing gestures.

    // NOTE: where the host sends the character separately, an access key replaces its keypress.
    if (initialKeyEvent.GetType() == Type::Char && HandleAccessKey(initialKeyEvent))
    {
      return true;
    }

    // FIXME: it would be fair to let an input method handle KeyUp events before DOM dispatch.
    if (initialKeyEvent.GetType() == Type::KeyUp || initialKeyEvent.GetType() == Type::Char)
    {
      return !element->DispatchKeyEvent(initialKeyEvent);
    }

    PlatformKeyboardEvent keyDownEvent = initialKeyEvent;
    if (keyDownEvent.GetType() != Type::RawKeyDown)
    {
      keyDownEvent.DisambiguateKeyDownEvent(Type::RawKeyDown);
    }
    Ref<KeyboardEvent> keydown = KeyboardEvent::Create(keyDownEvent, _frame.Window());

    auto setHasFocusVisibleIfNeeded = [&](Element &element)
    {
      // If the user interacts with the page via the keyboard, the currently focused element should match
      // :focus-visible. Just typing a modifier key is not considered user interaction with the page, but
      // Shift + a (or Caps Lock + a) is considered an interaction.
      bool userHasInteractedViaKeyword =
        keydown->ModifierKeys().empty()
        || ((keydown->ShiftKey() || keydown->CapsLockKey()) && !initialKeyEvent.Text().empty());

      if (element.Focused() && userHasInteractedViaKeyword)
      {
        element.SetHasFocusVisible(true);
      }
    };
    setHasFocusVisibleIfNeeded(*element);

    if (initialKeyEvent.GetType() == Type::RawKeyDown)
    {
      (void)dom::EventDispatcher::DispatchToTarget(*keydown, element.get());
      return keydown->DefaultPrevented() || keydown->DefaultHandled()
             || DefaultKeyboardEventHandler(*keydown);
    }

    // Run input method in advance of DOM event handling. This may result in the IM
    // modifying the page prior the keydown event, but this behaviour is necessary
    // in order to match IE:
    // 1. preventing default handling of keydown and keypress events has no effect on IM input;
    // 2. if an input method handles the event, its keyCode is set to 229 in keydown event.
    _frame.Document()->GetEditor().HandleInputMethodKeydown(*keydown);

    bool handledByInputMethod = keydown->DefaultHandled();

    if (handledByInputMethod)
    {
      keyDownEvent.SetLegacyKeyCode(CompositionEventKeyCode);
      keydown = KeyboardEvent::Create(keyDownEvent, _frame.Window());
      keydown->SetTarget(element);
      keydown->SetIsDefaultEventHandlerIgnored();
    }

    (void)dom::EventDispatcher::DispatchToTarget(*keydown, element.get());
    if (handledByInputMethod)
    {
      _frame.Document()->GetEditor().DidDispatchInputMethodKeydown(*keydown);
      return true;
    }

    // FIXME: The backward compatibility mode, which dispatches a cancelled keypress anyway.
    bool keydownResult =
      keydown->DefaultPrevented() || keydown->DefaultHandled() || DefaultKeyboardEventHandler(*keydown);

    // An access key replaces the keypress, as in Chrome. It runs even if the keydown was cancelled.
    if (HandleAccessKey(initialKeyEvent))
    {
      return true;
    }

    if (keydownResult)
    {
      return keydownResult;
    }

    // Focus may have changed during keydown handling, so refetch element.
    element = ShareRefPtr(EventTargetElementForDocument(_frame.Document()));
    if (!element)
    {
      return false;
    }
    setHasFocusVisibleIfNeeded(*element);

    PlatformKeyboardEvent keyPressEvent = initialKeyEvent;
    keyPressEvent.DisambiguateKeyDownEvent(Type::Char);
    if (keyPressEvent.Text().empty())
    {
      return keydownResult;
    }
    Ref<KeyboardEvent> keypress = KeyboardEvent::Create(keyPressEvent, _frame.Window());
    if (keypress->IsComposing())
    {
      keypress->SetTarget(element);
      (void)_frame.Document()->GetEditor().HandleKeyboardEvent(*keypress);
      return keydownResult;
    }
    (void)dom::EventDispatcher::DispatchToTarget(*keypress, element.get());

    return keydownResult || keypress->DefaultPrevented() || keypress->DefaultHandled()
           || DefaultKeyboardEventHandler(*keypress);
  }

  bool EventHandler::HandleAccessKey(const PlatformKeyboardEvent &event) noexcept
  {
    using Modifier = PlatformEvent::Modifier;
    auto modifiers = event.Modifiers();
    if (!modifiers.contains(Modifier::AltKey) || modifiers.contains(Modifier::ControlKey)
        || modifiers.contains(Modifier::MetaKey))
    {
      return false;
    }

    auto *document = _frame.Document();
    auto element = document ? document->ElementForAccessKey(event.UnmodifiedText()) : nullptr;
    if (!element)
    {
      return false;
    }
    document->UpdateStyleIfNeeded();
    (void)element->AccessKeyAction(false);
    return true;
  }

  bool EventHandler::HandleTextInputEvent(utf8_stringview text, Event *underlyingEvent,
                                          ui_events::TextEventInputType inputType) noexcept
  {
    // Platforms should differentiate real commands like selectAll from text input in disguise (like
    // insertNewline), and avoid dispatching text input events from keydown default handlers.
    krys_debug_assert(!underlyingEvent || !underlyingEvent->IsKeyboardEvent()
                      || underlyingEvent->Type() == event_names::KeyPress);

    RefPtr<EventTarget> target;
    if (underlyingEvent)
    {
      target = underlyingEvent->Target();
    }
    else
    {
      target = ShareRefPtr(EventTargetElementForDocument(_frame.Document()));
    }
    if (!target)
    {
      return false;
    }

    auto event = TextEvent::Create(_frame.Window(), text, inputType);
    event->SetUnderlyingEvent(underlyingEvent);

    (void)dom::EventDispatcher::DispatchToTarget(*event, target.get());
    if (event->DefaultPrevented())
    {
      return false;
    }
    if (event->DefaultHandled())
    {
      return true;
    }
    return _frame.Document()->GetEditor().HandleTextEvent(*event);
  }

  bool EventHandler::DefaultKeyboardEventHandler(KeyboardEvent &event) noexcept
  {
    if (event.Type() == event_names::KeyDown)
    {
      if (_frame.Document()->GetEditor().HandleKeyboardEvent(event))
      {
        return true;
      }

      if (event.Key() == u8"Escape")
      {
        if (auto *window = _frame.Document()->Window())
        {
          // Dialogs and popovers close through their close watchers.
          (void)window->GetCloseWatcherManager().EscapeKeyHandler(event);
        }
        return false;
      }
      // FIXME: Backspace (history navigation).
      if (event.Key() == u8"Tab")
      {
        return DefaultTabEventHandler(event);
      }
      if (event.Key() == u8"PageDown" || event.Key() == u8"PageUp")
      {
        return DefaultPageUpDownEventHandler(event);
      }
      if (event.Key() == u8"Home" || event.Key() == u8"End")
      {
        return DefaultHomeEndEventHandler(event);
      }
      html::FocusDirection direction = FocusDirectionForKey(event.Key());
      if (direction != html::FocusDirection::None)
      {
        return DefaultArrowEventHandler(direction, event);
      }
      return false;
    }
    if (event.Type() == event_names::KeyPress)
    {
      if (_frame.Document()->GetEditor().HandleKeyboardEvent(event))
      {
        return true;
      }
      if (event.CharCode() == ' ')
      {
        return DefaultSpaceEventHandler(event);
      }
    }
    return false;
  }

  bool EventHandler::DefaultKeyboardScrollEventHandler(KeyboardEvent &, ScrollLogicalDirection direction,
                                                       ScrollGranularity granularity) noexcept
  {
    return LogicalScrollRecursively(direction, granularity, nullptr, KeyboardScrollIsAnimated());
  }

  bool EventHandler::DefaultPageUpDownEventHandler(KeyboardEvent &event) noexcept
  {
    krys_debug_assert(event.Type() == event_names::KeyDown);

    if (event.CtrlKey() || event.MetaKey() || event.AltKey() || event.ShiftKey())
    {
      return false;
    }

    ScrollLogicalDirection direction = event.Key() == u8"PageUp"
                                         ? ScrollLogicalDirection::ScrollBlockDirectionBackward
                                         : ScrollLogicalDirection::ScrollBlockDirectionForward;
    return DefaultKeyboardScrollEventHandler(event, direction, ScrollGranularity::Page);
  }

  bool EventHandler::DefaultHomeEndEventHandler(KeyboardEvent &event) noexcept
  {
    krys_debug_assert(event.Type() == event_names::KeyDown);

    if (event.CtrlKey() || event.MetaKey() || event.AltKey() || event.ShiftKey())
    {
      return false;
    }

    ScrollLogicalDirection direction = event.Key() == u8"Home"
                                         ? ScrollLogicalDirection::ScrollBlockDirectionBackward
                                         : ScrollLogicalDirection::ScrollBlockDirectionForward;
    return DefaultKeyboardScrollEventHandler(event, direction, ScrollGranularity::Document);
  }

  bool EventHandler::DefaultSpaceEventHandler(KeyboardEvent &event) noexcept
  {
    krys_debug_assert(event.Type() == event_names::KeyPress);

    if (event.CtrlKey() || event.MetaKey() || event.AltKey())
    {
      return false;
    }

    ScrollLogicalDirection direction = event.ShiftKey() ? ScrollLogicalDirection::ScrollBlockDirectionBackward
                                                        : ScrollLogicalDirection::ScrollBlockDirectionForward;
    if (LogicalScrollOverflow(direction, ScrollGranularity::Page, nullptr, KeyboardScrollIsAnimated()))
    {
      return true;
    }

    RefPtr<FrameView> view = ShareRefPtr(_frame.View());
    if (!view)
    {
      return false;
    }

    return view->LogicalScroll(direction, ScrollGranularity::Page, KeyboardScrollIsAnimated());
  }

  bool EventHandler::DefaultArrowEventHandler(html::FocusDirection focusDirection,
                                              KeyboardEvent &event) noexcept
  {
    krys_debug_assert(event.Type() == event_names::KeyDown);

    if (!_frame.Document()->GetSettings().SpatialNavigationEnabled)
    {
      ScrollLogicalDirection direction = ScrollLogicalDirection::ScrollBlockDirectionForward;
      switch (focusDirection)
      {
        case html::FocusDirection::Down:
          direction = ScrollLogicalDirection::ScrollBlockDirectionForward;
          break;
        case html::FocusDirection::Right:
          direction = ScrollLogicalDirection::ScrollInlineDirectionForward;
          break;
        case html::FocusDirection::Up:
          direction = ScrollLogicalDirection::ScrollBlockDirectionBackward;
          break;
        case html::FocusDirection::Left:
          direction = ScrollLogicalDirection::ScrollInlineDirectionBackward;
          break;
        case html::FocusDirection::None:
        case html::FocusDirection::Backward:
        case html::FocusDirection::Forward:  krys_assert(false); break;
      }
      return DefaultKeyboardScrollEventHandler(event, direction, ScrollGranularity::Line);
    }

    if (event.CtrlKey() || event.MetaKey() || event.ShiftKey())
    {
      return false;
    }

    // Arrows and other possible directional navigation keys can be used in design
    // mode editing.
    if (_frame.Document()->InDesignMode())
    {
      return false;
    }

    return html::FocusAlgorithms::DirectionalNavigation(*_frame.Document(), focusDirection);
  }

  bool EventHandler::ScrollOverflow(ScrollDirection direction, ScrollGranularity granularity,
                                    Node *startingNode) noexcept
  {
    RefPtr<Node> node = ShareRefPtr(startingNode);

    if (!node)
    {
      node = ShareRefPtr(_frame.Document()->FocusedElement());
    }

    if (!node)
    {
      node = _mousePressNode;
    }

    if (node)
    {
      if (const auto *view = _frame.View(); view && _frame.View()->ScrollContainers())
      {
        // (A list box's keys move its selection.)
        auto areas = layout::ListBoxOf(DynamicDowncast<Element>(*node))
                       ? List<ScrollableArea *> {}
                       : ScrollableAreasEnclosing(node.get());
        for (auto *area : areas)
        {
          if (area != view && area->Scroll(direction, granularity))
          {
            SetFrameWasScrolledByUser();
            return true;
          }
        }
        return false;
      }
      auto *r = node->Renderer();
      if (r && !r->IsRenderListBox() && r->EnclosingBox().Scroll(direction, granularity))
      {
        SetFrameWasScrolledByUser();
        return true;
      }
    }

    return false;
  }

  bool EventHandler::ScrollFocused(ScrollDirection direction, ScrollGranularity granularity,
                                   uint32 stepCount) noexcept
  {
    RefPtr<Element> element = ShareRefPtr(_frame.Document()->FocusedElement());
    if (!element)
    {
      return false;
    }
    if (const auto *view = _frame.View(); view && _frame.View()->ScrollContainers())
    {
      return std::ranges::any_of(ScrollableAreasEnclosing(element.get()), [&](ScrollableArea *area)
                                 { return area != view && area->Scroll(direction, granularity, stepCount); });
    }
    auto *renderer = element->Renderer();
    return renderer && renderer->EnclosingBox().Scroll(direction, granularity, stepCount);
  }

  ScrollIsAnimated EventHandler::KeyboardScrollIsAnimated() const noexcept
  {
    return _frame.Document()->GetSettings().ScrollAnimatorEnabled ? ScrollIsAnimated::Yes
                                                                  : ScrollIsAnimated::No;
  }

  bool EventHandler::LogicalScrollOverflow(ScrollLogicalDirection direction, ScrollGranularity granularity,
                                           Node *startingNode, ScrollIsAnimated animated) noexcept
  {
    RefPtr<Node> node = ShareRefPtr(startingNode);

    if (!node)
    {
      node = ShareRefPtr(_frame.Document()->FocusedElement());
    }

    if (!node)
    {
      node = _mousePressNode;
    }

    if (node)
    {
      if (const auto *view = _frame.View(); view && _frame.View()->ScrollContainers())
      {
        auto areas = layout::ListBoxOf(DynamicDowncast<Element>(*node))
                       ? List<ScrollableArea *> {}
                       : ScrollableAreasEnclosing(node.get());
        for (auto *area : areas)
        {
          auto *scroller = DynamicDowncast<ElementScroller>(area);
          const auto *style = scroller ? RenderedStyleOf(scroller->ScrolledElement()) : nullptr;
          if (!style)
          {
            continue;
          }
          auto writingMode = style->GetWritingMode();
          if (scroller->Scroll(
                LogicalToPhysical(direction, writingMode.IsHorizontal(), writingMode.IsBlockFlipped()),
                granularity, 1, animated))
          {
            SetFrameWasScrolledByUser();
            return true;
          }
        }
        return false;
      }
      auto *r = node->Renderer();
      if (r && !r->IsRenderListBox()
          && r->EnclosingBox().LogicalScroll(direction, granularity, 1, nullptr, animated))
      {
        SetFrameWasScrolledByUser();
        return true;
      }
    }

    return false;
  }

  bool EventHandler::ScrollRecursively(ScrollDirection direction, ScrollGranularity granularity,
                                       Node *startingNode) noexcept
  {
    // The layout needs to be up to date to determine if we can scroll. We may be
    // here because of an onLoad event, in which case the final layout hasn't been performed yet.
    Ref frame = ShareRef(_frame);
    (void)frame->Document()->UpdateLayout();
    if (ScrollOverflow(direction, granularity, startingNode))
    {
      return true;
    }

    RefPtr<FrameView> view = ShareRefPtr(frame->View());
    return view && view->Scroll(direction, granularity);
  }

  bool EventHandler::LogicalScrollRecursively(ScrollLogicalDirection direction, ScrollGranularity granularity,
                                              Node *startingNode, ScrollIsAnimated animated) noexcept
  {
    Ref frame = ShareRef(_frame);

    // The layout needs to be up to date to determine if we can scroll. We may be
    // here because of an onLoad event, in which case the final layout hasn't been performed yet.
    (void)frame->Document()->UpdateLayout();
    if (LogicalScrollOverflow(direction, granularity, startingNode, animated))
    {
      return true;
    }

    RefPtr<FrameView> view = ShareRefPtr(frame->View());
    return view && view->LogicalScroll(direction, granularity, animated);
  }

  bool EventHandler::DefaultTabEventHandler(KeyboardEvent &event) noexcept
  {
    krys_debug_assert(event.Type() == event_names::KeyDown);

    // We should only advance focus on tabs if no special modifier keys are held down.
    if (event.CtrlKey() || event.MetaKey())
    {
      return false;
    }

    auto *document = _frame.Document();
    if (!document)
    {
      return false;
    }

    // Tabs can be used in design mode editing.
    if (document->InDesignMode())
    {
      return false;
    }

    // FIXME: Whether the page lets Tab cycle through elements (tabKeyCyclesThroughElements), once the host
    // can say.
    return html::FocusAlgorithms::SequentialNavigation(
      *document, event.ShiftKey() ? html::FocusDirection::Backward : html::FocusDirection::Forward);
  }

  void EventHandler::ScheduleCursorUpdate() noexcept
  {
    if (_hasScheduledCursorUpdate)
    {
      return;
    }

    // FIXME: Whether the Krystal.Web client sets cursors (supportsSettingCursor).
    _hasScheduledCursorUpdate = true;
    _frame.ScheduleRenderingUpdate({RenderingUpdateStep::CursorUpdate});
  }

  void EventHandler::UpdateCursorIfNeeded() noexcept
  {
    if (std::exchange(_hasScheduledCursorUpdate, false))
    {
      UpdateCursor();
    }
  }

  void EventHandler::DispatchFakeMouseMoveEventSoon() noexcept
  {
    if (_mousePressed)
    {
      return;
    }

    if (!_lastKnownMousePosition)
    {
      return;
    }

    // FIXME: Whether the Krystal.Web client wants fake mouse moves (shouldDispatchFakeMouseMoveEvents).

    // If the content has ever taken longer than fakeMouseMoveShortInterval we
    // reschedule the timer and use a longer time. This will cause the content
    // to receive these moves only after the user is done scrolling, reducing
    // pauses during the scroll.
    constexpr auto fakeMouseMoveDurationThreshold = std::chrono::milliseconds(10);
    constexpr auto fakeMouseMoveShortInterval = std::chrono::milliseconds(100);
    constexpr auto fakeMouseMoveLongInterval = std::chrono::milliseconds(250);
    if (_fakeMouseMoveEventTimer.IsActive())
    {
      _fakeMouseMoveEventTimer.Stop();
    }
    _fakeMouseMoveEventTimer.StartOneShot(_maxMouseMovedDuration > fakeMouseMoveDurationThreshold
                                            ? fakeMouseMoveLongInterval
                                            : fakeMouseMoveShortInterval);
  }

  void EventHandler::DispatchFakeMouseMoveEventSoonInQuad(const QuadF &quad) noexcept
  {
    auto *view = _frame.View();
    if (!view || !_lastKnownMousePosition)
    {
      return;
    }

    if (!quad.ContainsPoint(PointF(view->WindowToContents(*_lastKnownMousePosition))))
    {
      return;
    }

    DispatchFakeMouseMoveEventSoon();
  }

  void EventHandler::CancelFakeMouseMoveEvent() noexcept
  {
    _fakeMouseMoveEventTimer.Stop();
  }

  void EventHandler::FakeMouseMoveEventTimerFired() noexcept
  {
    krys_debug_assert(!_mousePressed);

    Ref frame = ShareRef(_frame);
    if (!frame->View())
    {
      return;
    }

    // Nothing is shown under the mouse in a hidden page. (Unlike WebKit, a page whose view isn't focused
    // still gets them, as it does real mouse moves.)
    if (!frame->IsVisible())
    {
      return;
    }

    PlatformMouseEvent fakeMouseMoveEvent(*_lastKnownMousePosition,
                                          _lastKnownMouseGlobalPosition.value_or(*_lastKnownMousePosition),
                                          MouseButton::None, PlatformEvent::Type::MouseMoved, 0,
                                          _lastKnownModifiers, html::EventLoop::Current().Now());
    (void)MouseMoved(fakeMouseMoveEvent);
  }

  void EventHandler::ScheduleHoverStateUpdate() noexcept
  {
    if (!_hoverTimer.IsActive())
    {
      _hoverTimer.StartOneShot({});
    }
  }

  void EventHandler::HoverTimerFired() noexcept
  {
    _hoverTimer.Stop();

    RefPtr<web::Document> document = ShareRefPtr(_frame.Document());
    auto *view = _frame.View();
    // Unlike upstream, which hit tests at the origin, there's nothing to hover without a known position.
    if (!document || !view || !_lastKnownMousePosition)
    {
      return;
    }

    HitTestRequest request(
      {HitTestRequest::Type::Move, HitTestRequest::Type::DisallowUserAgentShadowContent});
    HitTestResult result(view->WindowToContents(FlooredPointI(*_lastKnownMousePosition)));
    document->HitTest(request, result);
    document->UpdateHoverActiveState(request, result.TargetElement());
  }

  void EventHandler::UpdateCursor() noexcept
  {
    if (!_lastKnownMousePosition)
    {
      return;
    }

    auto *view = _frame.View();
    if (!view)
    {
      return;
    }

    auto *document = _frame.Document();
    if (!document)
    {
      return;
    }

    // FIXME: The current modifier keys (getCurrentModifierState), once the host reports them.
    bool shiftKey = _lastPlatformMouseEvent.ShiftKey();

    HitTestResult result {LayoutPoint(view->WindowToContents(*_lastKnownMousePosition))};
    document->HitTest(
      HitTestRequest({HitTestRequest::Type::ReadOnly, HitTestRequest::Type::AllowFrameScrollbars}), result);

    UpdateCursor(*view, result, shiftKey);
  }

  void EventHandler::UpdateCursor(FrameView &view, const HitTestResult &result, bool shiftKey) noexcept
  {
    // FIXME: Telling the view, and through it the Krystal.Web client, to set the cursor; until then the host
    // reads CurrentMouseCursor().
    (void)view;
    if (auto optionalCursor = SelectCursor(result, shiftKey))
    {
      _currentMouseCursor = *optionalCursor;
    }
  }

  bool EventHandler::UseHandCursor(Node *node, bool isOverLink, bool shiftKey) noexcept
  {
    if (!node)
    {
      return false;
    }

    // A link in editable content shows the hand only while it acts as a link.
    bool editableLinkEnabled =
      !node->HasEditableStyle()
      || IsEditableLinkLive(node->NodeDocument().GetSettings().EditableLinkBehavior, shiftKey);
    const auto *input = DynamicDowncast<HTMLInputElement>(*node);
    bool isSubmitImage = input && input->IsImageButton();
    return (isOverLink || isSubmitImage) && editableLinkEnabled;
  }

  Maybe<Cursor> EventHandler::SelectCursor(const HitTestResult &result, bool shiftKey) const noexcept
  {
    // Panning sets its own cursor.
    if (PanScrollInProgress())
    {
      return null;
    }

    if (auto *resizeLayer = _resizeLayer.get();
        _resizedElement.get() || (resizeLayer && resizeLayer->InResizeMode()))
    {
      return null;
    }

    // Use always pointer cursor for scrollbars.
    if (result.GetScrollbar())
    {
      return Cursor(Cursor::Type::Pointer);
    }

    Node *node = result.TargetNode();
    if (!node)
    {
      return null;
    }

    const auto *style = RenderedStyleOf(*node);
    if (auto *element = DynamicDowncast<Element>(node); element && result.GetPseudoElementIdentifier())
    {
      const auto *pseudoElementStyle = element->ComputedStyle(result.GetPseudoElementIdentifier());
      style = pseudoElementStyle ? pseudoElementStyle : style;
    }
    bool horizontalText = !style || style->GetWritingMode().IsHorizontal();
    Cursor iBeam(horizontalText ? Cursor::Type::IBeam : Cursor::Type::VerticalText);

    // FIXME: Area elements (styled by their node, as they're display: none), and renderers that choose their
    // own cursor (getCursor).

    auto styleCursor =
      style ? style->Cursor() : css::computed::Cursor {null, css::computed::CursorType::Auto};
    if (styleCursor.Images)
    {
      for (auto &styleCursorImage : *styleCursor.Images)
      {
        Ref<StyleImage> styleImage = styleCursorImage.Image;
        auto *cachedImage = styleImage->GetCachedImage();
        if (!cachedImage)
        {
          continue;
        }
        float scale = styleImage->ImageScaleFactor();
        // Get hotspot and convert from logical pixels to physical pixels.
        auto hotSpot = styleCursorImage.HotSpot;
        auto *image = cachedImage->ImageForRenderer(nullptr);
        if (!image || cachedImage->ErrorOccurred())
        {
          continue;
        }
        auto size = image->Size();
        // Limit the size of cursors (in UI pixels) so that they cannot be used to cover UI elements in
        // the host's UI.
        size.Scale(1 / scale);
        if (size.Width() > MaximumCursorSize || size.Height() > MaximumCursorSize)
        {
          continue;
        }

        // (Skipped: falling back when the cursor would reach out of the main frame's visible content, as
        // there's no browser UI to cover; see DIFFERENCES.md.)

        // Ensure no overflow possible in calculations above.
        if (scale < MinimumCursorScale)
        {
          continue;
        }
        return Cursor(*image, hotSpot, scale);
      }
    }

    switch (styleCursor.Predefined)
    {
      case css::computed::CursorType::Auto:
      {
        // (There's no image overlay text; see DIFFERENCES.md.)
        bool editable = node->HasEditableStyle();

        if (UseHandCursor(node, result.IsOverLink(), shiftKey))
        {
          return Cursor(Cursor::Type::Hand);
        }

        if (auto *element = ElementResizedAt(node, PointF(result.PointInInnerNodeFrame())))
        {
          return Cursor(css::computed::ShouldPlaceVerticalScrollbarOnLeft(*RenderedStyleOf(*element))
                          ? Cursor::Type::SouthWestResize
                          : Cursor::Type::SouthEastResize);
        }

        auto *resizerRenderer = painting::PlacementOf(*node) ? nullptr : node->Renderer();

        if (resizerRenderer && resizerRenderer->IsRenderText())
        {
          resizerRenderer = resizerRenderer->Parent();
        }

        if (resizerRenderer && resizerRenderer->HasLayer())
        {
          auto &layerRenderer = Downcast<RenderLayerModelObject>(*resizerRenderer);
          if (layerRenderer.Layer()->IsPointInResizeControl(RoundedPointI(result.LocalPoint())))
          {
            return Cursor(css::computed::ShouldPlaceVerticalScrollbarOnLeft(layerRenderer.Style())
                            ? Cursor::Type::SouthWestResize
                            : Cursor::Type::SouthEastResize);
          }
        }

        // Disabled: during a selection the cursor follows the content beneath it, as Firefox's does, rather
        // than staying an I-beam over boxes and gaps with no text.
        // During selection, use an I-beam regardless of the content beneath the cursor.
        // If a drag may be starting or we're capturing mouse events for a particular node, don't treat this
        // as a selection.
        // FIXME: Capturing mouse events, with pointer capture, if this is enabled again.
        // if (_mousePressed && MouseDownMayStartSelect() && !_mouseDownMayStartDrag
        //     && _frame.Document()->Selection().IsCaretOrRange() && renderer
        //     && renderer->Style().UsedUserSelect() != UserSelect::None)
        // {
        //   return iBeam;
        // }

        if ((editable
             || (style && Is<Text>(*node) && node->CanStartSelection()
                 && css::used::UserSelect(*style) != css::computed::UserSelect::None))
            && !result.GetScrollbar())
        {
          return iBeam;
        }
        return Cursor(Cursor::Type::Pointer);
      }
      case css::computed::CursorType::Default:      return Cursor(Cursor::Type::Pointer);
      case css::computed::CursorType::None:         return Cursor(Cursor::Type::None);
      case css::computed::CursorType::ContextMenu:  return Cursor(Cursor::Type::ContextMenu);
      case css::computed::CursorType::Help:         return Cursor(Cursor::Type::Help);
      case css::computed::CursorType::Pointer:      return Cursor(Cursor::Type::Hand);
      case css::computed::CursorType::Progress:     return Cursor(Cursor::Type::Progress);
      case css::computed::CursorType::Wait:         return Cursor(Cursor::Type::Wait);
      case css::computed::CursorType::Cell:         return Cursor(Cursor::Type::Cell);
      case css::computed::CursorType::Crosshair:    return Cursor(Cursor::Type::Cross);
      case css::computed::CursorType::Text:         return Cursor(Cursor::Type::IBeam);
      case css::computed::CursorType::VerticalText: return Cursor(Cursor::Type::VerticalText);
      case css::computed::CursorType::Alias:        return Cursor(Cursor::Type::Alias);
      case css::computed::CursorType::Copy:         return Cursor(Cursor::Type::Copy);
      case css::computed::CursorType::Move:         return Cursor(Cursor::Type::Move);
      case css::computed::CursorType::NoDrop:       return Cursor(Cursor::Type::NoDrop);
      case css::computed::CursorType::NotAllowed:   return Cursor(Cursor::Type::NotAllowed);
      case css::computed::CursorType::Grab:         return Cursor(Cursor::Type::Grab);
      case css::computed::CursorType::Grabbing:     return Cursor(Cursor::Type::Grabbing);
      case css::computed::CursorType::EResize:      return Cursor(Cursor::Type::EastResize);
      case css::computed::CursorType::NResize:      return Cursor(Cursor::Type::NorthResize);
      case css::computed::CursorType::NEResize:     return Cursor(Cursor::Type::NorthEastResize);
      case css::computed::CursorType::NWResize:     return Cursor(Cursor::Type::NorthWestResize);
      case css::computed::CursorType::SResize:      return Cursor(Cursor::Type::SouthResize);
      case css::computed::CursorType::SEResize:     return Cursor(Cursor::Type::SouthEastResize);
      case css::computed::CursorType::SWResize:     return Cursor(Cursor::Type::SouthWestResize);
      case css::computed::CursorType::WResize:      return Cursor(Cursor::Type::WestResize);
      case css::computed::CursorType::EWResize:     return Cursor(Cursor::Type::EastWestResize);
      case css::computed::CursorType::NSResize:     return Cursor(Cursor::Type::NorthSouthResize);
      case css::computed::CursorType::NESWResize:   return Cursor(Cursor::Type::NorthEastSouthWestResize);
      case css::computed::CursorType::NWSEResize:   return Cursor(Cursor::Type::NorthWestSouthEastResize);
      case css::computed::CursorType::ColumnResize: return Cursor(Cursor::Type::ColumnResize);
      case css::computed::CursorType::RowResize:    return Cursor(Cursor::Type::RowResize);
      case css::computed::CursorType::AllScroll:    return Cursor(Cursor::Type::Move);
      case css::computed::CursorType::ZoomIn:       return Cursor(Cursor::Type::ZoomIn);
      case css::computed::CursorType::ZoomOut:      return Cursor(Cursor::Type::ZoomOut);
    }
    return Cursor(Cursor::Type::Pointer);
  }

  bool EventHandler::PassMousePressEventToScrollbar(MouseEventWithHitTestResults &mouseEvent,
                                                    Scrollbar *scrollbar) noexcept
  {
    if (!scrollbar || !scrollbar->Enabled())
    {
      return false;
    }
    SetFrameWasScrolledByUser();
    return scrollbar->MouseDown(mouseEvent.Event());
  }

  void EventHandler::SetFrameWasScrolledByUser() noexcept
  {
    if (RefPtr<FrameView> view = ShareRefPtr(_frame.View()))
    {
      view->DidUserScroll(FrameView::UserScrollType::Explicit);
    }
  }

  void EventHandler::UpdateLastScrollbarUnderMouse(Scrollbar *scrollbar,
                                                   SetOrClearLastScrollbar setOrClear) noexcept
  {
    if (_lastScrollbarUnderMouse.get() != scrollbar)
    {
      // Send mouse exited to the old scrollbar.
      if (RefPtr<Scrollbar> lastScrollbarUnderMouse = _lastScrollbarUnderMouse)
      {
        (void)lastScrollbarUnderMouse->MouseExited();
      }

      // Send mouse entered if we're setting a new scrollbar.
      if (scrollbar && setOrClear == SetOrClearLastScrollbar::Set)
      {
        scrollbar->MouseEntered();
        _lastScrollbarUnderMouse = ShareRefPtr(scrollbar);
      }
      else
      {
        _lastScrollbarUnderMouse = nullptr;
      }
    }
  }

  bool EventHandler::IsInsideScrollbar(const PointI &windowPoint) const noexcept
  {
    if (RefPtr<web::Document> document = ShareRefPtr(_frame.Document()))
    {
      HitTestResult result {LayoutPoint(windowPoint)};
      (void)document->HitTest(HitTestRequest({HitTestRequest::Type::ReadOnly,
                                              HitTestRequest::Type::DisallowUserAgentShadowContent}),
                              result);
      return result.GetScrollbar();
    }
    return false;
  }

  bool EventHandler::HandleWheelEvent(const PlatformWheelEvent &event) noexcept
  {
    EnumSet<EventHandling> handling;
    bool handled = HandleWheelEventInternal(event, handling);
    // However the event went (a listener may have cancelled it), what the gesture scrolled snaps.
    if (event.EndsGesture())
    {
      DidEndGestureScroll();
    }
    return handled;
  }

  bool EventHandler::HandleWheelEventInternal(const PlatformWheelEvent &event,
                                              EnumSet<EventHandling> &handling) noexcept
  {
    Ref frame = ShareRef(_frame);
    RefPtr<web::Document> document = ShareRefPtr(frame->Document());
    if (!document)
    {
      return false;
    }

    RefPtr<FrameView> view = ShareRefPtr(frame->View());
    if (!view)
    {
      return false;
    }

    if (auto &pointerLockController = frame->GetPointerLockController(); pointerLockController.IsLocked())
    {
      pointerLockController.DispatchLockedWheelEvent(event);
      return true;
    }

    _isHandlingWheelEvent = true;

    SetFrameWasScrolledByUser();
    SetLastKnownMousePosition(PointD(event.Position().X(), event.Position().Y()),
                              PointD(event.GlobalPosition().X(), event.GlobalPosition().Y()));

    frame->GetScrollLatchingController().ReceivedWheelEvent(event);
    frame->GetWheelEventDeltaFilter().UpdateFromEvent(event);

    HitTestRequest request;
    HitTestResult result(LayoutPoint(view->WindowToContents(event.Position())));
    (void)document->HitTest(request, result);

    RefPtr<Element> element = ShareRefPtr(result.TargetElement());
    WeakPtr<ScrollableArea> scrollableArea;
    DetermineWheelEventTarget(event, element, scrollableArea);

    // The start and end of a touchpad's gesture move nothing, so no event fires for them.
    if (element && (event.DeltaX() || event.DeltaY()))
    {
      if (!element->DispatchWheelEvent(event, handling))
      {
        _isHandlingWheelEvent = false;
        if (scrollableArea && scrollableArea->ScrollShouldClearLatchedState())
        {
          // Web developer is controlling scrolling, so don't attempt to latch.
          if (handling.contains(EventHandling::DispatchedToDOM)
              && handling.contains(EventHandling::DefaultPrevented))
          {
            ClearLatchedState();
          }
          scrollableArea->SetScrollShouldClearLatchedState(false);
        }
        return true;
      }
    }

    if (scrollableArea)
    {
      scrollableArea->SetScrollShouldClearLatchedState(false);
    }

    // Event handling may have disconnected the frame.
    view = ShareRefPtr(frame->View());
    if (!view)
    {
      _isHandlingWheelEvent = false;
      return false;
    }

    WeakPtr<ScrollableArea> latchedScroller;
    if (!frame->GetScrollLatchingController().LatchingAllowsScrolling(latchedScroller))
    {
      _isHandlingWheelEvent = false;
      return false;
    }

    // The view takes a gesture's steps on its axis too, as the boxes do.
    auto delta = event.Delta();
    if (WheelEventDeltaFilter::ShouldApplyFilteringForEvent(event))
    {
      delta = frame->GetWheelEventDeltaFilter().FilteredDelta();
    }
    auto filteredDelta = view->DeltaForPropagation(delta);
    if (view->ShouldBlockScrollPropagation(filteredDelta))
    {
      _isHandlingWheelEvent = false;
      return true;
    }

    return ProcessWheelEventForScrolling(event.CopyWithDelta(filteredDelta), scrollableArea);
  }

  void EventHandler::DetermineWheelEventTarget(const PlatformWheelEvent &wheelEvent,
                                               RefPtr<Element> &wheelEventTarget,
                                               WeakPtr<ScrollableArea> &scrollableArea) noexcept
  {
    auto *view = _frame.View();
    if (!view)
    {
      return;
    }

    // A gesture's start moves nothing, so its scroller is found at its first step, from the element it
    // started over rather than the one the pointer has reached.
    if (auto *latchedElement = wheelEvent.UseLatchedEventElement()
                                 ? _frame.GetScrollLatchingController().LatchedElement()
                                 : nullptr)
    {
      wheelEventTarget = ShareRefPtr(latchedElement);
    }

    scrollableArea = CreateWeakPtr<ScrollableArea>(view);
    // Find the first node with a valid scrollable area starting with the current node and traversing its
    // parents (or shadow hosts).
    for (ContainerNode *candidate = wheelEventTarget.get(); candidate;
         candidate = candidate->ParentInComposedTree())
    {
      if (Is<HTMLHtmlElement>(*candidate) || Is<Document>(*candidate))
      {
        break;
      }

      ScrollableArea *candidateArea = nullptr;
      if (view->ScrollContainers())
      {
        auto *element = DynamicDowncast<Element>(*candidate);
        auto *scroller = element ? view->ScrollerOf(*element) : nullptr;
        candidateArea = scroller && scroller->CanAutoscroll() ? scroller : nullptr;
      }
      else if (auto *box = candidate->GetRenderBox(); box && box->CanBeScrolledAndHasScrollableArea())
      {
        candidateArea = ScrollableAreaForBox(*box);
      }
      if (!candidateArea)
      {
        continue;
      }

      if (candidateArea->ShouldBlockScrollPropagation(wheelEvent.Delta())
          || ScrollableAreaCanHandleEvent(wheelEvent, *candidateArea))
      {
        scrollableArea = CreateWeakPtr(candidateArea);
        break;
      }
    }

    _frame.GetScrollLatchingController().UpdateAndFetchLatchingState(*view, wheelEvent, wheelEventTarget,
                                                                     scrollableArea);
  }

  bool EventHandler::ProcessWheelEventForScrolling(const PlatformWheelEvent &event,
                                                   const WeakPtr<ScrollableArea> &scrollableArea) noexcept
  {
    // We do another check on the frame view because the event handler can run JS which results in the frame
    // getting destroyed.
    RefPtr<FrameView> view = ShareRefPtr(_frame.View());

    // A gesture latched to a box scrolled it in the wheel event's default action, and goes no further.
    if (event.UseLatchedEventElement() && scrollableArea && scrollableArea.get() != view.get())
    {
      _isHandlingWheelEvent = false;
      return !event.Delta().IsZero();
    }

    bool didHandleEvent = view ? HandleWheelEventInScrollableArea(event, *view) : false;
    _isHandlingWheelEvent = false;
    return didHandleEvent;
  }

  void EventHandler::ClearLatchedState() noexcept
  {
    _frame.GetScrollLatchingController().Clear();
  }

  bool EventHandler::HandleWheelEventInAppropriateEnclosingBox(Node *startNode, const WheelEvent &wheelEvent,
                                                               const SizeF &filteredPlatformDelta) noexcept
  {
    bool shouldHandleEvent = wheelEvent.DeltaX() || wheelEvent.DeltaY();
    if (!shouldHandleEvent)
    {
      return false;
    }

    // Script-made wheel events don't scroll (scrollViaNonPlatformEvent).
    auto &platformEvent = wheelEvent.UnderlyingPlatformEvent();
    if (!platformEvent)
    {
      return false;
    }

    return HandleWheelEventInAppropriateEnclosingBox(
      startNode, platformEvent->CopyWithDelta(filteredPlatformDelta),
      SizeF(static_cast<float>(wheelEvent.DeltaX()), static_cast<float>(wheelEvent.DeltaY())));
  }

  bool EventHandler::HandleWheelEventInAppropriateEnclosingBox(Node *startNode,
                                                               const PlatformWheelEvent &event,
                                                               SizeF biasedDelta) noexcept
  {
    // (An option in a list box has no box, but the list box scrolls.)
    if (auto *view = _frame.View(); view && view->ScrollContainers())
    {
      for (auto *area : ScrollableAreasEnclosing(startNode))
      {
        if (area == view)
        {
          break;
        }
        if (ScrollableAreaCanHandleEvent(event, *area) && HandleWheelEventInScrollableArea(event, *area))
        {
          return true;
        }
        biasedDelta = area->DeltaForPropagation(biasedDelta);
        if (area->ShouldBlockScrollPropagation(biasedDelta))
        {
          return true;
        }
      }
      return false;
    }

    if (!startNode->Renderer())
    {
      return false;
    }

    RenderBox *currentEnclosingBox = &startNode->Renderer()->EnclosingBox();

    while (currentEnclosingBox)
    {
      if (auto *boxScrollableArea = ScrollableAreaForBox(*currentEnclosingBox))
      {
        bool scrollingWasHandled = ScrollableAreaCanHandleEvent(event, *boxScrollableArea)
                                   && HandleWheelEventInScrollableArea(event, *boxScrollableArea);
        if (scrollingWasHandled)
        {
          return true;
        }

        biasedDelta = boxScrollableArea->DeltaForPropagation(biasedDelta);
        if (boxScrollableArea->ShouldBlockScrollPropagation(biasedDelta))
        {
          return true;
        }
      }

      currentEnclosingBox = currentEnclosingBox->ContainingBlock();
      if (!currentEnclosingBox || currentEnclosingBox->IsRenderView())
      {
        return false;
      }
    }
    return false;
  }

  bool EventHandler::ScrollableAreaCanHandleEvent(const PlatformWheelEvent &wheelEvent,
                                                  ScrollableArea &scrollableArea) noexcept
  {
    auto biasedDelta = wheelEvent.Delta();

    auto verticalSide = ScrollableArea::TargetSideForScrollDelta(-biasedDelta, ScrollEventAxis::Vertical);
    if (verticalSide && !scrollableArea.IsPinnedOnSide(*verticalSide))
    {
      return true;
    }

    auto horizontalSide = ScrollableArea::TargetSideForScrollDelta(-biasedDelta, ScrollEventAxis::Horizontal);
    if (horizontalSide && !scrollableArea.IsPinnedOnSide(*horizontalSide))
    {
      return true;
    }

    return false;
  }

  bool EventHandler::HandleWheelEventInScrollableArea(const PlatformWheelEvent &wheelEvent,
                                                      ScrollableArea &scrollableArea) noexcept
  {
    if (wheelEvent.IsGestureScroll())
    {
      auto isArea = [&](const WeakPtr<ScrollableArea> &area)
      {
        return area.get() == &scrollableArea;
      };
      if (std::none_of(_gestureScrolledAreas.begin(), _gestureScrolledAreas.end(), isArea))
      {
        _gestureScrolledAreas.push_back(CreateWeakPtr<ScrollableArea>(&scrollableArea));
      }
    }
    return scrollableArea.HandleWheelEventForScrolling(wheelEvent);
  }

  bool EventHandler::DefaultWheelEventHandler(Node *startNode, WheelEvent &wheelEvent) noexcept
  {
    if (!startNode)
    {
      return false;
    }

    SizeF filteredPlatformDelta(static_cast<float>(wheelEvent.DeltaX()),
                                static_cast<float>(wheelEvent.DeltaY()));
    if (auto &platformEvent = wheelEvent.UnderlyingPlatformEvent())
    {
      filteredPlatformDelta = platformEvent->Delta();
    }

    auto &platformEvent = wheelEvent.UnderlyingPlatformEvent();
    if (platformEvent && WheelEventDeltaFilter::ShouldApplyFilteringForEvent(*platformEvent))
    {
      filteredPlatformDelta = _frame.GetWheelEventDeltaFilter().FilteredDelta();
    }

    WeakPtr<ScrollableArea> latchedScroller;
    if (!_frame.GetScrollLatchingController().LatchingAllowsScrolling(latchedScroller))
    {
      return false;
    }

    if (platformEvent && latchedScroller)
    {
      // The view's scrolling is handled via ProcessWheelEventForScrolling().
      if (latchedScroller.get() == static_cast<ScrollableArea *>(_frame.View()))
      {
        return false;
      }
      return HandleWheelEventInScrollableArea(platformEvent->CopyWithDelta(filteredPlatformDelta),
                                              *latchedScroller);
    }

    return HandleWheelEventInAppropriateEnclosingBox(startNode, wheelEvent, filteredPlatformDelta);
  }

  void EventHandler::DidEndGestureScroll() noexcept
  {
    auto areas = krys::move(_gestureScrolledAreas);
    _gestureScrolledAreas.clear();
    for (auto &area : areas)
    {
      if (area)
      {
        area->DidEndGestureScroll();
      }
    }
  }

  bool EventHandler::HandleTouchScroll(const PlatformWheelEvent &wheelEvent) noexcept
  {
    Ref frame = ShareRef(_frame);
    RefPtr<web::Document> document = ShareRefPtr(frame->Document());
    RefPtr<FrameView> view = ShareRefPtr(frame->View());
    if (!document || !view || (!wheelEvent.DeltaX() && !wheelEvent.DeltaY()))
    {
      return false;
    }
    auto event = wheelEvent.CopyAsTouchScroll();

    SetFrameWasScrolledByUser();

    HitTestRequest request;
    HitTestResult result(LayoutPoint(view->WindowToContents(event.Position())));
    (void)document->HitTest(request, result);

    if (RefPtr<Element> element = ShareRefPtr(result.TargetElement()))
    {
      if (HandleWheelEventInAppropriateEnclosingBox(element.get(), event, event.Delta()))
      {
        return true;
      }
    }

    auto filteredDelta = view->DeltaForPropagation(event.Delta());
    if (view->ShouldBlockScrollPropagation(filteredDelta))
    {
      return true;
    }

    return HandleWheelEventInScrollableArea(event.CopyWithDelta(filteredDelta), *view);
  }

#pragma region Selection

  namespace
  {
    void SetSelectionIfNeeded(FrameSelection &selection, const VisibleSelection &newSelection) noexcept
    {
      if (selection.Selection() != newSelection && selection.ShouldChangeSelection(newSelection))
      {
        selection.SetSelection(newSelection, FrameSelection::DefaultSetSelectionOptions(UserTriggered::Yes));
      }
    }

    KRYS_NODISCARD bool DispatchSelectStart(Node *node) noexcept
    {
      if (!node || !RenderedStyleOf(*node))
      {
        return true;
      }

      auto type = DOMStringAtom(event_names::SelectStart);
      return dom::EventDispatcher::FireEvent<Event>(type, *node,
                                                    EventInit {.Bubbles = true, .Cancelable = true});
    }

    // FIXME: Nodes that select on mouse down (shouldSelectOnMouseDown), once there are any. (There are no
    // image overlays; see DIFFERENCES.md.)
    KRYS_NODISCARD RefPtr<Node> NodeToSelectOnMouseDownForNode(Node &targetNode) noexcept
    {
      return Position::RootUserSelectAllForNode(&targetNode);
    }

    KRYS_NODISCARD VisibleSelection
      ExpandSelectionToRespectSelectOnMouseDown(Node &targetNode, const VisibleSelection &selection) noexcept
    {
      RefPtr<Node> nodeToSelect = NodeToSelectOnMouseDownForNode(targetNode);
      if (!nodeToSelect)
      {
        return selection;
      }

      VisibleSelection newSelection(selection);
      newSelection.SetAnchor(PositionBeforeNode(nodeToSelect.get())
                               .Upstream(EditingBoundaryCrossingRule::CanCrossEditingBoundary));
      newSelection.SetFocus(PositionAfterNode(nodeToSelect.get())
                              .Downstream(EditingBoundaryCrossingRule::CanCrossEditingBoundary));

      return newSelection;
    }

    KRYS_NODISCARD bool ShouldAvoidExtendingSelectionOnClick(const Node &targetNode,
                                                             const VisibleSelection &selection) noexcept
    {
      if (Is<Text>(targetNode))
      {
        return false;
      }

      if (selection.IsContentEditable())
      {
        return false;
      }

      auto range = selection.ToNormalizedRange();
      if (!range)
      {
        return false;
      }

      if (range->Collapsed())
      {
        return false;
      }

      constexpr TextIteratorBehaviors plainTextOptions {
        TextIteratorBehavior::EmitsObjectReplacementCharacters, TextIteratorBehavior::EntersTextControls};

      if (HasAnyPlainText(*range, plainTextOptions, IgnoreCollapsedRanges::Yes))
      {
        return false;
      }

      return true;
    }

    KRYS_NODISCARD uint64 TextDistance(const Position &start, const Position &end) noexcept
    {
      auto range = CreateSimpleRange(PositionRange {start, end});
      if (!range)
      {
        return 0;
      }
      return CharacterCount(*range, TextIteratorBehavior::EmitsCharactersBetweenAllVisiblePositions);
    }

    KRYS_NODISCARD AppendTrailingWhitespace
      AppendTrailingWhitespaceForEvent(const Frame &frame, const MouseEventWithHitTestResults &event) noexcept
    {
      auto *document = frame.Document();
      return event.Event().ClickCount() == 2 && document
                 && EditingBehavior(document->GetSettings().EditingBehaviorType)
                      .ShouldSelectTrailingWhitespaceOnDoubleClick()
               ? ShouldAppendTrailingWhitespace
               : DontAppendTrailingWhitespace;
    }
  }

  bool EventHandler::ExpandAndUpdateSelectionForMouseDownIfNeeded(Node &targetNode,
                                                                  const VisibleSelection &selection,
                                                                  TextGranularity granularity) noexcept
  {
    auto expandedSelection = ExpandSelectionToRespectSelectOnMouseDown(targetNode, selection);
    if (ShouldAvoidExtendingSelectionOnClick(targetNode, expandedSelection))
    {
      return false;
    }

    return UpdateSelectionForMouseDownDispatchingSelectStart(&targetNode, expandedSelection, granularity);
  }

  bool EventHandler::UpdateSelectionForMouseDownDispatchingSelectStart(Node *targetNode,
                                                                       const VisibleSelection &selection,
                                                                       TextGranularity granularity) noexcept
  {
    if (Position::NodeIsUserSelectNone(targetNode))
    {
      return false;
    }

    if (!DispatchSelectStart(targetNode))
    {
      _mouseDownMayStartSelect = false;
      return false;
    }

    if (selection.IsOrphan())
    {
      _mouseDownMayStartSelect = false;
      return false;
    }

    if (selection.IsRange())
    {
      _selectionInitiationState = ExtendedSelection;
      _dragStartSelection = selection.Range();
    }
    else
    {
      granularity = TextGranularity::CharacterGranularity;
      _selectionInitiationState = PlacedCaret;
    }

    _frame.Document()->Selection().SetSelectionByMouseIfDifferent(selection, granularity);

    return true;
  }

  void EventHandler::SelectClosestWordFromHitTestResult(
    const HitTestResult &result, AppendTrailingWhitespace appendTrailingWhitespace) noexcept
  {
    RefPtr<Node> targetNode = ShareRefPtr(result.TargetNode());
    VisibleSelection newSelection;

    if (targetNode && RenderedStyleOf(*targetNode))
    {
      VisiblePosition pos(PositionAtPoint(*targetNode, result));
      if (pos.IsNotNull())
      {
        newSelection = VisibleSelection(pos);
        newSelection.ExpandUsingGranularity(TextGranularity::WordGranularity);
      }

      if (appendTrailingWhitespace == ShouldAppendTrailingWhitespace && newSelection.IsRange())
      {
        newSelection.AppendTrailingWhitespace();
      }

      ExpandAndUpdateSelectionForMouseDownIfNeeded(*targetNode, newSelection,
                                                   TextGranularity::WordGranularity);
    }
  }

  void EventHandler::SelectClosestContextualWordFromHitTestResult(
    const HitTestResult &result, AppendTrailingWhitespace appendTrailingWhitespace) noexcept
  {
    RefPtr<Node> targetNode = ShareRefPtr(result.TargetNode());
    VisibleSelection newSelection;

    if (targetNode && RenderedStyleOf(*targetNode))
    {
      VisiblePosition pos(PositionAtPoint(*targetNode, result));
      if (pos.IsNotNull())
      {
        newSelection = VisibleSelection(pos);
        newSelection.ExpandUsingGranularity(TextGranularity::WordGranularity);
      }

      if (appendTrailingWhitespace == ShouldAppendTrailingWhitespace && newSelection.IsRange())
      {
        newSelection.AppendTrailingWhitespace();
      }

      (void)UpdateSelectionForMouseDownDispatchingSelectStart(
        targetNode.get(), ExpandSelectionToRespectSelectOnMouseDown(*targetNode, newSelection),
        TextGranularity::WordGranularity);
    }
  }

  void EventHandler::SelectClosestContextualWordOrLinkFromHitTestResult(
    const HitTestResult &result, AppendTrailingWhitespace appendTrailingWhitespace) noexcept
  {
    // FIXME: In the editable case, word selection sometimes selects content that isn't underneath the mouse.
    // If the selection is non-editable, we do word selection to make it easier to use the contextual menu
    // items available for text selections. But only if we're above text.
    if (!_frame.Document()->Selection().Selection().IsContentEditable() && !Is<Text>(result.TargetNode()))
    {
      return;
    }

    RefPtr<Element> urlElement = ShareRefPtr(result.UrlElement());
    if (!urlElement || !IsDraggableLink(*urlElement))
    {
      if (RefPtr<Node> targetNode = ShareRefPtr(result.TargetNode());
          targetNode && IsEditableNode(*targetNode))
      {
        SelectClosestWordFromHitTestResult(result, appendTrailingWhitespace);
        return;
      }

      SelectClosestContextualWordFromHitTestResult(result, appendTrailingWhitespace);
      return;
    }

    if (RefPtr<Node> targetNode = ShareRefPtr(result.TargetNode());
        targetNode && RenderedStyleOf(*targetNode))
    {
      VisibleSelection newSelection;
      VisiblePosition pos(PositionAtPoint(*targetNode, result));
      if (pos.IsNotNull()
          && dom::TreeQueries::IsDescendant(*pos.DeepEquivalent().DeprecatedNode(), *urlElement))
      {
        newSelection = VisibleSelection::SelectionFromContentsOfNode(urlElement.get());
      }

      (void)UpdateSelectionForMouseDownDispatchingSelectStart(
        targetNode.get(), ExpandSelectionToRespectSelectOnMouseDown(*targetNode, newSelection),
        TextGranularity::WordGranularity);
    }
  }

  bool EventHandler::SendContextMenuEvent(const PlatformMouseEvent &event) noexcept
  {
    Ref<Frame> frame = ShareRef(_frame);

    // Context menus should not be handled while pointer is locked.
    if (frame->GetPointerLockController().IsLocked())
    {
      return false;
    }

    RefPtr<web::Document> doc = ShareRefPtr(frame->Document());
    RefPtr<FrameView> view = ShareRefPtr(frame->View());
    if (!doc || !view)
    {
      return false;
    }

    // Caret blinking is normally un-suspended in HandleMouseReleaseEvent, but we
    // won't receive that event once the context menu is up.
    doc->Selection().SetCaretBlinkingSuspended(false);
    // Clear mouse press state to avoid initiating a drag while context menu is up.
    _mousePressed = false;
    const auto flooredEventPosition = FlooredPointI(event.Position());
    LayoutPoint viewportPos {view->WindowToContents(flooredEventPosition)};
    MouseEventWithHitTestResults mouseEvent = doc->PrepareMouseEvent(
      HitTestRequest({HitTestRequest::Type::Active, HitTestRequest::Type::DisallowUserAgentShadowContent}),
      PointD(viewportPos), event);

    // Do not show context menus when clicking on scrollbars.
    if (mouseEvent.GetScrollbar() || view->ScrollbarAtPoint(flooredEventPosition))
    {
      return false;
    }

    if (EditingBehavior(doc->GetSettings().EditingBehaviorType).ShouldSelectOnContextualMenuClick()
        && !doc->Selection().Contains(viewportPos))
    {
      _mouseDownMayStartSelect = true; // context menu events are always allowed to perform a selection
      SelectClosestContextualWordOrLinkFromHitTestResult(
        mouseEvent.GetHitTestResult(), AppendTrailingWhitespaceForEvent(_frame, mouseEvent));
    }

    return !DispatchMouseEvent(event_names::ContextMenu, mouseEvent.TargetNode(), 0, event,
                               FireMouseOverOut::No);
  }

  namespace
  {
    KRYS_NODISCARD DOMStringAtom EventNameForTouchPointState(PlatformTouchPoint::State state) noexcept
    {
      switch (state)
      {
        case PlatformTouchPoint::TouchReleased:  return event_names::TouchEnd;
        case PlatformTouchPoint::TouchCancelled: return event_names::TouchCancel;
        case PlatformTouchPoint::TouchPressed:   return event_names::TouchStart;
        case PlatformTouchPoint::TouchMoved:     return event_names::TouchMove;
        // TouchStationary state is not converted to touch events, so fall through to assert.
        default:                                 krys_debug_assert_msg(false, "Not reached."); return null;
      }
    }

    KRYS_NODISCARD HitTestResult HitTestResultInFrame(Frame *frame, const LayoutPoint &point,
                                                      EnumSet<HitTestRequest::Type> hitType) noexcept
    {
      HitTestResult result(point);

      if (!frame || !frame->Document() || !frame->Document()->GetRenderView())
      {
        return result;
      }

      if (frame->View())
      {
        RectI rect = frame->View()->VisibleContentRect();
        if (!rect.Contains(RoundedPointI(point)))
        {
          return result;
        }
      }
      RefPtr<web::Document> document = ShareRefPtr(frame->Document());
      HitTestRequest request(hitType);
      (void)document->HitTest(request, result);
      return result;
    }
  }

  bool EventHandler::HandleTouchEvent(const PlatformTouchEvent &event) noexcept
  {
    Ref frame = ShareRef(_frame);
    if (!frame->View() || !frame->Document())
    {
      return false;
    }

    // The pointers of the touches that ended before are forgotten, so a later touch with the same id starts
    // afresh. They're kept until now so the host's tap after a touch ends sees whether the touch's
    // pointerdown was cancelled.
    for (auto pointerId : std::exchange(_endedTouchPointerIds, {}))
    {
      frame->GetPointerCaptureController().TouchWithIdentifierWasRemoved(pointerId);
    }

    // First build up the lists to use for the 'touches', 'targetTouches' and 'changedTouches' attributes
    // in the event.

    // Holds the complete set of touches on the screen and will be used as the 'touches' list in the event.
    RefPtr<TouchList> touches = TouchList::Create();

    // A different view on the 'touches' list above, filtered and grouped by event target. Used for the
    // 'targetTouches' list in the event.
    HashMap<EventTarget *, RefPtr<TouchList>> touchesByTarget;

    // Array of touches per state, used to assemble the 'changedTouches' list in the event.
    struct Touches
    {
      // The touches corresponding to the particular change state this struct instance represents.
      RefPtr<web::TouchList> TouchList;
      // The targets involved in TouchList, in the order they were first seen.
      List<RefPtr<EventTarget>> Targets;
    };

    std::array<Touches, PlatformTouchPoint::TouchStateEnd> changedTouches;

    const List<PlatformTouchPoint> &points = event.TouchPoints();

    // The end of a touch is an activation-triggering input event: the window is notified before the event
    // is dispatched.
    // https://html.spec.whatwg.org/multipage/interaction.html#activation-triggering-input-event
    if (event.GetType() == PlatformEvent::Type::TouchEnd)
    {
      if (auto *window = frame->Window())
      {
        window->NotifyActivated();
      }
    }

    bool freshTouchEvents = true;
    bool allTouchReleased = true;
    for (auto &point : points)
    {
      if (point.GetState() != PlatformTouchPoint::TouchPressed)
      {
        freshTouchEvents = false;
      }
      if (point.GetState() != PlatformTouchPoint::TouchReleased
          && point.GetState() != PlatformTouchPoint::TouchCancelled)
      {
        allTouchReleased = false;
      }
    }

    for (uint32 index = 0; index < points.size(); index++)
    {
      auto &point = points[index];
      PlatformTouchPoint::State pointState = point.GetState();
      LayoutPoint pagePoint = LayoutPoint(frame->View()->WindowToContents(FlooredPointI(point.Pos())));

      EnumSet<HitTestRequest::Type> hitType {HitTestRequest::Type::TouchEvent};
      // The HitTestRequest types used for mouse events map quite adequately
      // to touch events. Note that in addition to meaning that the hit test
      // should affect the active state of the current node if necessary,
      // HitTestRequest::Type::Active signifies that the hit test is taking place
      // with the mouse (or finger in this case) being pressed.
      switch (pointState)
      {
        case PlatformTouchPoint::TouchPressed: hitType.Add(HitTestRequest::Type::Active); break;
        case PlatformTouchPoint::TouchMoved:
          hitType.Add(HitTestRequest::Type::Active);
          hitType.Add(HitTestRequest::Type::Move);
          hitType.Add(HitTestRequest::Type::ReadOnly);
          break;
        case PlatformTouchPoint::TouchReleased:
        case PlatformTouchPoint::TouchCancelled: hitType.Add(HitTestRequest::Type::Release); break;
        case PlatformTouchPoint::TouchStationary:
          hitType.Add(HitTestRequest::Type::Active);
          hitType.Add(HitTestRequest::Type::ReadOnly);
          break;
        default: krys_debug_assert_msg(false, "Not reached."); break;
      }

      // Increment the platform touch id by 1 to avoid storing a key of 0 in the hashmap.
      uint32 touchPointTargetKey = point.Id() + 1;
      RefPtr<EventTarget> touchTarget;
      if (pointState == PlatformTouchPoint::TouchPressed)
      {
        HitTestResult result;
        if (freshTouchEvents)
        {
          EnumSet<HitTestRequest::Type> freshHitType = hitType;
          freshHitType.Add(HitTestRequest::Type::AllowChildFrameContent);
          result = HitTestResultAtPoint(pagePoint, freshHitType);
          _originatingTouchPointTargetKey = touchPointTargetKey;
        }
        else if (_originatingTouchPointDocument && _originatingTouchPointDocument->Frame())
        {
          Ref documentFrame = ShareRef(*_originatingTouchPointDocument->Frame());
          PointD framePoint = documentFrame->View()->WindowToContents(point.Pos());
          result = HitTestResultInFrame(documentFrame.get(), LayoutPoint(RoundedPointI(framePoint)), hitType);
          if (!result.InnerNode())
          {
            continue;
          }
        }
        else
        {
          continue;
        }

        RefPtr<Element> element = ShareRefPtr(result.TargetElement());
        if (!element)
        {
          continue;
        }

        // Record the originating touch document even if it does not have a touch listener.
        if (freshTouchEvents)
        {
          _originatingTouchPointDocument = ShareRefPtr(&element->NodeDocument());
          freshTouchEvents = false;
        }
        if (!element->NodeDocument().HasTouchRelatedListener())
        {
          continue;
        }
        _originatingTouchPointTargets.insert_or_assign(touchPointTargetKey, element);
        touchTarget = element;
      }
      else if (pointState == PlatformTouchPoint::TouchReleased
               || pointState == PlatformTouchPoint::TouchCancelled)
      {
        // No need to perform a hit-test since we only need to unset :hover and :active states.
        if (allTouchReleased)
        {
          frame->Document()->UpdateHoverActiveState(HitTestRequest(hitType), nullptr);
        }
        if (touchPointTargetKey == _originatingTouchPointTargetKey)
        {
          _originatingTouchPointTargetKey = 0;
        }

        // The target should be the original target for this touch, so get it from the hashmap. As it's a
        // release or cancel we also remove it from the map.
        if (auto it = _originatingTouchPointTargets.find(touchPointTargetKey);
            it != _originatingTouchPointTargets.end())
        {
          touchTarget = krys::move(it->second);
          _originatingTouchPointTargets.erase(it);
        }
      }
      else
      {
        // No hittest is performed on move or stationary, since the target is not allowed to change anyway.
        if (auto it = _originatingTouchPointTargets.find(touchPointTargetKey);
            it != _originatingTouchPointTargets.end())
        {
          touchTarget = it->second;
        }
      }

      auto *touchTargetNode = DynamicDowncast<Node>(touchTarget.get());
      if (!touchTargetNode)
      {
        continue;
      }
      Ref document = ShareRef(touchTargetNode->NodeDocument());
      if (!document->HasTouchRelatedListener())
      {
        continue;
      }
      RefPtr<Frame> targetFrame = ShareRefPtr(document->Frame());
      if (!targetFrame || !targetFrame->View())
      {
        continue;
      }

      // FIXME: Pass the touch delta for pointermove events by remembering the position per pointer.
      auto &pointerCaptureController = targetFrame->GetPointerCaptureController();
      pointerCaptureController.DispatchEventForTouchAtIndex(*touchTarget, event, index, !index,
                                                            targetFrame->View(), {0, 0});
      if (pointState == PlatformTouchPoint::TouchReleased || pointState == PlatformTouchPoint::TouchCancelled)
      {
        _endedTouchPointerIds.push_back(PointerEvent::PointerIdForTouch(point));
      }

      // pagePoint should always be relative to the target elements containing frame.
      pagePoint = LayoutPoint(targetFrame->View()->WindowToContents(FlooredPointI(point.Pos())));

      float scaleFactor = targetFrame->PageZoomFactor() * targetFrame->View()->FrameScaleFactor();

      PointD adjustedPagePoint(pagePoint.X().ToDouble() / scaleFactor,
                               pagePoint.Y().ToDouble() / scaleFactor);
      SizeD adjustedRadius = point.Radius().ScaledBy(1 / scaleFactor);

      auto touch =
        Touch::Create(targetFrame.get(), touchTarget.get(), static_cast<int32>(point.Id()), point.ScreenPos(),
                      adjustedPagePoint, adjustedRadius, point.RotationAngle(), point.Force(), point.Twist());

      // Ensure this target's touch list exists, even if it ends up empty, so it can always be passed to
      // TouchEvent::Create below.
      auto targetTouchesIterator = touchesByTarget.find(touchTarget.get());
      if (targetTouchesIterator == touchesByTarget.end())
      {
        targetTouchesIterator = touchesByTarget.emplace(touchTarget.get(), TouchList::Create()).first;
      }

      // touches and targetTouches should only contain information about touches still on the screen, so if
      // this point is released or cancelled it will only appear in the changedTouches list.
      if (pointState != PlatformTouchPoint::TouchReleased && pointState != PlatformTouchPoint::TouchCancelled)
      {
        touches->Append(Ref<Touch>(touch));
        targetTouchesIterator->second->Append(Ref<Touch>(touch));
      }

      // Now build up the correct list for changedTouches.
      // Note that any touches that are in the TouchStationary state (e.g. if
      // the user had several points touched but did not move them all) should
      // never be in the changedTouches list so we do not handle them explicitly here.
      if (pointState != PlatformTouchPoint::TouchStationary)
      {
        krys_debug_assert(pointState < PlatformTouchPoint::TouchStateEnd);
        auto &changed = changedTouches[pointState];
        if (!changed.TouchList)
        {
          changed.TouchList = TouchList::Create();
        }
        changed.TouchList->Append(krys::move(touch));
        if (std::ranges::find(changed.Targets, touchTarget) == changed.Targets.end())
        {
          changed.Targets.push_back(touchTarget);
        }
      }
    }
    _touchPressed = touches->Length() > 0;
    if (allTouchReleased)
    {
      _originatingTouchPointDocument = nullptr;
    }

    // Now iterate the changedTouches list and the targets within it, sending events to the targets as
    // required.
    bool swallowedEvent = false;
    RefPtr<TouchList> emptyList = TouchList::Create();
    for (uint32 state = 0; state != PlatformTouchPoint::TouchStateEnd; ++state)
    {
      auto &changed = changedTouches[state];
      if (!changed.TouchList)
      {
        continue;
      }

      // When sending a touch cancel event, use empty touches and targetTouches lists.
      bool isTouchCancelEvent = state == PlatformTouchPoint::TouchCancelled;
      RefPtr<TouchList> &effectiveTouches = isTouchCancelEvent ? emptyList : touches;
      auto stateName = EventNameForTouchPointState(static_cast<PlatformTouchPoint::State>(state));

      for (auto &target : changed.Targets)
      {
        auto *targetNode = DynamicDowncast<Node>(target.get());
        krys_debug_assert(targetNode);

        RefPtr<TouchList> targetTouches =
          isTouchCancelEvent ? emptyList : touchesByTarget.find(target.get())->second;
        krys_debug_assert(targetTouches);

        auto *targetFrame = targetNode->NodeDocument().Frame();
        Ref<TouchEvent> touchEvent =
          TouchEvent::Create(effectiveTouches.get(), targetTouches.get(), changed.TouchList.get(), stateName,
                             targetFrame ? targetFrame->View() : nullptr, {}, event.Modifiers());
        (void)dom::EventDispatcher::DispatchToTarget(*touchEvent, target.get());
        swallowedEvent = swallowedEvent || touchEvent->DefaultPrevented() || touchEvent->DefaultHandled();
      }
    }

    return swallowedEvent;
  }

  bool EventHandler::HandleMousePressEventDoubleClick(const MouseEventWithHitTestResults &event) noexcept
  {
    if (event.Event().Button() != MouseButton::Left)
    {
      return false;
    }

    auto &selection = _frame.Document()->Selection();
    if (selection.IsRange())
    {
      // A double-click when range is already selected
      // should not change the selection.  So, do not call
      // SelectClosestWordFromHitTestResult, but do set
      // _selectionInitiationState to prevent HandleMouseReleaseEvent
      // from setting caret selection.
      _selectionInitiationState = ExtendedSelection;
      _dragStartSelection = selection.Selection().Range();
    }
    else if (MouseDownMayStartSelect())
    {
      SelectClosestWordFromHitTestResult(event.GetHitTestResult(),
                                         AppendTrailingWhitespaceForEvent(_frame, event));
    }

    return true;
  }

  bool EventHandler::HandleMousePressEventTripleClick(const MouseEventWithHitTestResults &event) noexcept
  {
    if (event.Event().Button() != MouseButton::Left)
    {
      return false;
    }

    RefPtr<Node> targetNode = ShareRefPtr(event.TargetNode());
    if (!(targetNode && RenderedStyleOf(*targetNode) && MouseDownMayStartSelect()))
    {
      return false;
    }

    VisibleSelection newSelection;
    VisiblePosition pos(PositionAtPoint(*targetNode, event.GetHitTestResult()));
    if (pos.IsNotNull())
    {
      newSelection = VisibleSelection(pos);
      newSelection.ExpandUsingGranularity(TextGranularity::ParagraphGranularity);
    }

    return ExpandAndUpdateSelectionForMouseDownIfNeeded(*targetNode, newSelection,
                                                        TextGranularity::ParagraphGranularity);
  }

  // FIXME: The editor client's shouldAllowSingleClickToChangeSelection, with the editor.
  bool EventHandler::HandleMousePressEventSingleClick(const MouseEventWithHitTestResults &event) noexcept
  {
    Ref<Frame> frame = ShareRef(_frame);
    (void)frame->Document()->UpdateLayoutIgnorePendingStylesheets();
    RefPtr<Node> targetNode = ShareRefPtr(event.TargetNode());
    if (!targetNode || !RenderedStyleOf(*targetNode) || !MouseDownMayStartSelect())
    {
      return false;
    }

    auto &selection = frame->Document()->Selection();

    // Extend the selection if the Shift key is down, unless the click is in a link.
    bool extendSelection = event.Event().ShiftKey() && !event.IsOverLink();

    // Don't restart the selection when the mouse is pressed on an
    // existing selection so we can allow for text dragging.
    if (auto *view = frame->View())
    {
      LayoutPoint vPoint {view->WindowToContents(FlooredPointI(event.Event().Position()))};
      if (!extendSelection && selection.Contains(vPoint))
      {
        _mouseDownWasSingleClickInSelection = true;
        return false;
      }
    }

    VisiblePosition visiblePosition(PositionAtPoint(*targetNode, event.GetHitTestResult()));
    if (visiblePosition.IsNull())
    {
      visiblePosition = VisiblePosition(FirstPositionInOrBeforeNode(targetNode.get()));
    }
    Position pos = visiblePosition.DeepEquivalent();

    VisibleSelection newSelection = selection.Selection();
    TextGranularity granularity = TextGranularity::CharacterGranularity;

    if (extendSelection && newSelection.IsCaretOrRange())
    {
      VisibleSelection selectionInUserSelectAll = ExpandSelectionToRespectSelectOnMouseDown(
        *targetNode, VisibleSelection(pos, VisibleSelection::DefaultAffinity));
      if (selectionInUserSelectAll.IsRange())
      {
        if (selectionInUserSelectAll.Start() < newSelection.Start())
        {
          pos = selectionInUserSelectAll.Start();
        }
        else if (newSelection.End() < selectionInUserSelectAll.End())
        {
          pos = selectionInUserSelectAll.End();
        }
      }

      if (!EditingBehavior(frame->Document()->GetSettings().EditingBehaviorType)
             .ShouldConsiderSelectionAsDirectional()
          && pos.IsNotNull())
      {
        // Shift-click shouldn't deselect a selection that was made right-to-left.
        Position start = newSelection.Start();
        Position end = newSelection.End();
        auto distanceToStart = TextDistance(start, pos);
        auto distanceToEnd = TextDistance(pos, end);
        if (distanceToStart <= distanceToEnd)
        {
          newSelection = VisibleSelection(end, pos);
        }
        else
        {
          newSelection = VisibleSelection(start, pos);
        }
      }
      else
      {
        if (newSelection.GetDirectionality() == Directionality::Strong)
        {
          RefPtr<Node> baseNode = ShareRefPtr(newSelection.IsBaseFirst()
                                                ? newSelection.CanonicalAnchor().ComputeNodeAfterPosition()
                                                : newSelection.CanonicalAnchor().ComputeNodeBeforePosition());
          if (!baseNode)
          {
            baseNode = ShareRefPtr(newSelection.CanonicalAnchor().GetContainerNode());
          }
          if (baseNode)
          {
            auto expandedBaseSelection = ExpandSelectionToRespectSelectOnMouseDown(
              *baseNode, VisibleSelection {newSelection.VisibleBase()});
            expandedBaseSelection.ExpandUsingGranularity(selection.Granularity());
            if (expandedBaseSelection.IsRange())
            {
              if (newSelection.IsBaseFirst() && pos < newSelection.Start())
              {
                newSelection.SetAnchor(expandedBaseSelection.End());
              }
              else if (!newSelection.IsBaseFirst() && newSelection.End() < pos)
              {
                newSelection.SetAnchor(expandedBaseSelection.Start());
              }
            }
          }
        }
        newSelection.SetFocus(pos);
      }

      if (selection.Granularity() != TextGranularity::CharacterGranularity)
      {
        granularity = selection.Granularity();
        newSelection.ExpandUsingGranularity(selection.Granularity());
      }
    }
    else
    {
      newSelection =
        ExpandSelectionToRespectSelectOnMouseDown(*targetNode, VisibleSelection(visiblePosition));
    }

    return UpdateSelectionForMouseDownDispatchingSelectStart(targetNode.get(), newSelection, granularity);
  }

  // FIXME: The Krystal.Web client's shouldUseMouseEventForSelection and quirks, once there are any. (There's
  // no image overlay text; see DIFFERENCES.md.)
  bool EventHandler::CanMouseDownStartSelect(const MouseEventWithHitTestResults &event) noexcept
  {
    auto *node = event.TargetNode();

    if (!node || !RenderedStyleOf(*node))
    {
      return true;
    }

    return node->CanStartSelection() || Position::NodeIsUserSelectAll(node);
  }

  bool EventHandler::MouseDownMayStartSelect() const noexcept
  {
    return _mouseDownMayStartSelect;
  }

  // (No widgets, as frames and plug-ins aren't planned, and no image overlay text; see DIFFERENCES.md.)
  bool EventHandler::HandleMousePressEvent(const MouseEventWithHitTestResults &event) noexcept
  {
    Ref<Frame> frame = ShareRef(_frame);

    // Reset drag state.
    SetDragStateSource(nullptr);

    CancelFakeMouseMoveEvent();

    (void)frame->Document()->UpdateLayoutIgnorePendingStylesheets();

    // A press in the scrollbars' corner neither selects nor drags.
    if (auto *view = frame->View();
        view && view->IsPointInScrollbarCorner(FlooredPointI(event.Event().Position())))
    {
      return false;
    }

    // If we got the event back, that must mean it wasn't prevented,
    // so it's allowed to start a drag or selection if it wasn't in a scrollbar.
    _mouseDownMayStartSelect = CanMouseDownStartSelect(event) && !event.GetScrollbar();

    bool singleClick = event.Event().ClickCount() <= 1;

    // Careful that the drag starting logic stays in sync with EventMayStartDrag()
    // FIXME: EventMayStartDrag() does not check for shift key press, link or image event targets.
    // Single mouse down on links or images can always trigger drag-n-drop.
    bool isMouseDownOnLinkOrImage = event.IsOverLink() || event.GetHitTestResult().GetImage();
    _mouseDownMayStartDrag = singleClick && (!event.Event().ShiftKey() || isMouseDownOnLinkOrImage)
                             && ShouldAllowMouseDownToStartDrag();

    _mouseDownWasSingleClickInSelection = false;

    _mouseDownEvent = event.Event();

    _mousePressNode = ShareRefPtr(event.TargetNode());
    frame->Document()->SetSequentialFocusNavigationStartingPoint(event.TargetNode());

    _dragStartPosition = FlooredPointI(event.Event().Position());

    _mousePressed = true;
    _selectionInitiationState = HaveNotStartedSelection;

    bool swallowEvent = false;
    if (event.Event().ClickCount() == 2)
    {
      swallowEvent = HandleMousePressEventDoubleClick(event);
    }
    else if (event.Event().ClickCount() >= 3)
    {
      swallowEvent = HandleMousePressEventTripleClick(event);
    }
    else
    {
      swallowEvent = HandleMousePressEventSingleClick(event);
    }

    _mouseDownMayStartAutoscroll = [&]
    {
      // FIXME: Only within the visual viewport (visualViewportRect), once there's one.
      if (MouseDownMayStartSelect())
      {
        return true;
      }

      if (auto *view = _frame.View(); _mousePressNode && view && view->ScrollContainers())
      {
        auto *element = DynamicDowncast<Element>(*_mousePressNode);
        const auto *scroller = element ? view->ScrollerOf(*element) : nullptr;
        return Is<Document>(*_mousePressNode) || (scroller && scroller->CanAutoscroll());
      }
      auto *mousePressBox =
        _mousePressNode ? DynamicDowncast<RenderBox>(_mousePressNode->Renderer()) : nullptr;
      if (mousePressBox && mousePressBox->CanBeProgramaticallyScrolled())
      {
        return true;
      }

      return false;
    }();

    return swallowEvent;
  }

  VisiblePosition EventHandler::SelectionExtentRespectingEditingBoundary(const VisibleSelection &selection,
                                                                         const HitTestResult &result,
                                                                         Node *targetNode) noexcept
  {
    PointF selectionEndPoint = result.LocalPoint();
    auto *editableElement = selection.RootEditableElement();

    if (!targetNode || !RenderedStyleOf(*targetNode))
    {
      return {};
    }

    Node *adjustedTarget = targetNode;
    if (editableElement && !editableElement->Contains(targetNode))
    {
      if (!RenderedStyleOf(*editableElement))
      {
        return {};
      }

      if (!painting::PlacementOf(*targetNode))
      {
        PointF absolutePoint = targetNode->Renderer()->LocalToAbsolute(PointF(selectionEndPoint));
        selectionEndPoint = editableElement->Renderer()->AbsoluteToLocal(absolutePoint);
      }
      adjustedTarget = editableElement;
    }

    return PositionAtPoint(*adjustedTarget, PointF(result.PointInInnerNodeFrame()),
                           LayoutPoint(selectionEndPoint));
  }

  bool EventHandler::HandleMouseDraggedEvent(const MouseEventWithHitTestResults &event,
                                             CheckDragHysteresis checkDragHysteresis) noexcept
  {
    if (!_mousePressed)
    {
      return false;
    }

    Ref<Frame> frame = ShareRef(_frame);

    if (HandleDrag(event, checkDragHysteresis))
    {
      return true;
    }

    RefPtr<Node> targetNode = ShareRefPtr(event.TargetNode());
    if (event.Event().Button() != MouseButton::Left || !targetNode)
    {
      return false;
    }

    Node *autoscrolledFrom = targetNode.get();
    if (!RenderedStyleOf(*targetNode))
    {
      auto *parent = dom::TreeTraversal::ParentOrShadowHostElement(*targetNode);
      if (!parent)
      {
        return false;
      }

      if (!layout::ListBoxOf(parent) || !RenderedStyleOf(*parent))
      {
        return false;
      }
      autoscrolledFrom = parent;
    }

    _mouseDownMayStartDrag = false;

    if (_mouseDownMayStartAutoscroll && !_autoscrollController->PanScrollInProgress())
    {
      _autoscrollController->StartAutoscrollForSelection(*autoscrolledFrom);
      _mouseDownMayStartAutoscroll = false;
    }

    if (_selectionInitiationState != ExtendedSelection)
    {
      HitTestResult result(_mouseDownContentsPosition);
      frame->Document()->HitTest(HitTestRequest(), result);

      UpdateSelectionForMouseDrag(result);
    }
    else
    {
      (void)targetNode->NodeDocument().UpdateStyleIfNeeded();
    }
    UpdateSelectionForMouseDrag(event.GetHitTestResult());
    return true;
  }

  void EventHandler::UpdateSelectionForMouseDrag() noexcept
  {
    auto *view = _frame.View();
    if (!view)
    {
      return;
    }
    auto *document = _frame.Document();
    if (!document)
    {
      return;
    }

    constexpr EnumSet<HitTestRequest::Type> hitType {HitTestRequest::Type::ReadOnly,
                                                     HitTestRequest::Type::Active, HitTestRequest::Type::Move,
                                                     HitTestRequest::Type::DisallowUserAgentShadowContent};
    HitTestResult result(
      LayoutPoint(view->WindowToContents(FlooredPointI(_lastKnownMousePosition.value_or(PointD())))));
    document->HitTest(HitTestRequest(hitType), result);
    UpdateSelectionForMouseDrag(result);
  }

  // (There are no image overlays; see DIFFERENCES.md.)
  void EventHandler::UpdateSelectionForMouseDrag(const HitTestResult &hitTestResult) noexcept
  {
    if (!MouseDownMayStartSelect())
    {
      return;
    }

    RefPtr<Node> target = ShareRefPtr(hitTestResult.TargetNode());
    if (!target)
    {
      return;
    }

    auto &selection = _frame.Document()->Selection();
    VisiblePosition targetPosition =
      SelectionExtentRespectingEditingBoundary(selection.Selection(), hitTestResult, target.get());

    // Don't modify the selection if we're not on a node.
    if (targetPosition.IsNull())
    {
      return;
    }

    // Restart the selection if this is the first mouse move. This work is usually
    // done in HandleMousePressEvent, but not if the mouse press was on an existing selection.
    VisibleSelection oldSelection = selection.Selection();
    auto newSelection = oldSelection;

    // Special case to limit selection to the containing block for SVG text.
    // FIXME: Isn't there a better non-SVG-specific way to do this?
    if (RefPtr<Node> selectionBaseNode = ShareRefPtr(newSelection.CanonicalAnchor().DeprecatedNode()))
    {
      if (const auto *svgElement = DynamicDowncast<SVGElement>(*selectionBaseNode);
          svgElement && Is<SVGTextElement>(*svgElement)
          && RenderedContainingBlockOf(*target) != RenderedContainingBlockOf(*selectionBaseNode))
      {
        return;
      }
    }

    if (_selectionInitiationState == HaveNotStartedSelection && !DispatchSelectStart(target.get()))
    {
      _mouseDownMayStartSelect = false;
      return;
    }

    bool shouldSetDragStartSelection = false;
    if (_selectionInitiationState != ExtendedSelection)
    {
      // Always extend selection here because it's caused by a mouse drag
      _selectionInitiationState = ExtendedSelection;
      newSelection = VisibleSelection(targetPosition);
      shouldSetDragStartSelection = true;
    }

    RefPtr<Node> rootUserSelectAllForMousePressNode =
      Position::RootUserSelectAllForNode(_mousePressNode.get());
    if (rootUserSelectAllForMousePressNode
        && rootUserSelectAllForMousePressNode == Position::RootUserSelectAllForNode(target.get()))
    {
      newSelection.SetAnchor(PositionBeforeNode(rootUserSelectAllForMousePressNode.get())
                               .Upstream(EditingBoundaryCrossingRule::CanCrossEditingBoundary));
      newSelection.SetFocus(PositionAfterNode(rootUserSelectAllForMousePressNode.get())
                              .Downstream(EditingBoundaryCrossingRule::CanCrossEditingBoundary));
    }
    else
    {
      auto dragStart = [&]
      {
        return PositionAtPoint(*_mousePressNode, PointF(_frame.View()->WindowToContents(_dragStartPosition)),
                               LayoutPoint(_dragStartPosition));
      };
      auto targetVisiblePosition = [&]
      {
        return PositionAtPoint(*target, hitTestResult);
      };

      // Reset base for user select all when base is inside user-select-all area and extent < base.
      if (rootUserSelectAllForMousePressNode && targetVisiblePosition() < dragStart())
      {
        newSelection.SetAnchor(PositionAfterNode(rootUserSelectAllForMousePressNode.get())
                                 .Downstream(EditingBoundaryCrossingRule::CanCrossEditingBoundary));
      }

      RefPtr<Node> rootUserSelectAllForTarget = Position::RootUserSelectAllForNode(target.get());
      if (rootUserSelectAllForTarget && RenderedStyleOf(*_mousePressNode)
          && targetVisiblePosition() < dragStart())
      {
        newSelection.SetFocus(PositionBeforeNode(rootUserSelectAllForTarget.get())
                                .Upstream(EditingBoundaryCrossingRule::CanCrossEditingBoundary));
      }
      else if (rootUserSelectAllForTarget && RenderedStyleOf(*_mousePressNode))
      {
        newSelection.SetFocus(PositionAfterNode(rootUserSelectAllForTarget.get())
                                .Downstream(EditingBoundaryCrossingRule::CanCrossEditingBoundary));
      }
      else
      {
        newSelection.SetFocus(targetPosition);
      }
    }

    if (selection.Granularity() != TextGranularity::CharacterGranularity)
    {
      newSelection.ExpandUsingGranularity(selection.Granularity());
      if (!newSelection.IsBaseFirst() && !oldSelection.IsBaseFirst()
          && oldSelection.End() < newSelection.End())
      {
        newSelection.SetAnchor(oldSelection.End());
      }
      else if (newSelection.IsBaseFirst() && !oldSelection.IsBaseFirst()
               && oldSelection.Start() < newSelection.Start() && _dragStartSelection)
      {
        VisibleSelection dragStartSelection {*_dragStartSelection};
        dragStartSelection.ExpandUsingGranularity(selection.Granularity());
        if (!dragStartSelection.IsNoneOrOrphaned())
        {
          newSelection.SetAnchor(dragStartSelection.Start());
        }
      }
    }

    if (shouldSetDragStartSelection)
    {
      _dragStartSelection = newSelection.Range();
    }

    selection.SetSelectionByMouseIfDifferent(newSelection, selection.Granularity(),
                                             FrameSelection::EndPointsAdjustmentMode::AdjustAtBidiBoundary);
  }

  // FIXME: The event loop's and the view's activation handling of the mouse up (handleMouseUp), caret
  // browsing, and pasting the global selection on a middle click, with the platform, caret browsing and the
  // pasteboard.
  bool EventHandler::HandleMouseReleaseEvent(const MouseEventWithHitTestResults &event) noexcept
  {
    if (AutoscrollInProgress())
    {
      StopAutoscrollTimer();
    }

    Ref<Frame> frame = ShareRef(_frame);

    // Used to prevent mouseMoveEvent from initiating a drag before
    // the mouse is pressed again.
    _mousePressed = false;
    _capturesDragging = false;
    _mouseDownMayStartDrag = false;
    _mouseDownMayStartSelect = false;
    _mouseDownMayStartAutoscroll = false;

    bool handled = false;

    // Clear the selection if the mouse didn't move after the last mouse
    // press and it's not a context menu click.  We do this so when clicking
    // on the selection, the selection goes away.  However, if we are
    // editing, place the caret.
    auto &selection = frame->Document()->Selection();
    if (_mouseDownWasSingleClickInSelection && _selectionInitiationState != ExtendedSelection
        && _dragStartPosition == FlooredPointI(event.Event().Position()) && selection.IsRange()
        && event.Event().Button() != MouseButton::Right)
    {
      VisibleSelection newSelection;
      auto *node = event.TargetNode();
      if (node && RenderedStyleOf(*node) && node->HasEditableStyle())
      {
        auto pos = PositionAtPoint(*node, event.GetHitTestResult());
        newSelection = VisibleSelection(pos);
      }

      SetSelectionIfNeeded(selection, newSelection);

      handled = true;
    }

    return handled;
  }

  bool EventHandler::ShouldUpdateAutoscroll() const noexcept
  {
    return MousePressed();
  }

  PointI EventHandler::TargetPositionInWindowForSelectionAutoscroll() const noexcept
  {
    return FlooredPointI(_lastKnownMousePosition.value_or(PointD()));
  }

  Node *EventHandler::AutoscrollTarget() const noexcept
  {
    return _autoscrollController->AutoscrollTarget();
  }

  void EventHandler::UpdateAutoscrollTarget() noexcept
  {
    _autoscrollController->UpdateAutoscrollTarget();
  }

  bool EventHandler::PanScrollInProgress() const noexcept
  {
    return _autoscrollController->PanScrollInProgress();
  }

  void EventHandler::StartPanScrolling(Node &node) noexcept
  {
    if (_lastKnownMousePosition
        && _autoscrollController->StartPanScrolling(node, FlooredPointI(*_lastKnownMousePosition)))
    {
      InvalidateClick();
    }
  }

  bool EventHandler::AutoscrollInProgress() const noexcept
  {
    return _autoscrollController->AutoscrollInProgress();
  }

  bool EventHandler::IsAutoscrolling() const noexcept
  {
    return _autoscrollController->AutoscrollTarget() != nullptr;
  }

  void EventHandler::StopAutoscrollTimer(bool rendererIsBeingDestroyed) noexcept
  {
    _autoscrollController->StopAutoscrollTimer(rendererIsBeingDestroyed);
  }

#pragma endregion

#pragma region Drag and drop

  DragState &EventHandler::GetDragState() noexcept
  {
    static DragState &state = *new DragState;
    return state;
  }

  Element *EventHandler::DraggedElement() noexcept
  {
    return GetDragState().Source.get();
  }

  void EventHandler::SetDragStateSource(Element *element) const noexcept
  {
    auto *document = _frame.Document();
    if (auto *cache = document ? document->ExistingAXObjectCache() : nullptr)
    {
      cache->OnDragElementChanged(GetDragState().Source.get(), element);
    }
    GetDragState().Source = ShareRefPtr(element);
  }

  bool EventHandler::CanDropCurrentlyDraggedImageAsFile() noexcept
  {
    return true;
  }

  bool EventHandler::ShouldAllowMouseDownToStartDrag() noexcept
  {
    return true;
  }

  EnumSet<DragSourceAction> EventHandler::UpdateDragSourceActionsAllowed() const noexcept
  {
    auto *view = _frame.View();
    if (!view)
    {
      return {};
    }

    // The frame's view is the root view.
    return _frame.GetDragController().DelegateDragSourceAction(
      view->ContentsToWindow(RoundedPointI(_mouseDownContentsPosition)));
  }

  bool EventHandler::EventMayStartDrag(const PlatformMouseEvent &event) const noexcept
  {
    // This is a pre-flight check of whether the event might lead to a drag being started.  Be careful
    // that its logic needs to stay in sync with HandleMouseMoveEvent() and the way we set
    // _mouseDownMayStartDrag in HandleMousePressEvent
    auto *document = _frame.Document();
    if (!document)
    {
      return false;
    }

    if (event.Button() != MouseButton::Left || event.ClickCount() != 1)
    {
      return false;
    }

    auto *view = _frame.View();
    if (!view)
    {
      return false;
    }

    (void)UpdateDragSourceActionsAllowed();
    HitTestResult result(LayoutPoint(view->WindowToContents(FlooredPointI(event.Position()))));
    document->HitTest(
      HitTestRequest({HitTestRequest::Type::ReadOnly, HitTestRequest::Type::DisallowUserAgentShadowContent}),
      result);
    DragState state;
    auto *targetElement = result.TargetElement();
    return targetElement
           && _frame.GetDragController().DraggableElement(
             &_frame, targetElement, RoundedPointI(result.GetHitTestLocation().Point()), state);
  }

  bool EventHandler::DispatchDragEvent(DOMStringAtom eventType, Element &dragTarget,
                                       const PlatformMouseEvent &event, DataTransfer &dataTransfer) noexcept
  {
    Ref<Frame> frame = ShareRef(_frame);
    RefPtr<FrameView> view = ShareRefPtr(frame->View());

    // FIXME: We might want to dispatch a dragleave even if the view is gone.
    if (!view)
    {
      return false;
    }

    auto dragEvent = DragEvent::Create(eventType, true, true, true, event.Timestamp(), view.get(), 0,
                                       PointD(FlooredPointI(event.GlobalPosition())),
                                       PointD(FlooredPointI(event.Position())), event.MovementDelta().X(),
                                       event.MovementDelta().Y(), event.Modifiers(), MouseButton::Left, 0,
                                       nullptr, event.Force(), SyntheticClickType::NoTap, &dataTransfer);

    (void)dragTarget.DispatchEvent(*dragEvent);

    if (auto *cache = frame->Document() ? frame->Document()->ExistingAXObjectCache() : nullptr)
    {
      auto notification = [&]() -> Maybe<AXNotification>
      {
        if (eventType == u8"dragstart")
        {
          return AXNotification::DraggingStarted;
        }
        if (eventType == u8"dragend")
        {
          return AXNotification::DraggingEnded;
        }
        if (eventType == u8"dragenter")
        {
          return AXNotification::DraggingEnteredDropZone;
        }
        if (eventType == u8"dragleave")
        {
          return AXNotification::DraggingExitedDropZone;
        }
        if (eventType == u8"drop")
        {
          return AXNotification::DraggingDropped;
        }
        return null;
      }();
      if (notification)
      {
        cache->PostNotification(&dragTarget, *notification);
      }
    }

    return dragEvent->DefaultPrevented();
  }

  EventHandler::DragTargetResponse EventHandler::DispatchDragEnterOrDragOverEvent(
    DOMStringAtom eventType, Element &target, const PlatformMouseEvent &event,
    UniquePtr<Pasteboard> &&pasteboard, EnumSet<DragOperation> sourceOperationMask,
    bool draggingFiles) noexcept
  {
    auto dataTransfer = DataTransfer::CreateForUpdatingDropTarget(
      target.NodeDocument(), krys::move(pasteboard), sourceOperationMask, draggingFiles);
    bool accept = DispatchDragEvent(krys::move(eventType), target, event, *dataTransfer);
    dataTransfer->MakeInvalidForSecurity();
    if (accept && !dataTransfer->DropEffectIsUninitialized())
    {
      return {true, dataTransfer->DestinationOperationMask()};
    }
    return {accept, null};
  }

  EventHandler::DragTargetResponse
    EventHandler::UpdateDragAndDrop(const PlatformMouseEvent &event,
                                    const Func<UniquePtr<Pasteboard>()> &makePasteboard,
                                    EnumSet<DragOperation> sourceOperationMask, bool draggingFiles) noexcept
  {
    Ref<Frame> frame = ShareRef(_frame);
    if (!frame->View())
    {
      return {};
    }

    MouseEventWithHitTestResults mouseEvent = PrepareMouseEvent(
      HitTestRequest({HitTestRequest::Type::ReadOnly, HitTestRequest::Type::DisallowUserAgentShadowContent}),
      event);

    RefPtr<Element> newTarget;
    if (auto *targetNode = mouseEvent.TargetNode())
    {
      // Drag events should never go to non-element nodes (following IE, and proper mouseover/out dispatch)
      if (auto *element = DynamicDowncast<Element>(*targetNode))
      {
        newTarget = ShareRefPtr(element);
      }
      else
      {
        newTarget = ShareRefPtr(dom::TreeTraversal::ParentOrShadowHostElement(*targetNode));
      }
    }

    _autoscrollController->UpdateDragAndDrop(newTarget.get(), FlooredPointI(event.Position()),
                                             event.Timestamp());

    DragTargetResponse response;
    if (_dragTarget != newTarget)
    {
      // This ordering matches the HTML spec's drag-and-drop processing model.
      if (newTarget)
      {
        // As per the HTML spec, we must always fire a drag event before firing a dragenter, dragleave, or
        // dragover event.
        DispatchEventToDragSourceElement(event_names::Drag, event);
        response = DispatchDragEnterOrDragOverEvent(event_names::DragEnter, *newTarget, event,
                                                    makePasteboard(), sourceOperationMask, draggingFiles);
      }

      if (RefPtr<Element> dragTarget = _dragTarget)
      {
        auto dataTransfer = DataTransfer::CreateForUpdatingDropTarget(
          dragTarget->NodeDocument(), makePasteboard(), sourceOperationMask, draggingFiles);
        (void)DispatchDragEvent(event_names::DragLeave, *dragTarget, event, *dataTransfer);
        dataTransfer->MakeInvalidForSecurity();
      }

      if (newTarget)
      {
        // We do not explicitly call DispatchDragEvent here because it could ultimately result in the
        // appearance that two dragover events fired. So, we mark that we should only fire a dragover event on
        // the next call to this function.
        _shouldOnlyFireDragOverEvent = true;
      }
    }
    else if (newTarget)
    {
      // Note, when dealing with sub-frames, we may need to fire only a dragover event as a drag event may
      // have been fired earlier.
      if (!_shouldOnlyFireDragOverEvent)
      {
        DispatchEventToDragSourceElement(event_names::Drag, event);
      }
      response = DispatchDragEnterOrDragOverEvent(event_names::DragOver, *newTarget, event, makePasteboard(),
                                                  sourceOperationMask, draggingFiles);
      _shouldOnlyFireDragOverEvent = false;
    }
    _dragTarget = krys::move(newTarget);
    return response;
  }

  void EventHandler::CancelDragAndDrop(const PlatformMouseEvent &event, UniquePtr<Pasteboard> &&pasteboard,
                                       EnumSet<DragOperation> sourceOperationMask,
                                       bool draggingFiles) noexcept
  {
    Ref<Frame> frame = ShareRef(_frame);

    if (RefPtr<Element> dragTarget = _dragTarget)
    {
      DispatchEventToDragSourceElement(event_names::Drag, event);

      auto dataTransfer = DataTransfer::CreateForUpdatingDropTarget(
        dragTarget->NodeDocument(), krys::move(pasteboard), sourceOperationMask, draggingFiles);
      (void)DispatchDragEvent(event_names::DragLeave, *dragTarget, event, *dataTransfer);
      dataTransfer->MakeInvalidForSecurity();
    }
    ClearDragState();
  }

  bool EventHandler::PerformDragAndDrop(const PlatformMouseEvent &event, UniquePtr<Pasteboard> &&pasteboard,
                                        EnumSet<DragOperation> sourceOperationMask,
                                        bool draggingFiles) noexcept
  {
    Ref<Frame> frame = ShareRef(_frame);

    bool preventedDefault = false;
    if (RefPtr<Element> dragTarget = _dragTarget)
    {
      Ref<DataTransfer> dataTransfer = DataTransfer::CreateForDrop(
        dragTarget->NodeDocument(), krys::move(pasteboard), sourceOperationMask, draggingFiles);
      preventedDefault = DispatchDragEvent(event_names::Drop, *dragTarget, event, *dataTransfer);
      dataTransfer->MakeInvalidForSecurity();
    }
    ClearDragState();
    return preventedDefault;
  }

  void EventHandler::ClearDragState() noexcept
  {
    StopAutoscrollTimer();
    _dragStartSelection = null;
    _dragTarget = nullptr;
    _capturingMouseEventsElement = nullptr;
    _shouldOnlyFireDragOverEvent = false;
  }

  bool EventHandler::DragHysteresisExceeded(const PointF &dragViewportLocation) const noexcept
  {
    auto dragOperation = GetDragState().Type.ToSingleValue();
    krys_debug_assert(dragOperation);
    int32 threshold = GeneralDragHysteresis;
    if (dragOperation)
    {
      switch (*dragOperation)
      {
        case DragSourceAction::Selection: threshold = TextDragHysteresis; break;
        case DragSourceAction::Image:     threshold = ImageDragHysteresis; break;
        case DragSourceAction::Link:      threshold = LinkDragHysteresis; break;
        case DragSourceAction::Color:     threshold = ColorDragHystersis; break;
        case DragSourceAction::DHTML:     break;
      }
    }

    return MouseMovementExceedsThreshold(dragViewportLocation, threshold);
  }

  bool EventHandler::MouseMovementExceedsThreshold(const PointF &viewportLocation,
                                                   int32 pointsThreshold) const noexcept
  {
    auto *view = _frame.View();
    if (!view)
    {
      return false;
    }
    PointI location = view->WindowToContents(FlooredPointI(viewportLocation));
    SizeI delta = location - RoundedPointI(_mouseDownContentsPosition);

    return std::abs(delta.Width()) >= pointsThreshold || std::abs(delta.Height()) >= pointsThreshold;
  }

  void EventHandler::InvalidateDataTransfer() noexcept
  {
    if (!GetDragState().DataTransfer)
    {
      return;
    }
    GetDragState().DataTransfer->MakeInvalidForSecurity();
    GetDragState().DataTransfer = nullptr;
  }

  // The dragged content's markers (removeDraggedContentDocumentMarkersFromAllFramesInPage) are iOS's.
  void EventHandler::DragCancelled() noexcept
  {
  }

  // The dragged content's markers (addDraggedContentMarker) are iOS's.
  void EventHandler::DidStartDrag() noexcept
  {
  }

  void EventHandler::DragSourceEndedAt(const PlatformMouseEvent &event,
                                       EnumSet<DragOperation> dragOperationMask,
                                       MayExtendDragSession) noexcept
  {
    // Send a hit test request so that RenderLayer gets a chance to update the :hover and :active
    // pseudoclasses.
    (void)PrepareMouseEvent(
      HitTestRequest({HitTestRequest::Type::Release, HitTestRequest::Type::DisallowUserAgentShadowContent}),
      event);

    if (ShouldDispatchEventsToDragSourceElement())
    {
      GetDragState().DataTransfer->SetDestinationOperationMask(dragOperationMask);
      DispatchEventToDragSourceElement(event_names::DragEnd, event);
    }
    InvalidateDataTransfer();

    SetDragStateSource(nullptr);
    // In case the drag was ended due to an escape key press we need to ensure
    // that consecutive mousemove events don't reinitiate the drag and drop.
    _mouseDownMayStartDrag = false;
  }

  void EventHandler::UpdateDragStateAfterEditDragIfNeeded(Element &rootEditableElement) noexcept
  {
    // If inserting the dragged contents removed the drag source, we still want to fire dragend at the root
    // editable element.
    if (DraggedElement() && !DraggedElement()->IsConnected())
    {
      SetDragStateSource(&rootEditableElement);
    }
  }

  bool EventHandler::ShouldDispatchEventsToDragSourceElement() noexcept
  {
    return DraggedElement() && GetDragState().DataTransfer && GetDragState().ShouldDispatchEvents;
  }

  void EventHandler::DispatchEventToDragSourceElement(DOMStringAtom eventType,
                                                      const PlatformMouseEvent &event) noexcept
  {
    if (ShouldDispatchEventsToDragSourceElement())
    {
      Ref<Element> draggedElement = ShareRef(*DraggedElement());
      (void)DispatchDragEvent(krys::move(eventType), *draggedElement, event, *GetDragState().DataTransfer);
    }
  }

  bool EventHandler::DispatchDragStartEventOnSourceElement(DataTransfer &dataTransfer) noexcept
  {
    Ref<Element> draggedElement = ShareRef(*DraggedElement());
    _frame.GetDragController().PrepareForDragStart(_frame, GetDragState().Type, *draggedElement, dataTransfer,
                                                   RoundedPointI(_mouseDownContentsPosition));
    return !DispatchDragEvent(event_names::DragStart, *draggedElement, _mouseDownEvent, dataTransfer)
           && !_frame.Document()->Selection().Selection().IsInPasswordField();
  }

  bool EventHandler::HandleDrag(const MouseEventWithHitTestResults &event,
                                CheckDragHysteresis checkDragHysteresis) noexcept
  {
    if (event.Event().Button() != MouseButton::Left
        || event.Event().GetType() != PlatformEvent::Type::MouseMoved)
    {
      // If we allowed the other side of the bridge to handle a drag
      // last time, then _mousePressed might still be set. So we
      // clear it now to make sure the next move after a drag
      // doesn't look like a drag.
      _mousePressed = false;
      return false;
    }

    Ref<Frame> frame = ShareRef(_frame);
    auto &dragState = GetDragState();

    // Careful that the drag starting logic stays in sync with EventMayStartDrag().
    if (_mouseDownMayStartDrag && !DraggedElement())
    {
      dragState.ShouldDispatchEvents = UpdateDragSourceActionsAllowed().contains(DragSourceAction::DHTML);

      // Try to find an element that wants to be dragged.
      HitTestResult result(_mouseDownContentsPosition);
      frame->Document()->HitTest(HitTestRequest({HitTestRequest::Type::ReadOnly,
                                                 HitTestRequest::Type::DisallowUserAgentShadowContent}),
                                 result);
      SetDragStateSource(frame->GetDragController()
                           .DraggableElement(frame.get(), result.TargetElement(),
                                             RoundedPointI(_mouseDownContentsPosition), dragState)
                           .get());

      if (!DraggedElement())
      {
        _mouseDownMayStartDrag = false; // no element is draggable
      }
      else
      {
        _dragMayStartSelectionInstead = dragState.Type.contains(DragSourceAction::Selection);
      }
    }

    // For drags starting in the selection, the user must wait between the mousedown and mousedrag,
    // or else we bail on the dragging stuff and allow selection to occur
    if (_mouseDownMayStartDrag && _dragMayStartSelectionInstead
        && dragState.Type.contains(DragSourceAction::Selection)
        && event.Event().Timestamp() - _mouseDownTimestamp < TextDragDelay)
    {
      krys_debug_assert(event.Event().GetType() == PlatformEvent::Type::MouseMoved);
      if (dragState.Type.contains(DragSourceAction::Image))
      {
        // ... unless the mouse is over an image, then we start dragging just the image
        dragState.Type = DragSourceAction::Image;
      }
      else if (!dragState.Type.ContainsAny({DragSourceAction::DHTML, DragSourceAction::Link}))
      {
        // ... but only bail if we're not over an unselectable element.
        _mouseDownMayStartDrag = false;
        SetDragStateSource(nullptr);
      }
      else
      {
        // Prevent the following case from occuring:
        // 1. User starts a drag immediately after mouse down over an unselectable element.
        // 2. We enter this block and decided that since we're over an unselectable element, don't cancel the
        //    drag.
        // 3. The drag gets resolved as a potential selection drag below /but/ we haven't exceeded the drag
        //    hysteresis yet.
        // 4. We enter this block again, and since it's now marked as a selection drag, we cancel the drag.
        _dragMayStartSelectionInstead = false;
      }
    }

    if (!_mouseDownMayStartDrag)
    {
      return !MouseDownMayStartSelect() && !_mouseDownMayStartAutoscroll;
    }
    krys_debug_assert(DraggedElement());

    if (!dragState.Type.HasExactlyOneBitSet())
    {
      krys_debug_assert(dragState.Type.contains(DragSourceAction::Selection));
      dragState.Type = DragSourceAction::Selection;
    }

    // We are starting a text/image/url drag, so the cursor should be an arrow
    // FIXME: Custom cursors aren't supported during drag and drop (default to pointer).
    _currentMouseCursor = Cursor(Cursor::Type::Pointer);

    if (checkDragHysteresis == ShouldCheckDragHysteresis
        && !DragHysteresisExceeded(PointF(event.Event().Position())))
    {
      return true;
    }

    // Once we're past the hysteresis point, we don't want to treat this gesture as a click
    InvalidateClick();

    EnumSet<DragOperation> sourceOperationMask;

    // This does work only if we missed a dragEnd. Do it anyway, just to make sure the old dataTransfer gets
    // numbed.
    // FIXME: Consider doing this earlier in this function as the earliest point we're sure it would be safe
    // to drop an old drag.
    InvalidateDataTransfer();

    RefPtr<web::Document> document = ShareRefPtr(frame->Document());
    if (!document)
    {
      return false;
    }

    dragState.DataTransfer = DataTransfer::CreateForDrag(*document);
    auto hasNonDefaultPasteboardData = HasNonDefaultPasteboardData::No;

    if (dragState.ShouldDispatchEvents)
    {
      krys_debug_assert(DraggedElement());
      auto dragStartDataTransfer = DataTransfer::CreateForDragStartEvent(DraggedElement()->NodeDocument());
      _mouseDownMayStartDrag = DispatchDragStartEventOnSourceElement(*dragStartDataTransfer);
      if (Downcast<StaticPasteboard>(dragStartDataTransfer->GetPasteboard()).HasNonDefaultData())
      {
        hasNonDefaultPasteboardData = HasNonDefaultPasteboardData::Yes;
      }
      dragState.DataTransfer->MoveDragState(krys::move(dragStartDataTransfer));

      if (RefPtr<Element> draggedElement = ShareRefPtr(DraggedElement());
          draggedElement && dragState.Type == EnumSet<DragSourceAction> {DragSourceAction::DHTML}
          && !dragState.DataTransfer->HasDragImage())
      {
        (void)draggedElement->NodeDocument().UpdateStyleIfNeeded();
        if (RenderedStyleOf(*draggedElement))
        {
          auto absolutePosition = painting::PlacementOf(*draggedElement)
                                    ? RenderedBoundsInDocument(*draggedElement).Location()
                                    : draggedElement->Renderer()->LocalToAbsolute();
          auto delta = RoundedPointI(_mouseDownContentsPosition) - RoundedPointI(absolutePosition);
          Ref<Element> element = draggedElement;
          dragState.DataTransfer->SetDragImage(krys::move(element), delta.Width(), delta.Height());
        }
        else
        {
          DispatchEventToDragSourceElement(event_names::DragEnd, event.Event());
          _mouseDownMayStartDrag = false;
          InvalidateDataTransfer();
          SetDragStateSource(nullptr);
          return true;
        }
      }

      dragState.DataTransfer->MakeInvalidForSecurity();

      if (_mouseDownMayStartDrag)
      {
        // Gather values from DHTML element, if it set any.
        sourceOperationMask = dragState.DataTransfer->SourceOperationMask();

        // A drag image update can be fired as a result of kicking off the drag. Because of that
        // reentrancy, we may think we've not started the drag when that happens. So we have to assume it's
        // started before we kick it off.
        dragState.DataTransfer->SetDragHasStarted();
      }
    }

    if (_mouseDownMayStartDrag)
    {
      _didStartDrag = frame->GetDragController().StartDrag(
        *frame, dragState, sourceOperationMask, event.Event(), RoundedPointI(_mouseDownContentsPosition),
        hasNonDefaultPasteboardData);
      // The host could re-enter this code and start another drag.
      if (_didStartDrag)
      {
        _mouseDownMayStartDrag = false;
        return true;
      }
      if (ShouldDispatchEventsToDragSourceElement())
      {
        // Drag was canned at the last minute. We owe dragSource a dragend event.
        DispatchEventToDragSourceElement(event_names::DragEnd, event.Event());
        _mouseDownMayStartDrag = false;
      }
    }

    if (!_mouseDownMayStartDrag)
    {
      // Something failed to start the drag, clean up.
      InvalidateDataTransfer();
      SetDragStateSource(nullptr);
    }

    // No more default handling (like selection), whether we're past the hysteresis bounds or not
    return true;
  }

#pragma endregion
}
