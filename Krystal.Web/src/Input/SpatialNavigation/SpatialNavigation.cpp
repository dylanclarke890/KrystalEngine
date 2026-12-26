/*
 * Copyright (C) 2009 Nokia Corporation and/or its subsidiary(-ies)
 * Copyright (C) 2009 Antonio Gomes <tonikitoo@webkit.org>
 *
 * All rights reserved.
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

#include "Krystal.Web/Input/SpatialNavigation/SpatialNavigation.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/HTML/Elements/HTMLAreaElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Scrolling/ElementScroller.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Platform/Scrolling/Scrollbar.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web
{
  namespace
  {
    /// @brief How far each of two partly overlapping rects is shrunk, on every side, so a slight overlap
    /// doesn't stop one lying in a direction from the other.
    KRYS_NODISCARD constexpr int32 FudgeFactor() noexcept
    {
      return 2;
    }

    KRYS_NODISCARD LayoutRect FrameRectInAbsoluteCoordinates(Frame *frame) noexcept
    {
      return LayoutRect(frame->View()->VisibleContentRect());
    }

    bool AreRectsFullyAligned(html::FocusDirection, const LayoutRect &, const LayoutRect &) noexcept;

    bool AreRectsPartiallyAligned(html::FocusDirection, const LayoutRect &, const LayoutRect &) noexcept;

    bool AreRectsMoreThanFullScreenApart(html::FocusDirection, const LayoutRect &curRect,
                                         const LayoutRect &targetRect, const LayoutSize &viewSize) noexcept;

    bool IsRectInDirection(html::FocusDirection, const LayoutRect &, const LayoutRect &) noexcept;

    void DeflateIfOverlapped(LayoutRect &, LayoutRect &) noexcept;

    void EntryAndExitPointsForDirection(html::FocusDirection, const LayoutRect &startingRect,
                                        const LayoutRect &potentialRect, LayoutPoint &exitPoint,
                                        LayoutPoint &entryPoint) noexcept;

    bool IsScrollableNode(const ContainerNode &) noexcept;

    RectsAlignment AlignmentForRects(html::FocusDirection direction, const LayoutRect &curRect,
                                     const LayoutRect &targetRect, const LayoutSize &viewSize) noexcept
    {
      // If we found a node in full alignment, but it is too far away, ignore it.
      if (AreRectsMoreThanFullScreenApart(direction, curRect, targetRect, viewSize))
      {
        return RectsAlignment::None;
      }

      if (AreRectsFullyAligned(direction, curRect, targetRect))
      {
        return RectsAlignment::Full;
      }

      if (AreRectsPartiallyAligned(direction, curRect, targetRect))
      {
        return RectsAlignment::Partial;
      }

      return RectsAlignment::None;
    }

    KRYS_NODISCARD inline bool IsHorizontalMove(html::FocusDirection direction) noexcept
    {
      return direction == html::FocusDirection::Left || direction == html::FocusDirection::Right;
    }

    KRYS_NODISCARD inline LayoutUnit Start(html::FocusDirection direction, const LayoutRect &rect) noexcept
    {
      return IsHorizontalMove(direction) ? rect.Y() : rect.X();
    }

    KRYS_NODISCARD inline LayoutUnit Middle(html::FocusDirection direction, const LayoutRect &rect) noexcept
    {
      LayoutPoint center(rect.Center());
      return IsHorizontalMove(direction) ? center.Y() : center.X();
    }

    KRYS_NODISCARD inline LayoutUnit End(html::FocusDirection direction, const LayoutRect &rect) noexcept
    {
      return IsHorizontalMove(direction) ? rect.MaxY() : rect.MaxX();
    }

    // This method checks if rects |a| and |b| are fully aligned either vertically or
    // horizontally. In general, rects whose central point falls between the top or
    // bottom of each other are considered fully aligned.
    // Rects that match this criteria are preferable target nodes in move focus changing
    // operations.
    // * a = Current focused node's rect.
    // * b = Focus candidate node's rect.
    bool AreRectsFullyAligned(html::FocusDirection direction, const LayoutRect &a,
                              const LayoutRect &b) noexcept
    {
      LayoutUnit aStart, bStart, aEnd, bEnd;

      switch (direction)
      {
        case html::FocusDirection::Left:
          aStart = a.X();
          bEnd = b.MaxX();
          break;
        case html::FocusDirection::Right:
          aStart = b.X();
          bEnd = a.MaxX();
          break;
        case html::FocusDirection::Up:
          aStart = a.Y();
          bEnd = b.Y();
          break;
        case html::FocusDirection::Down:
          aStart = b.Y();
          bEnd = a.Y();
          break;
        default: krys_debug_assert(false); return false;
      }

      if (aStart < bEnd)
      {
        return false;
      }

      aStart = Start(direction, a);
      bStart = Start(direction, b);

      LayoutUnit aMiddle = Middle(direction, a);
      LayoutUnit bMiddle = Middle(direction, b);

      aEnd = End(direction, a);
      bEnd = End(direction, b);

      // Picture of the totally aligned logic:
      //
      //     Horizontal    Vertical        Horizontal     Vertical
      //  ****************************  *****************************
      //  *  _          *   _ _ _ _  *  *         _   *      _ _    *
      //  * |_|     _   *  |_|_|_|_| *  *  _     |_|  *     |_|_|   *
      //  * |_|....|_|  *      .     *  * |_|....|_|  *       .     *
      //  * |_|    |_| (1)     .     *  * |_|    |_| (2)      .     *
      //  * |_|         *     _._    *  *        |_|  *    _ _._ _  *
      //  *             *    |_|_|   *  *             *   |_|_|_|_| *
      //  *             *            *  *             *             *
      //  ****************************  *****************************

      // Horizontal    Vertical        Horizontal     Vertical
      // ****************************  *****************************
      // *  _......_   *   _ _ _ _  *  *  _          *    _ _ _ _  *
      // * |_|    |_|  *  |_|_|_|_| *  * |_|     _   *   |_|_|_|_| *
      // * |_|    |_|  *  .         *  * |_|    |_|  *           . *
      // * |_|        (3) .         *  * |_|....|_| (4)          . *
      // *             *  ._ _      *  *             *        _ _. *
      // *             *  |_|_|     *  *             *       |_|_| *
      // *             *            *  *             *             *
      // ****************************  *****************************

      return ((bMiddle >= aStart && bMiddle <= aEnd)    // (1)
              || (aMiddle >= bStart && aMiddle <= bEnd) // (2)
              || (bStart == aStart)                     // (3)
              || (bEnd == aEnd));                       // (4)
    }

    // This method checks if |start| and |dest| have a partial intersection, either
    // horizontally or vertically.
    // * a = Current focused node's rect.
    // * b = Focus candidate node's rect.
    bool AreRectsPartiallyAligned(html::FocusDirection direction, const LayoutRect &a,
                                  const LayoutRect &b) noexcept
    {
      LayoutUnit aStart = Start(direction, a);
      LayoutUnit bStart = Start(direction, b);
      LayoutUnit bMiddle = Middle(direction, b);
      LayoutUnit aEnd = End(direction, a);
      LayoutUnit bEnd = End(direction, b);

      // Picture of the partially aligned logic:
      //
      //    Horizontal       Vertical
      // ********************************
      // *  _            *   _ _ _      *
      // * |_|           *  |_|_|_|     *
      // * |_|.... _     *      . .     *
      // * |_|    |_|    *      . .     *
      // * |_|....|_|    *      ._._ _  *
      // *        |_|    *      |_|_|_| *
      // *        |_|    *              *
      // *               *              *
      // ********************************
      //
      // ... and variants of the above cases.
      return ((bStart >= aStart && bStart <= aEnd) || (bMiddle >= aStart && bMiddle <= aEnd)
              || (bEnd >= aStart && bEnd <= aEnd));
    }

    bool AreRectsMoreThanFullScreenApart(html::FocusDirection direction, const LayoutRect &curRect,
                                         const LayoutRect &targetRect, const LayoutSize &viewSize) noexcept
    {
      krys_debug_assert(IsRectInDirection(direction, curRect, targetRect));

      switch (direction)
      {
        case html::FocusDirection::Left:  return curRect.X() - targetRect.MaxX() > viewSize.Width();
        case html::FocusDirection::Right: return targetRect.X() - curRect.MaxX() > viewSize.Width();
        case html::FocusDirection::Up:    return curRect.Y() - targetRect.MaxY() > viewSize.Height();
        case html::FocusDirection::Down:  return targetRect.Y() - curRect.MaxY() > viewSize.Height();
        default:                          krys_debug_assert(false); return true;
      }
    }

    // Return true if rect |a| is below |b|. False otherwise.
    KRYS_NODISCARD inline bool Below(const LayoutRect &a, const LayoutRect &b) noexcept
    {
      return a.Y() > b.MaxY();
    }

    // Return true if rect |a| is on the right of |b|. False otherwise.
    KRYS_NODISCARD inline bool RightOf(const LayoutRect &a, const LayoutRect &b) noexcept
    {
      return a.X() > b.MaxX();
    }

    bool IsRectInDirection(html::FocusDirection direction, const LayoutRect &curRect,
                           const LayoutRect &targetRect) noexcept
    {
      switch (direction)
      {
        case html::FocusDirection::Left:  return targetRect.MaxX() <= curRect.X();
        case html::FocusDirection::Right: return targetRect.X() >= curRect.MaxX();
        case html::FocusDirection::Up:    return targetRect.MaxY() <= curRect.Y();
        case html::FocusDirection::Down:  return targetRect.Y() >= curRect.MaxY();
        default:                          krys_debug_assert(false); return false;
      }
    }

    void DeflateIfOverlapped(LayoutRect &a, LayoutRect &b) noexcept
    {
      if (!a.Intersects(b) || a.Contains(b) || b.Contains(a))
      {
        return;
      }

      LayoutUnit deflateFactor = -FudgeFactor();

      // Avoid negative width or height values.
      if ((a.Width() + 2 * deflateFactor > 0) && (a.Height() + 2 * deflateFactor > 0))
      {
        a.Inflate(deflateFactor);
      }

      if ((b.Width() + 2 * deflateFactor > 0) && (b.Height() + 2 * deflateFactor > 0))
      {
        b.Inflate(deflateFactor);
      }
    }

    /// @brief What scrolls @p container's box in its box layout, or null if nothing does.
    KRYS_NODISCARD ElementScroller *ScrollerOf(const ContainerNode &container) noexcept
    {
      const auto *element = DynamicDowncast<Element>(container);
      auto *view = container.NodeDocument().View();
      return element && view ? view->ScrollerOf(const_cast<Element &>(*element)) : nullptr;
    }

    bool IsScrollableNode(const ContainerNode &container) noexcept
    {
      krys_debug_assert(!Is<web::Document>(container));
      if (!container.HasChildNodes())
      {
        return false;
      }
      if (painting::PlacementOf(container))
      {
        const auto *scroller = ScrollerOf(container);
        return scroller && scroller->CanAutoscroll();
      }
      if (auto *renderBox = DynamicDowncast<RenderBox>(container.Renderer()))
      {
        return renderBox->CanBeScrolledAndHasScrollableArea();
      }
      return false;
    }

    // This method calculates the exitPoint from the startingRect and the entryPoint into the candidate rect.
    // The line between those 2 points is the closest distance between the 2 rects.
    void EntryAndExitPointsForDirection(html::FocusDirection direction, const LayoutRect &startingRect,
                                        const LayoutRect &potentialRect, LayoutPoint &exitPoint,
                                        LayoutPoint &entryPoint) noexcept
    {
      switch (direction)
      {
        case html::FocusDirection::Left:
          exitPoint.SetX(startingRect.X());
          entryPoint.SetX(potentialRect.MaxX());
          break;
        case html::FocusDirection::Up:
          exitPoint.SetY(startingRect.Y());
          entryPoint.SetY(potentialRect.MaxY());
          break;
        case html::FocusDirection::Right:
          exitPoint.SetX(startingRect.MaxX());
          entryPoint.SetX(potentialRect.X());
          break;
        case html::FocusDirection::Down:
          exitPoint.SetY(startingRect.MaxY());
          entryPoint.SetY(potentialRect.Y());
          break;
        default: krys_debug_assert(false);
      }

      switch (direction)
      {
        case html::FocusDirection::Left:
        case html::FocusDirection::Right:
          if (Below(startingRect, potentialRect))
          {
            exitPoint.SetY(startingRect.Y());
            entryPoint.SetY(potentialRect.MaxY());
          }
          else if (Below(potentialRect, startingRect))
          {
            exitPoint.SetY(startingRect.MaxY());
            entryPoint.SetY(potentialRect.Y());
          }
          else
          {
            exitPoint.SetY(std::max(startingRect.Y(), potentialRect.Y()));
            entryPoint.SetY(exitPoint.Y());
          }
          break;
        case html::FocusDirection::Up:
        case html::FocusDirection::Down:
          if (RightOf(startingRect, potentialRect))
          {
            exitPoint.SetX(startingRect.X());
            entryPoint.SetX(potentialRect.MaxX());
          }
          else if (RightOf(potentialRect, startingRect))
          {
            exitPoint.SetX(startingRect.MaxX());
            entryPoint.SetX(potentialRect.X());
          }
          else
          {
            exitPoint.SetX(std::max(startingRect.X(), potentialRect.X()));
            entryPoint.SetX(exitPoint.X());
          }
          break;
        default: krys_debug_assert(false);
      }
    }
  }

  FocusCandidate::FocusCandidate(Element *element, html::FocusDirection direction) noexcept
      : Distance(MaxDistance()), IsOffscreen(true)

  {
    if (auto *area = DynamicDowncast<HTMLAreaElement>(element))
    {
      auto image = area->ImageElement();
      if (!image || !RenderedStyleOf(*image))
      {
        return;
      }

      VisibleNode = CreateWeakPtr(static_cast<Element *>(image.get()));
      Rect = VirtualRectForAreaElementAndDirection(area, direction);
    }
    else
    {
      if (!RenderedStyleOf(*element))
      {
        return;
      }

      VisibleNode = CreateWeakPtr(element);
      Rect = NodeRectInAbsoluteCoordinates(*element, true /* ignore border */);
    }

    FocusableNode = CreateWeakPtr(element);
    IsOffscreen = HasOffscreenRect(*VisibleNode);
    IsOffscreenAfterScrolling = HasOffscreenRect(*VisibleNode, direction);
  }

  // Checks if |node| is offscreen the visible area (viewport) of its container
  // document. In case it is, one can scroll in direction or take any different
  // desired action later on.
  bool HasOffscreenRect(const Node &node, html::FocusDirection direction) noexcept
  {
    // Get the FrameView in which |node| is (which means the current viewport if |node|
    // is not in an inner document), so we can check if its content rect is visible
    // before we actually move the focus to it.
    auto *frameView = node.NodeDocument().View();
    if (!frameView)
    {
      return true;
    }

    krys_debug_assert(!frameView->LayoutContext().NeedsLayout());

    LayoutRect containerViewportRect(frameView->VisibleContentRect());
    // We want to select a node if it is currently off screen, but will be
    // exposed after we scroll. Adjust the viewport to post-scrolling position.
    // If the container has overflow:hidden, we cannot scroll, so we do not pass direction
    // and we do not adjust for scrolling.
    switch (direction)
    {
      case html::FocusDirection::Left:
        containerViewportRect.SetX(containerViewportRect.X() - Scrollbar::PixelsPerLineStep());
        containerViewportRect.SetWidth(containerViewportRect.Width() + Scrollbar::PixelsPerLineStep());
        break;
      case html::FocusDirection::Right:
        containerViewportRect.SetWidth(containerViewportRect.Width() + Scrollbar::PixelsPerLineStep());
        break;
      case html::FocusDirection::Up:
        containerViewportRect.SetY(containerViewportRect.Y() - Scrollbar::PixelsPerLineStep());
        containerViewportRect.SetHeight(containerViewportRect.Height() + Scrollbar::PixelsPerLineStep());
        break;
      case html::FocusDirection::Down:
        containerViewportRect.SetHeight(containerViewportRect.Height() + Scrollbar::PixelsPerLineStep());
        break;
      default: break;
    }

    if (const auto *placement = painting::PlacementOf(node))
    {
      // What the scroll containers it's in clip isn't on the screen.
      auto viewport = RectF(containerViewportRect);
      viewport.MoveBy(-PointF(frameView->GetScrollPosition()));
      return std::ranges::none_of(placement->FragmentsOf(node),
                                  [&](const painting::PlacedFragment &placed)
                                  {
                                    auto shown = placement->ClippedRectOf(
                                      placed, placed.Rect, nullptr,
                                      [](const painting::FragmentOverflowClip &clip)
                                      { return RectF(painting::FragmentOverflowClipRect(clip)); });
                                    return shown && !shown->IsEmpty() && viewport.Intersects(*shown);
                                  });
    }

    auto *render = node.Renderer();
    if (!render)
    {
      return true;
    }

    LayoutRect rect(render->AbsoluteClippedOverflowRectForSpatialNavigation());
    if (rect.IsEmpty())
    {
      return true;
    }

    return !containerViewportRect.Intersects(rect);
  }

  bool ScrollInDirection(Frame *frame, html::FocusDirection direction) noexcept
  {
    krys_debug_assert(frame);

    if (frame && CanScrollInDirection(*frame->Document(), direction))
    {
      LayoutUnit dx;
      LayoutUnit dy;
      switch (direction)
      {
        case html::FocusDirection::Left:  dx = -Scrollbar::PixelsPerLineStep(); break;
        case html::FocusDirection::Right: dx = Scrollbar::PixelsPerLineStep(); break;
        case html::FocusDirection::Up:    dy = -Scrollbar::PixelsPerLineStep(); break;
        case html::FocusDirection::Down:  dy = Scrollbar::PixelsPerLineStep(); break;
        default:                          krys_debug_assert(false); return false;
      }

      frame->View()->ScrollBy(SizeI(dx.ToInt(), dy.ToInt()));
      return true;
    }
    return false;
  }

  bool ScrollInDirection(const ContainerNode &container, html::FocusDirection direction) noexcept
  {
    if (auto *document = DynamicDowncast<web::Document>(container))
    {
      return ScrollInDirection(document->Frame(), direction);
    }

    if (!CanScrollInDirection(container, direction))
    {
      return false;
    }

    if (auto *scroller = ScrollerOf(container))
    {
      // By a line, or as much of one as is left.
      auto step = Scrollbar::PixelsPerLineStep();
      auto position = scroller->GetScrollPosition();
      auto wanted = position;
      switch (direction)
      {
        case html::FocusDirection::Left:  wanted.SetX(position.X() - step); break;
        case html::FocusDirection::Right: wanted.SetX(position.X() + step); break;
        case html::FocusDirection::Up:    wanted.SetY(position.Y() - step); break;
        case html::FocusDirection::Down:  wanted.SetY(position.Y() + step); break;
        default:                          krys_debug_assert(false); return false;
      }
      wanted =
        wanted.ConstrainedBetween(scroller->MinimumScrollPosition(), scroller->MaximumScrollPosition());
      (void)scroller->PanBy(wanted - position);
      return true;
    }

    if (auto *renderBox = container.GetRenderBox())
    {
      LayoutUnit dx;
      LayoutUnit dy;
      switch (direction)
      {
        case html::FocusDirection::Left:
          dx = -std::min<LayoutUnit>(Scrollbar::PixelsPerLineStep(), renderBox->ScrollLeft());
          break;
        case html::FocusDirection::Right:
          krys_debug_assert(renderBox->ScrollWidth() > (renderBox->ScrollLeft() + renderBox->ClientWidth()));
          dx = std::min<LayoutUnit>(Scrollbar::PixelsPerLineStep(),
                                    renderBox->ScrollWidth()
                                      - (renderBox->ScrollLeft() + renderBox->ClientWidth()));
          break;
        case html::FocusDirection::Up:
          dy = -std::min<LayoutUnit>(Scrollbar::PixelsPerLineStep(), renderBox->ScrollTop());
          break;
        case html::FocusDirection::Down:
          krys_debug_assert(renderBox->ScrollHeight() - (renderBox->ScrollTop() + renderBox->ClientHeight()));
          dy = std::min<LayoutUnit>(Scrollbar::PixelsPerLineStep(),
                                    renderBox->ScrollHeight()
                                      - (renderBox->ScrollTop() + renderBox->ClientHeight()));
          break;
        default: krys_debug_assert(false); return false;
      }

      if (auto *scrollableArea = renderBox->EnclosingLayer()->GetScrollableArea())
      {
        scrollableArea->ScrollByRecursively(SizeI(dx.ToInt(), dy.ToInt()));
      }
      return true;
    }

    return false;
  }

  ContainerNode *ScrollableEnclosingBoxOrParentFrameForNodeInDirection(html::FocusDirection direction,
                                                                       ContainerNode &container) noexcept
  {
    // A document has no parent frame to go on to: there's one frame.
    ContainerNode *parent = &container;
    do
    {
      parent = Is<web::Document>(*parent) ? nullptr : parent->ParentNode();
    } while (parent && !CanScrollInDirection(*parent, direction) && !Is<web::Document>(*parent));

    return parent;
  }

  bool CanScrollInDirection(const ContainerNode &container, html::FocusDirection direction) noexcept
  {
    if (Is<HTMLSelectElement>(container))
    {
      return false;
    }

    if (auto *document = DynamicDowncast<web::Document>(container))
    {
      return CanScrollInDirection(document->Frame(), direction);
    }

    if (!IsScrollableNode(container))
    {
      return false;
    }

    if (const auto *scroller = ScrollerOf(container))
    {
      const auto &style = *RenderedStyleOf(container);
      auto position = scroller->GetScrollPosition();
      auto minimum = scroller->MinimumScrollPosition();
      auto maximum = scroller->MaximumScrollPosition();
      auto scrollsX = style.OverflowX() != css::computed::Overflow::Hidden;
      auto scrollsY = style.OverflowY() != css::computed::Overflow::Hidden;
      switch (direction)
      {
        case html::FocusDirection::Left:  return scrollsX && position.X() > minimum.X();
        case html::FocusDirection::Up:    return scrollsY && position.Y() > minimum.Y();
        case html::FocusDirection::Right: return scrollsX && position.X() < maximum.X();
        case html::FocusDirection::Down:  return scrollsY && position.Y() < maximum.Y();
        default:                          krys_debug_assert(false); return false;
      }
    }

    if (auto *renderBox = container.GetRenderBox())
    {
      switch (direction)
      {
        case html::FocusDirection::Left:
          return renderBox->Style().OverflowX() != css::computed::Overflow::Hidden
                 && renderBox->ScrollLeft() > 0;
        case html::FocusDirection::Up:
          return renderBox->Style().OverflowY() != css::computed::Overflow::Hidden
                 && renderBox->ScrollTop() > 0;
        case html::FocusDirection::Right:
          return renderBox->Style().OverflowX() != css::computed::Overflow::Hidden
                 && renderBox->ScrollLeft() + renderBox->ClientWidth() < renderBox->ScrollWidth();
        case html::FocusDirection::Down:
          return renderBox->Style().OverflowY() != css::computed::Overflow::Hidden
                 && renderBox->ScrollTop() + renderBox->ClientHeight() < renderBox->ScrollHeight();
        default: krys_debug_assert(false); return false;
      }
    }
    krys_debug_assert(false);
    return false;
  }

  bool CanScrollInDirection(const Frame *frame, html::FocusDirection direction) noexcept
  {
    if (!frame || !frame->View())
    {
      return false;
    }
    ScrollbarMode verticalMode;
    ScrollbarMode horizontalMode;
    frame->View()->CalculateScrollbarModesForLayout(horizontalMode, verticalMode);
    if ((direction == html::FocusDirection::Left || direction == html::FocusDirection::Right)
        && ScrollbarMode::AlwaysOff == horizontalMode)
    {
      return false;
    }
    if ((direction == html::FocusDirection::Up || direction == html::FocusDirection::Down)
        && ScrollbarMode::AlwaysOff == verticalMode)
    {
      return false;
    }
    LayoutSize size(frame->View()->TotalContentsSize());
    LayoutPoint scrollPosition(frame->View()->GetScrollPosition());
    LayoutRect rect(
      frame->View()->UnobscuredContentRect(ScrollableArea::VisibleContentRectIncludesScrollbars::Yes));

    // FIXME: wrong in RTL documents.
    switch (direction)
    {
      case html::FocusDirection::Left:  return scrollPosition.X() > 0;
      case html::FocusDirection::Up:    return scrollPosition.Y() > 0;
      case html::FocusDirection::Right: return rect.Width() + scrollPosition.X() < size.Width();
      case html::FocusDirection::Down:  return rect.Height() + scrollPosition.Y() < size.Height();
      default:                          krys_debug_assert(false); return false;
    }
  }

  LayoutRect NodeRectInAbsoluteCoordinates(const ContainerNode &containerNode, bool ignoreBorder) noexcept
  {
    krys_debug_assert(RenderedStyleOf(containerNode)
                      && !containerNode.NodeDocument().View()->LayoutContext().NeedsLayout());

    if (auto *document = DynamicDowncast<web::Document>(containerNode))
    {
      return FrameRectInAbsoluteCoordinates(document->Frame());
    }

    if (const auto *renderedStyle = RenderedStyleOf(containerNode))
    {
      LayoutRect rect(EnclosingRectI(RenderedBoundsInDocument(containerNode)));
      // For authors that use border instead of outline in their CSS, we compensate by ignoring the border
      // when calculating the rect of the focused element.
      if (ignoreBorder)
      {
        const auto &style = *renderedStyle;
        auto left = css::ToUsed<LayoutUnit>(style.BorderLeftWidth(), style.UsedZoomForLength());
        auto top = css::ToUsed<LayoutUnit>(style.BorderTopWidth(), style.UsedZoomForLength());
        auto right = css::ToUsed<LayoutUnit>(style.BorderRightWidth(), style.UsedZoomForLength());
        auto bottom = css::ToUsed<LayoutUnit>(style.BorderBottomWidth(), style.UsedZoomForLength());
        rect.Move(left, top);
        rect.SetWidth(rect.Width() - left - right);
        rect.SetHeight(rect.Height() - top - bottom);
      }
      return rect;
    }

    return {};
  }

  bool AreElementsOnSameLine(const FocusCandidate &firstCandidate,
                             const FocusCandidate &secondCandidate) noexcept
  {
    if (firstCandidate.IsNull() || secondCandidate.IsNull())
    {
      return false;
    }

    const auto &firstNode = *firstCandidate.VisibleNode;
    const auto &secondNode = *secondCandidate.VisibleNode;
    if (!RenderedStyleOf(firstNode) || !RenderedStyleOf(secondNode))
    {
      return false;
    }

    if (!firstCandidate.Rect.Intersects(secondCandidate.Rect))
    {
      return false;
    }

    if (Is<HTMLAreaElement>(firstCandidate.FocusableNode.get())
        || Is<HTMLAreaElement>(secondCandidate.FocusableNode.get()))
    {
      return false;
    }

    auto isInlineBox = [](const Node &node)
    {
      if (const auto *placement = painting::PlacementOf(node))
      {
        const auto *box = placement->Tree().BoxOf(node);
        return box && box->IsInlineBox();
      }
      return node.Renderer()->IsRenderInline();
    };
    if (!isInlineBox(firstNode) || !isInlineBox(secondNode))
    {
      return false;
    }

    if (RenderedContainingBlockOf(firstNode) != RenderedContainingBlockOf(secondNode))
    {
      return false;
    }

    return true;
  }

  // Consider only those nodes as candidate which are exactly in the focus-direction.
  // e.g. If we are moving down then the nodes that are above current focused node should be considered as
  // invalid.
  bool IsValidCandidate(html::FocusDirection direction, const FocusCandidate &current,
                        FocusCandidate &candidate) noexcept
  {
    LayoutRect currentRect = current.Rect;
    LayoutRect candidateRect = candidate.Rect;

    switch (direction)
    {
      case html::FocusDirection::Left:  return candidateRect.X() < currentRect.MaxX();
      case html::FocusDirection::Up:    return candidateRect.Y() < currentRect.MaxY();
      case html::FocusDirection::Right: return candidateRect.MaxX() > currentRect.X();
      case html::FocusDirection::Down:  return candidateRect.MaxY() > currentRect.Y();
      default:                          krys_debug_assert(false);
    }
    return false;
  }

  void DistanceDataForNode(html::FocusDirection direction, const FocusCandidate &current,
                           FocusCandidate &candidate) noexcept
  {
    if (AreElementsOnSameLine(current, candidate))
    {
      if ((direction == html::FocusDirection::Up && current.Rect.Y() > candidate.Rect.Y())
          || (direction == html::FocusDirection::Down && candidate.Rect.Y() > current.Rect.Y()))
      {
        candidate.Distance = 0;
        candidate.Alignment = RectsAlignment::Full;
        return;
      }
    }

    LayoutRect nodeRect = candidate.Rect;
    LayoutRect currentRect = current.Rect;
    DeflateIfOverlapped(currentRect, nodeRect);

    if (!IsRectInDirection(direction, currentRect, nodeRect))
    {
      return;
    }

    LayoutPoint exitPoint;
    LayoutPoint entryPoint;
    LayoutUnit sameAxisDistance;
    LayoutUnit otherAxisDistance;
    EntryAndExitPointsForDirection(direction, currentRect, nodeRect, exitPoint, entryPoint);

    switch (direction)
    {
      case html::FocusDirection::Left:
        sameAxisDistance = exitPoint.X() - entryPoint.X();
        otherAxisDistance = AbsoluteValue(exitPoint.Y() - entryPoint.Y());
        break;
      case html::FocusDirection::Up:
        sameAxisDistance = exitPoint.Y() - entryPoint.Y();
        otherAxisDistance = AbsoluteValue(exitPoint.X() - entryPoint.X());
        break;
      case html::FocusDirection::Right:
        sameAxisDistance = entryPoint.X() - exitPoint.X();
        otherAxisDistance = AbsoluteValue(entryPoint.Y() - exitPoint.Y());
        break;
      case html::FocusDirection::Down:
        sameAxisDistance = entryPoint.Y() - exitPoint.Y();
        otherAxisDistance = AbsoluteValue(entryPoint.X() - exitPoint.X());
        break;
      default: krys_debug_assert(false); return;
    }

    float x = ((entryPoint.X() - exitPoint.X()) * (entryPoint.X() - exitPoint.X())).ToFloat();
    float y = ((entryPoint.Y() - exitPoint.Y()) * (entryPoint.Y() - exitPoint.Y())).ToFloat();

    float euclidianDistance = std::sqrt(x + y);

    // Loosely based on http://www.w3.org/TR/WICD/#focus-handling
    // df = dotDist + dx + dy + 2 * (xdisplacement + ydisplacement) - sqrt(Overlap)

    float distance = euclidianDistance + sameAxisDistance.ToFloat() + 2 * otherAxisDistance.ToFloat();
    candidate.Distance = static_cast<int64>(std::roundf(distance));
    // The main frame's view: there's one frame.
    auto *view = candidate.VisibleNode->NodeDocument().View();
    if (!view)
    {
      return;
    }
    LayoutSize viewSize(view->VisibleContentRect().Size());
    candidate.Alignment = AlignmentForRects(direction, currentRect, nodeRect, viewSize);
  }

  bool CanBeScrolledIntoView(html::FocusDirection direction, const FocusCandidate &candidate) noexcept
  {
    krys_debug_assert(candidate.VisibleNode && candidate.IsOffscreen);
    LayoutRect candidateRect = candidate.Rect;
    for (ContainerNode *parentNode = candidate.VisibleNode->ParentNode(); parentNode;
         parentNode = parentNode->ParentNode())
    {
      const auto *parentStyle = RenderedStyleOf(*parentNode);
      if (!parentStyle)
      {
        continue;
      }
      LayoutRect parentRect = NodeRectInAbsoluteCoordinates(*parentNode);
      if (!candidateRect.Intersects(parentRect))
      {
        if (((direction == html::FocusDirection::Left || direction == html::FocusDirection::Right)
             && parentStyle->OverflowX() == css::computed::Overflow::Hidden)
            || ((direction == html::FocusDirection::Up || direction == html::FocusDirection::Down)
                && parentStyle->OverflowY() == css::computed::Overflow::Hidden))
        {
          return false;
        }
      }
      if (parentNode == candidate.EnclosingScrollableBox.get())
      {
        return CanScrollInDirection(*parentNode, direction);
      }
    }
    return true;
  }

  // The starting rect is the rect of the focused node, in document coordinates.
  // Compose a virtual starting rect if there is no focused node or if it is off screen.
  // The virtual rect is the edge of the container or frame. We select which
  // edge depending on the direction of the navigation.
  LayoutRect VirtualRectForDirection(html::FocusDirection direction, const LayoutRect &startingRect,
                                     LayoutUnit width) noexcept
  {
    LayoutRect virtualStartingRect = startingRect;
    switch (direction)
    {
      case html::FocusDirection::Left:
        virtualStartingRect.SetX(virtualStartingRect.MaxX() - width);
        virtualStartingRect.SetWidth(width);
        break;
      case html::FocusDirection::Up:
        virtualStartingRect.SetY(virtualStartingRect.MaxY() - width);
        virtualStartingRect.SetHeight(width);
        break;
      case html::FocusDirection::Right: virtualStartingRect.SetWidth(width); break;
      case html::FocusDirection::Down:  virtualStartingRect.SetHeight(width); break;
      default:                          krys_debug_assert(false);
    }

    return virtualStartingRect;
  }

  LayoutRect VirtualRectForAreaElementAndDirection(HTMLAreaElement *area,
                                                   html::FocusDirection direction) noexcept
  {
    krys_debug_assert(area);
    krys_debug_assert(area->ImageElement());
    // Area elements tend to overlap more than other focusable elements. We flatten the rect of the area
    // elements to minimize the effect of overlapping areas.
    LayoutRect rect = VirtualRectForDirection(direction, area->RectInDocument(), 1);
    return rect;
  }
}
