/*
 * Copyright (C) 2006, 2007, 2009, 2010, 2011 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Time/Timer.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"

namespace krys::web
{
  class Frame;
  class Node;
  class PlatformMouseEvent;
  class RenderBox;
  class RenderObject;

  /// @brief Scrolls the box a mouse drag that's selecting is in, while the mouse is held near or past its
  /// edge, the box a drag and drop is over, while it's held near its edge, and the box a middle button press
  /// was in, towards wherever the mouse goes from the press (pan scrolling).
  class AutoscrollController
  {
    KRYS_NON_COPY_MOVABLE(AutoscrollController);

    enum class AutoscrollType : uint8
    {
      None,
      Selection,
      DragAndDrop,
      /// Panning with the mouse still on the icon: releasing the button that started it doesn't stop it.
      Pan,
      /// Panning, and any release of a mouse button stops it.
      PanCanStop,
    };

  private:
    Timer _autoscrollTimer;
    /// @brief The element whose box it scrolls, or the document, for the viewport.
    WeakPtr<Node> _target;
    AutoscrollType _autoscrollType {AutoscrollType::None};
    PointI _dragAndDropAutoscrollReferencePosition;
    MonotonicTime::duration _dragAndDropAutoscrollStartTime {};
    PointI _panScrollStartPosition;
    PointI _panScrollMousePosition;

  public:
    AutoscrollController() noexcept;

    ~AutoscrollController() noexcept;

    /// @brief The element whose box is being autoscrolled, or the document if the viewport is, or null.
    KRYS_NODISCARD Node *AutoscrollTarget() const noexcept;

    KRYS_NODISCARD bool AutoscrollInProgress() const noexcept;

    KRYS_NODISCARD bool PanScrollInProgress() const noexcept;

    void StartAutoscrollForSelection(RenderObject *renderer) noexcept;

    /// @brief Finds the box to autoscroll again after a scroll passed on to an enclosing box: the nearest one
    /// that can autoscroll from what's under the pan's start (or the box itself, for other autoscrolls).
    void UpdateAutoscrollTarget() noexcept;

    /// @brief Starts panning the nearest box around @p node that can be, or the viewport, from
    /// @p lastKnownMousePosition (in the window).
    /// @return Whether there's one.
    bool StartPanScrolling(Node &node, const PointI &lastKnownMousePosition) noexcept;

    /// @brief A mouse button was released: stops panning, unless it's the release of the press that started
    /// it and the mouse hasn't moved away.
    void HandleMouseReleaseEvent(const PlatformMouseEvent &mouseEvent) noexcept;

    /// @brief A drag and drop moved over @p targetNode at @p eventPosition (in the window): scrolls the box
    /// it's near the edge of, after a moment.
    void UpdateDragAndDrop(Node *targetNode, const PointI &eventPosition,
                           MonotonicTime::duration eventTime) noexcept;

    void StopAutoscrollTimer(bool rendererIsBeingDestroyed = false) noexcept;

  private:
    void AutoscrollTimerFired() noexcept;

    void StartAutoscrollTimer() noexcept;

    /// @brief Pans the target towards @p mousePosition from the pan's start, and what's around it if it's at
    /// its end.
    void Pan(const PointI &mousePosition) noexcept;

    void UpdatePanScrollState(Frame &frame, const PointI &lastKnownMousePosition) noexcept;
  };
}
