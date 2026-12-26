/*
 * Copyright (C) 2006-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2014 Google Inc. All rights reserved.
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

#include "Krystal.Web/Input/Internals/AutoscrollController.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Input/Internals/EventHandler.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Scrolling/ElementScroller.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollTree.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Platform/Events/PlatformMouseEvent.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include <cmath>

namespace krys::web
{
  namespace
  {
    constexpr MonotonicTime::duration AutoscrollDelay = std::chrono::milliseconds(200);
    constexpr MonotonicTime::duration AutoscrollInterval = std::chrono::milliseconds(50);

    /// @brief The band along the edges of a box that a drag and drop scrolls it from.
    constexpr int32 AutoscrollBeltSize = 20;

    /// @brief The renderer of what @p node is the autoscroll target for.
    KRYS_NODISCARD RenderBox *TargetBox(Node &node) noexcept
    {
      if (auto *document = DynamicDowncast<Document>(node))
      {
        return document->GetRenderView();
      }
      return node.GetRenderBox();
    }

    /// @brief What scrolls @p node's box in its box layout, or null if that isn't in use.
    KRYS_NODISCARD ElementScroller *TargetScroller(Node &node) noexcept
    {
      auto *element = DynamicDowncast<Element>(node);
      auto *view = node.NodeDocument().View();
      return element && view ? view->ScrollerOf(*element) : nullptr;
    }

    KRYS_NODISCARD bool CanAutoscroll(Node &node) noexcept
    {
      if (const auto *scroller = TargetScroller(node))
      {
        return scroller->CanAutoscroll();
      }
      const auto *box = TargetBox(node);
      return box && box->CanAutoscroll();
    }

    /// @brief @p node, or the nearest around it, whose box can be autoscrolled.
    KRYS_NODISCARD Node *FindAutoscrollTarget(Node *node) noexcept
    {
      while (node && !CanAutoscroll(*node))
      {
        node = node->ParentInComposedTree();
      }
      return node;
    }

    /// @brief How far past @p point (in the window) to scroll towards, if it's near an edge of @p node's box.
    KRYS_NODISCARD SizeI EdgeDirection(Node &node, const PointI &point) noexcept
    {
      auto &view = *node.NodeDocument().View();
      const auto *placement = TargetScroller(node) ? view.Placement() : nullptr;
      if (!placement)
      {
        const auto *box = TargetBox(node);
        return box ? box->CalculateAutoscrollDirection(point) : SizeI();
      }
      auto bounds = RectF {};
      for (const auto &quad : placement->QuadsOf(node))
      {
        bounds.Unite(quad.BoundingBox());
      }
      bounds.MoveBy(PointF(view.GetScrollPosition()));
      auto inWindow = view.ContentsToWindow(EnclosingRectI(bounds));
      auto along = [](int32 position, int32 start, int32 end)
      {
        return position < start + AutoscrollBeltSize ? -AutoscrollBeltSize
               : position > end - AutoscrollBeltSize ? AutoscrollBeltSize
                                                     : 0;
      };
      return SizeI(along(point.X(), inWindow.X(), inWindow.MaxX()),
                   along(point.Y(), inWindow.Y(), inWindow.MaxY()));
    }

    /// @brief How far a pan goes at a time along an axis with the mouse @p distance from its start: faster
    /// than the distance grows, as in WebKit.
    KRYS_NODISCARD int32 PanStep(int32 distance) noexcept
    {
      if (std::abs(distance) <= FrameView::NoPanScrollRadius)
      {
        return 0;
      }
      constexpr int32 speedReducer = 12;
      auto step = distance / speedReducer;
      return std::abs(step) > 1 ? static_cast<int32>(step * std::sqrt(static_cast<double>(std::abs(step))))
                                : step;
    }
  }

  AutoscrollController::AutoscrollController() noexcept
      : _autoscrollTimer(*this, &AutoscrollController::AutoscrollTimerFired)
  {
  }

  AutoscrollController::~AutoscrollController() noexcept = default;

  Node *AutoscrollController::AutoscrollTarget() const noexcept
  {
    return _target.get();
  }

  void AutoscrollController::UpdateAutoscrollTarget() noexcept
  {
    Node *node = _target.get();
    if (!node)
    {
      return;
    }

    if (PanScrollInProgress())
    {
      auto &frameView = *node->NodeDocument().View();
      auto hitTest = frameView.Frame().GetEventHandler().HitTestResultAtPoint(
        LayoutPoint(frameView.WindowToContents(_panScrollStartPosition)),
        {HitTestRequest::Type::ReadOnly, HitTestRequest::Type::Active});
      if (auto *nodeAtPoint = hitTest.InnerNode())
      {
        node = nodeAtPoint;
      }
    }

    node = FindAutoscrollTarget(node);
    _target = node ? CreateWeakPtr<Node>(node) : nullptr;
  }

  bool AutoscrollController::AutoscrollInProgress() const noexcept
  {
    return _autoscrollType == AutoscrollType::Selection;
  }

  bool AutoscrollController::PanScrollInProgress() const noexcept
  {
    return _autoscrollType == AutoscrollType::Pan || _autoscrollType == AutoscrollType::PanCanStop;
  }

  bool AutoscrollController::StartPanScrolling(Node &node, const PointI &lastKnownMousePosition) noexcept
  {
    // We don't want to trigger the autoscroll or the panScroll if it's already active
    if (_autoscrollTimer.IsActive())
    {
      return false;
    }

    auto *target = FindAutoscrollTarget(&node);
    if (!target)
    {
      return false;
    }

    _autoscrollType = AutoscrollType::Pan;
    _target = CreateWeakPtr<Node>(target);
    _panScrollStartPosition = lastKnownMousePosition;
    _panScrollMousePosition = lastKnownMousePosition;

    node.NodeDocument().View()->AddPanScrollIcon(lastKnownMousePosition);
    StartAutoscrollTimer();
    return true;
  }

  void AutoscrollController::HandleMouseReleaseEvent(const PlatformMouseEvent &mouseEvent) noexcept
  {
    if (_autoscrollType == AutoscrollType::Pan)
    {
      if (mouseEvent.Button() == MouseButton::Middle)
      {
        _autoscrollType = AutoscrollType::PanCanStop;
      }
    }
    else if (_autoscrollType == AutoscrollType::PanCanStop)
    {
      StopAutoscrollTimer();
    }
  }

  void AutoscrollController::UpdatePanScrollState(Frame &frame, const PointI &lastKnownMousePosition) noexcept
  {
    // Over the icon at the press there's no scrolling, so the cursor doesn't point anywhere.
    auto radius = FrameView::NoPanScrollRadius;
    bool east = _panScrollStartPosition.X() < lastKnownMousePosition.X() - radius;
    bool west = _panScrollStartPosition.X() > lastKnownMousePosition.X() + radius;
    bool north = _panScrollStartPosition.Y() > lastKnownMousePosition.Y() + radius;
    bool south = _panScrollStartPosition.Y() < lastKnownMousePosition.Y() - radius;

    if (_autoscrollType == AutoscrollType::Pan && (east || west || north || south))
    {
      _autoscrollType = AutoscrollType::PanCanStop;
    }

    auto type = Cursor::Type::MiddlePanning;
    if (north)
    {
      type = east   ? Cursor::Type::NorthEastPanning
             : west ? Cursor::Type::NorthWestPanning
                    : Cursor::Type::NorthPanning;
    }
    else if (south)
    {
      type = east   ? Cursor::Type::SouthEastPanning
             : west ? Cursor::Type::SouthWestPanning
                    : Cursor::Type::SouthPanning;
    }
    else if (east)
    {
      type = Cursor::Type::EastPanning;
    }
    else if (west)
    {
      type = Cursor::Type::WestPanning;
    }
    frame.GetEventHandler().SetCurrentMouseCursor(Cursor(type));
  }

  void AutoscrollController::StartAutoscrollForSelection(Node &from) noexcept
  {
    // We don't want to trigger the autoscroll or the panScroll if it's already active
    if (_autoscrollTimer.IsActive())
    {
      return;
    }
    auto *node = &from;
    auto *target = FindAutoscrollTarget(node);
    // A list box selects as the mouse moves, with or without anything to scroll.
    if (!target && Is<HTMLSelectElement>(*node))
    {
      target = node;
    }
    if (!target)
    {
      return;
    }
    _autoscrollType = AutoscrollType::Selection;
    _target = CreateWeakPtr<Node>(target);
    StartAutoscrollTimer();
  }

  void AutoscrollController::UpdateDragAndDrop(Node *dropTargetNode, const PointI &eventPosition,
                                               MonotonicTime::duration eventTime) noexcept
  {
    SizeI offset;
    auto *target = FindAutoscrollTarget(dropTargetNode);
    if (target && target->NodeDocument().GetSettings().AutoscrollForDragAndDropEnabled)
    {
      offset = EdgeDirection(*target, eventPosition);
    }
    if (offset.IsZero())
    {
      StopAutoscrollTimer();
      return;
    }

    _dragAndDropAutoscrollReferencePosition = eventPosition + offset;

    if (_autoscrollType == AutoscrollType::None)
    {
      _autoscrollType = AutoscrollType::DragAndDrop;
      _target = CreateWeakPtr<Node>(target);
      _dragAndDropAutoscrollStartTime = eventTime;
      StartAutoscrollTimer();
    }
    else if (_target.get() != target)
    {
      _dragAndDropAutoscrollStartTime = eventTime;
      _target = CreateWeakPtr<Node>(target);
    }
  }

  void AutoscrollController::StopAutoscrollTimer(bool rendererIsBeingDestroyed) noexcept
  {
    auto *target = _target.get();
    _autoscrollTimer.Stop();
    _target = nullptr;

    auto *view = target ? target->NodeDocument().View() : nullptr;
    if (!view)
    {
      _autoscrollType = AutoscrollType::None;
      return;
    }

    if (auto *scrollable = rendererIsBeingDestroyed ? nullptr : TargetBox(*target))
    {
      // The selection made by dragging over a list box is final now.
      if (auto *select = DynamicDowncast<HTMLSelectElement>(*target);
          select && layout::ListBoxOf(select) && !select->IsDisabledFormControl())
      {
        select->ListBoxOnChange();
      }

      // The scrollers it moved didn't snap as it went: they snap now it's ended, the innermost first.
      if (const auto *tree = view->ScrollContainers())
      {
        if (const auto *element = DynamicDowncast<Element>(*target))
        {
          for (auto *scrolledElement : tree->ElementsFrom(*element))
          {
            if (auto *scroller = view->ScrollerOf(*scrolledElement))
            {
              scroller->SnapAfterScrollEnds();
            }
          }
        }
      }
      else if (auto *layer = scrollable->EnclosingLayer())
      {
        for (auto *scrollableLayer = layer->EnclosingScrollableLayer(IncludeSelf, CrossFrameBoundaries::No);
             scrollableLayer && !scrollableLayer->IsRenderViewLayer();
             scrollableLayer =
               scrollableLayer->EnclosingScrollableLayer(ExcludeSelf, CrossFrameBoundaries::No))
        {
          if (auto *scrollableArea = scrollableLayer->GetScrollableArea())
          {
            scrollableArea->SnapAfterScrollEnds();
          }
        }
      }
      view->SnapAfterScrollEnds();
    }

    if (PanScrollInProgress())
    {
      view->RemovePanScrollIcon();
      view->Frame().GetEventHandler().SetCurrentMouseCursor(Cursor(Cursor::Type::Pointer));
    }

    _autoscrollType = AutoscrollType::None;
  }

  void AutoscrollController::Pan(const PointI &mousePosition) noexcept
  {
    auto &target = *_target;
    auto &view = *target.NodeDocument().View();
    const auto *tree = TargetScroller(target) ? view.ScrollContainers() : nullptr;
    if (!tree)
    {
      if (auto *box = TargetBox(target))
      {
        box->PanScroll(_panScrollStartPosition, mousePosition);
      }
      return;
    }

    auto delta = SizeI(PanStep(mousePosition.X() - _panScrollStartPosition.X()),
                       PanStep(mousePosition.Y() - _panScrollStartPosition.Y()));
    auto left = delta;
    for (auto *element : tree->ElementsFrom(Downcast<Element>(target)))
    {
      auto *scroller = left.IsZero() ? nullptr : view.ScrollerOf(*element);
      if (scroller)
      {
        left = scroller->PanBy(left);
      }
    }
    if (left.IsZero())
    {
      return;
    }
    auto options = ScrollPositionChangeOptions::CreateProgrammatic();
    options.SnapPointSelectionMethod = ScrollSnapPointSelectionMethod::None;
    view.SetScrollPosition(view.GetScrollPosition() + left, options);
    UpdateAutoscrollTarget();
  }

  void AutoscrollController::AutoscrollTimerFired() noexcept
  {
    if (!_target || !_target->NodeDocument().View())
    {
      StopAutoscrollTimer();
      return;
    }

    Ref<Frame> frame = ShareRef(_target->NodeDocument().View()->Frame());
    switch (_autoscrollType)
    {
      case AutoscrollType::DragAndDrop:
      {
        if (MonotonicTime::Now() - _dragAndDropAutoscrollStartTime > AutoscrollDelay)
        {
          if (auto *box = TargetBox(*_target))
          {
            box->Autoscroll(_dragAndDropAutoscrollReferencePosition);
          }
        }
        break;
      }
      case AutoscrollType::Pan:
      case AutoscrollType::PanCanStop:
      {
        if (auto position = frame->GetEventHandler().LastKnownMousePosition())
        {
          // With the mouse out of the window its position says nothing: panning goes on as it was.
          auto mousePosition = FlooredPointI(*position);
          if (mousePosition.X() >= 0 && mousePosition.Y() >= 0)
          {
            _panScrollMousePosition = mousePosition;
          }
        }
        UpdatePanScrollState(*frame, _panScrollMousePosition);
        Pan(_panScrollMousePosition);
        break;
      }
      case AutoscrollType::Selection:
      {
        if (!frame->GetEventHandler().ShouldUpdateAutoscroll())
        {
          StopAutoscrollTimer();
          return;
        }
        frame->GetEventHandler().UpdateSelectionForMouseDrag();
        if (auto *select = _target && TargetScroller(*_target)
                             ? DynamicDowncast<HTMLSelectElement>(Downcast<Element>(*_target))
                             : nullptr)
        {
          select->AutoscrollListBox();
        }
        else if (auto *box = _target ? TargetBox(*_target) : nullptr)
        {
          box->Autoscroll(frame->GetEventHandler().TargetPositionInWindowForSelectionAutoscroll());
        }
        break;
      }
      case AutoscrollType::None: break;
    }
  }

  void AutoscrollController::StartAutoscrollTimer() noexcept
  {
    _autoscrollTimer.StartRepeating(AutoscrollInterval);
  }
}
