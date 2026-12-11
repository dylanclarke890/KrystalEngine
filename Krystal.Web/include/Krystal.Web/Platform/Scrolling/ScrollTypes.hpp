/*
 * Copyright (C) 2006 Apple Inc. All rights reserved.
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

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"

namespace krys::web
{
  // scrollPosition is in content coordinates (0,0 is at scrollOrigin), so may have negative components.
  using ScrollPosition = PointI;
  // scrollOffset() is the value used by scrollbars (min is 0,0), and should never have negative components.
  using ScrollOffset = PointI;

  enum class ScrollType : bool
  {
    User,
    Programmatic,
  };

  enum class OverscrollBehavior : uint8
  {
    Auto,
    Contain,
    None,
  };

  consteval OverscrollBehavior MaxEnumValue(OverscrollBehavior) noexcept
  {
    return OverscrollBehavior::None;
  }

  enum class ScrollDirection : uint8
  {
    ScrollUp,
    ScrollDown,
    ScrollLeft,
    ScrollRight,
  };

  enum class ScrollAnimationStatus : uint8
  {
    NotAnimating,
    Animating,
  };

  enum class ScrollIsAnimated : bool
  {
    No,
    Yes,
  };

  enum class OverflowAnchor : bool
  {
    Auto,
    None,
  };

  consteval OverflowAnchor MaxEnumValue(OverflowAnchor) noexcept
  {
    return OverflowAnchor::None;
  }

  enum class ScrollGranularity : uint8
  {
    Line,
    Page,
    Document,
    Pixel,
  };

  enum class ScrollElasticity : uint8
  {
    Automatic,
    None,
    Allowed,
  };

  enum class ScrollbarOrientation : uint8
  {
    Horizontal,
    Vertical,
  };

  enum class ScrollbarWidth : uint8
  {
    Auto,
    Thin,
    None,
  };

  /// @brief The colours `scrollbar-color` gives a scrollbar's thumb and track.
  /// @see https://drafts.csswg.org/css-scrollbars/#scrollbar-color
  struct ScrollbarColor
  {
    Colour ThumbColor;
    Colour TrackColor;

    friend bool operator==(const ScrollbarColor &, const ScrollbarColor &) noexcept = default;
  };

  enum class NativeScrollbarVisibility : uint8
  {
    Visible,
    HiddenByStyle,
  };

  enum class OverlayScrollbarSizeRelevancy : bool
  {
    IgnoreOverlayScrollbarSize,
    IncludeOverlayScrollbarSize,
  };

  enum class ScrollbarOverlayStyle : uint8
  {
    Default,
    Dark,
    Light,
  };

  enum class ScrollClamping : bool
  {
    Unclamped,
    Clamped,
  };

  // This value controls the method used to select snap points during scrolling. This may either
  // be "directional" or "closest." The directional method only chooses snap points that are at or
  // beyond the scroll destination in the direction of the scroll. The "closest" method does not
  // have this constraint.
  enum class ScrollSnapPointSelectionMethod : uint8
  {
    Directional,
    Closest,
    /// @brief It doesn't snap: an autoscroll moves bit by bit, so it would never leave a snap position.
    None,
  };

  enum class ScrollbarMode : uint8
  {
    Auto,
    AlwaysOff,
    AlwaysOn,
  };

  /// @brief Whether scrolling something into view scrolls, and how far up the frames it goes.
  enum class SelectionRevealMode : uint8
  {
    Reveal,
    RevealUpToMainFrame,
    DelegateMainFrameScroll,
    DoNotReveal,
  };

  enum class AllowScrollingOverflowHidden : bool
  {
    No,
    Yes,
  };

  struct ScrollPositionChangeOptions
  {
    ScrollType Type;
    ScrollClamping Clamping = ScrollClamping::Clamped;
    ScrollIsAnimated Animated = ScrollIsAnimated::No;
    ScrollSnapPointSelectionMethod SnapPointSelectionMethod = ScrollSnapPointSelectionMethod::Closest;

    KRYS_NODISCARD static ScrollPositionChangeOptions CreateProgrammatic() noexcept
    {
      return {ScrollType::Programmatic};
    }

    KRYS_NODISCARD static ScrollPositionChangeOptions
      CreateProgrammaticWithOptions(ScrollIsAnimated animated,
                                    ScrollSnapPointSelectionMethod snapPointSelectionMethod =
                                      ScrollSnapPointSelectionMethod::Closest) noexcept
    {
      return {ScrollType::Programmatic, ScrollClamping::Clamped, animated, snapPointSelectionMethod};
    }

    KRYS_NODISCARD static ScrollPositionChangeOptions CreateUser() noexcept
    {
      return {ScrollType::User};
    }

    KRYS_NODISCARD static ScrollPositionChangeOptions CreateProgrammaticUnclamped() noexcept
    {
      return {ScrollType::Programmatic, ScrollClamping::Unclamped};
    }
  };

  KRYS_NODISCARD inline int32 OffsetForOrientation(ScrollOffset offset,
                                                   ScrollbarOrientation orientation) noexcept
  {
    switch (orientation)
    {
      case ScrollbarOrientation::Horizontal: return offset.X();
      case ScrollbarOrientation::Vertical:   return offset.Y();
    }
    krys_debug_assert(false);
    return 0;
  }

  enum ScrollLogicalDirection : uint8
  {
    ScrollBlockDirectionBackward,
    ScrollBlockDirectionForward,
    ScrollInlineDirectionBackward,
    ScrollInlineDirectionForward,
  };

  KRYS_NODISCARD constexpr ScrollDirection LogicalToPhysical(ScrollLogicalDirection direction,
                                                             bool isVertical, bool isFlipped) noexcept
  {
    switch (direction)
    {
      case ScrollBlockDirectionBackward:
      {
        if (isVertical)
        {
          return !isFlipped ? ScrollDirection::ScrollUp : ScrollDirection::ScrollDown;
        }
        return !isFlipped ? ScrollDirection::ScrollLeft : ScrollDirection::ScrollRight;
      }
      case ScrollBlockDirectionForward:
      {
        if (isVertical)
        {
          return !isFlipped ? ScrollDirection::ScrollDown : ScrollDirection::ScrollUp;
        }
        return !isFlipped ? ScrollDirection::ScrollRight : ScrollDirection::ScrollLeft;
      }
      case ScrollInlineDirectionBackward:
      {
        if (isVertical)
        {
          return !isFlipped ? ScrollDirection::ScrollLeft : ScrollDirection::ScrollRight;
        }
        return !isFlipped ? ScrollDirection::ScrollUp : ScrollDirection::ScrollDown;
      }
      case ScrollInlineDirectionForward:
      {
        if (isVertical)
        {
          return !isFlipped ? ScrollDirection::ScrollRight : ScrollDirection::ScrollLeft;
        }
        return !isFlipped ? ScrollDirection::ScrollDown : ScrollDirection::ScrollUp;
      }
    }
    return ScrollDirection::ScrollUp;
  }

  enum class ScrollEventAxis : uint8
  {
    Horizontal,
    Vertical,
  };

  KRYS_NODISCARD constexpr ScrollEventAxis AxisFromDirection(ScrollDirection direction) noexcept
  {
    switch (direction)
    {
      case ScrollDirection::ScrollUp:
      case ScrollDirection::ScrollDown:  return ScrollEventAxis::Vertical;
      case ScrollDirection::ScrollLeft:
      case ScrollDirection::ScrollRight: return ScrollEventAxis::Horizontal;
    }
    return ScrollEventAxis::Vertical;
  }

  /// @brief The parts of a scrollbar, as a bit set (`ScrollbarControlPartMask`).
  enum ScrollbarPart : uint32
  {
    NoPart = 0,
    BackButtonStartPart = 1,
    ForwardButtonStartPart = 1 << 1,
    BackTrackPart = 1 << 2,
    ThumbPart = 1 << 3,
    ForwardTrackPart = 1 << 4,
    BackButtonEndPart = 1 << 5,
    ForwardButtonEndPart = 1 << 6,
    ScrollbarBGPart = 1 << 7,
    TrackBGPart = 1 << 8,
    AllParts = 0xFF'FF'FF'FF,
  };

  using ScrollbarControlPartMask = uint32;

  enum ScrollbarButtonsPlacement : uint8
  {
    ScrollbarButtonsNone,
    ScrollbarButtonsSingle,
    ScrollbarButtonsDoubleStart,
    ScrollbarButtonsDoubleEnd,
    ScrollbarButtonsDoubleBoth,
  };

  /// @brief What pressing a scrollbar part does.
  enum class ScrollbarButtonPressAction : uint8
  {
    None,
    CenterOnThumb,
    StartDrag,
    Scroll,
  };

  /// @brief How a composited layer moves when an ancestor scroller scrolls.
  enum class ScrollPositioningBehavior : uint8
  {
    None,
    Moves,
    Stationary,
  };
}
