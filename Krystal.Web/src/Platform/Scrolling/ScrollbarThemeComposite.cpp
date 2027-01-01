/*
 * Copyright (C) 2008 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Platform/Scrolling/ScrollbarThemeComposite.hpp"
#include "Krystal.Web/Platform/Scrolling/Scrollbar.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web
{
  namespace
  {
    // Returns the size represented by track taking into account scrolling past the end of the document.
    KRYS_NODISCARD float UsedTotalSize(float currentPosition, int32 visibleSize, int32 totalSize) noexcept
    {
      float overhangAtStart = -currentPosition;
      float overhangAtEnd = currentPosition + static_cast<float>(visibleSize) - static_cast<float>(totalSize);
      float overhang = std::max({0.0f, overhangAtStart, overhangAtEnd});
      return static_cast<float>(totalSize) + overhang;
    }

    KRYS_NODISCARD float UsedTotalSize(Scrollbar &scrollbar) noexcept
    {
      return UsedTotalSize(scrollbar.CurrentPos(), scrollbar.VisibleSize(), scrollbar.TotalSize());
    }

    /// @brief How long a thumb is along a track @p trackLength long, showing @p visibleSize of
    /// @p usedTotalSize: in proportion, at least @p minimumLength, and gone once that doesn't fit.
    KRYS_NODISCARD int32 ScrollbarThumbLength(int32 trackLength, int32 visibleSize, float usedTotalSize,
                                              int32 minimumLength) noexcept
    {
      float proportion = static_cast<float>(visibleSize) / usedTotalSize;
      int32 length = static_cast<int32>(std::round(proportion * static_cast<float>(trackLength)));
      length = std::max(length, minimumLength);
      if (length > trackLength)
      {
        length =
          0; // Once the thumb is below the track length, it just goes away (to make more room for the track).
      }
      return length;
    }

    /// @brief Where a thumb @p thumbLength long is along a track @p trackLength long, scrolled
    /// @p currentPosition of @p usedTotalSize less @p visibleSize.
    KRYS_NODISCARD int32 ScrollbarThumbPosition(int32 trackLength, int32 thumbLength, int32 visibleSize,
                                                float usedTotalSize, float currentPosition) noexcept
    {
      float size = usedTotalSize - static_cast<float>(visibleSize);
      // Avoid doing a floating point divide by zero and return 1 when usedTotalSize == visibleSize.
      if (!size)
      {
        return 1;
      }
      float pos = std::max(0.0f, currentPosition) * static_cast<float>(trackLength - thumbLength) / size;
      return (pos < 1 && pos > 0) ? 1 : static_cast<int32>(pos);
    }
  }

  bool ScrollbarThemeComposite::Paint(Scrollbar &scrollbar, GraphicsContext &graphicsContext,
                                      const RectI &damageRect) noexcept
  {
    // Create the ScrollbarControlPartMask based on the damageRect
    ScrollbarControlPartMask scrollMask = NoPart;

    RectI backButtonStartPaintRect;
    RectI backButtonEndPaintRect;
    RectI forwardButtonStartPaintRect;
    RectI forwardButtonEndPaintRect;
    if (HasButtons(scrollbar))
    {
      backButtonStartPaintRect = BackButtonRect(scrollbar, BackButtonStartPart, true);
      if (damageRect.Intersects(backButtonStartPaintRect))
      {
        scrollMask |= BackButtonStartPart;
      }
      backButtonEndPaintRect = BackButtonRect(scrollbar, BackButtonEndPart, true);
      if (damageRect.Intersects(backButtonEndPaintRect))
      {
        scrollMask |= BackButtonEndPart;
      }
      forwardButtonStartPaintRect = ForwardButtonRect(scrollbar, ForwardButtonStartPart, true);
      if (damageRect.Intersects(forwardButtonStartPaintRect))
      {
        scrollMask |= ForwardButtonStartPart;
      }
      forwardButtonEndPaintRect = ForwardButtonRect(scrollbar, ForwardButtonEndPart, true);
      if (damageRect.Intersects(forwardButtonEndPaintRect))
      {
        scrollMask |= ForwardButtonEndPart;
      }
    }

    RectI startTrackRect;
    RectI thumbRect;
    RectI endTrackRect;
    RectI trackPaintRect = TrackRect(scrollbar, true);
    if (damageRect.Intersects(trackPaintRect))
    {
      scrollMask |= TrackBGPart;
    }
    bool thumbPresent = HasThumb(scrollbar);
    if (thumbPresent)
    {
      RectI track = TrackRect(scrollbar);
      SplitTrack(scrollbar, track, startTrackRect, thumbRect, endTrackRect);
      if (damageRect.Intersects(thumbRect))
      {
        scrollMask |= ThumbPart;
      }
      if (damageRect.Intersects(startTrackRect))
      {
        scrollMask |= BackTrackPart;
      }
      if (damageRect.Intersects(endTrackRect))
      {
        scrollMask |= ForwardTrackPart;
      }
    }

    WillPaintScrollbar(graphicsContext, scrollbar);

    // Paint the scrollbar background (only used by custom CSS scrollbars).
    PaintScrollbarBackground(graphicsContext, scrollbar);

    // Paint the back and forward buttons.
    if (scrollMask & BackButtonStartPart)
    {
      PaintButton(graphicsContext, scrollbar, backButtonStartPaintRect, BackButtonStartPart);
    }
    if (scrollMask & BackButtonEndPart)
    {
      PaintButton(graphicsContext, scrollbar, backButtonEndPaintRect, BackButtonEndPart);
    }
    if (scrollMask & ForwardButtonStartPart)
    {
      PaintButton(graphicsContext, scrollbar, forwardButtonStartPaintRect, ForwardButtonStartPart);
    }
    if (scrollMask & ForwardButtonEndPart)
    {
      PaintButton(graphicsContext, scrollbar, forwardButtonEndPaintRect, ForwardButtonEndPart);
    }

    if (scrollMask & TrackBGPart)
    {
      PaintTrackBackground(graphicsContext, scrollbar, trackPaintRect);
    }

    if ((scrollMask & ForwardTrackPart) || (scrollMask & BackTrackPart))
    {
      // Paint the track pieces above and below the thumb.
      if (scrollMask & BackTrackPart)
      {
        PaintTrackPiece(graphicsContext, scrollbar, startTrackRect, BackTrackPart);
      }
      if (scrollMask & ForwardTrackPart)
      {
        PaintTrackPiece(graphicsContext, scrollbar, endTrackRect, ForwardTrackPart);
      }

      // (There are no tickmarks, which mark find-in-page matches; see DIFFERENCES.md.)
    }

    // Paint the thumb.
    if (scrollMask & ThumbPart)
    {
      PaintThumb(graphicsContext, scrollbar, thumbRect);
    }

    DidPaintScrollbar(graphicsContext, scrollbar);
    return true;
  }

  ScrollbarPart ScrollbarThemeComposite::HitTest(Scrollbar &scrollbar, const PointI &position) noexcept
  {
    ScrollbarPart result = NoPart;
    if (!scrollbar.Enabled())
    {
      return result;
    }

    PointI testPosition = scrollbar.ConvertFromContainingWindow(position);
    testPosition.Move(scrollbar.X(), scrollbar.Y());

    if (!scrollbar.FrameRect().Contains(testPosition))
    {
      return NoPart;
    }

    result = ScrollbarBGPart;

    RectI track = TrackRect(scrollbar);
    if (track.Contains(testPosition))
    {
      RectI beforeThumbRect;
      RectI thumbRect;
      RectI afterThumbRect;
      SplitTrack(scrollbar, track, beforeThumbRect, thumbRect, afterThumbRect);
      if (thumbRect.Contains(testPosition))
      {
        result = ThumbPart;
      }
      else if (beforeThumbRect.Contains(testPosition))
      {
        result = BackTrackPart;
      }
      else if (afterThumbRect.Contains(testPosition))
      {
        result = ForwardTrackPart;
      }
      else
      {
        result = TrackBGPart;
      }
    }
    else if (BackButtonRect(scrollbar, BackButtonStartPart).Contains(testPosition))
    {
      result = BackButtonStartPart;
    }
    else if (BackButtonRect(scrollbar, BackButtonEndPart).Contains(testPosition))
    {
      result = BackButtonEndPart;
    }
    else if (ForwardButtonRect(scrollbar, ForwardButtonStartPart).Contains(testPosition))
    {
      result = ForwardButtonStartPart;
    }
    else if (ForwardButtonRect(scrollbar, ForwardButtonEndPart).Contains(testPosition))
    {
      result = ForwardButtonEndPart;
    }
    return result;
  }

  void ScrollbarThemeComposite::InvalidatePart(Scrollbar &scrollbar, ScrollbarPart part) noexcept
  {
    if (part == NoPart)
    {
      return;
    }

    RectI result;
    switch (part)
    {
      case BackButtonStartPart:    result = BackButtonRect(scrollbar, BackButtonStartPart, true); break;
      case BackButtonEndPart:      result = BackButtonRect(scrollbar, BackButtonEndPart, true); break;
      case ForwardButtonStartPart: result = ForwardButtonRect(scrollbar, ForwardButtonStartPart, true); break;
      case ForwardButtonEndPart:   result = ForwardButtonRect(scrollbar, ForwardButtonEndPart, true); break;
      case TrackBGPart:            result = TrackRect(scrollbar, true); break;
      case ScrollbarBGPart:        result = scrollbar.FrameRect(); break;
      default:
      {
        RectI beforeThumbRect, thumbRect, afterThumbRect;
        SplitTrack(scrollbar, TrackRect(scrollbar), beforeThumbRect, thumbRect, afterThumbRect);
        if (part == BackTrackPart)
        {
          result = beforeThumbRect;
        }
        else if (part == ForwardTrackPart)
        {
          result = afterThumbRect;
        }
        else
        {
          result = thumbRect;
        }
      }
    }
    result.MoveBy(-scrollbar.Location());
    scrollbar.InvalidateRect(result);
  }

  void ScrollbarThemeComposite::SplitTrack(Scrollbar &scrollbar, const RectI &unconstrainedTrackRect,
                                           RectI &beforeThumbRect, RectI &thumbRect,
                                           RectI &afterThumbRect) noexcept
  {
    // This function won't even get called unless we're big enough to have some combination of these three
    // rects where at least one of them is non-empty.
    RectI trackRect = ConstrainTrackRectToTrackPieces(scrollbar, unconstrainedTrackRect);
    int32 thickness =
      scrollbar.Orientation() == ScrollbarOrientation::Horizontal ? scrollbar.Height() : scrollbar.Width();
    int32 thumbPos = ThumbPosition(scrollbar);
    if (scrollbar.Orientation() == ScrollbarOrientation::Horizontal)
    {
      thumbRect = RectI(trackRect.X() + thumbPos, trackRect.Y() + (trackRect.Height() - thickness) / 2,
                        ThumbLength(scrollbar), thickness);
      beforeThumbRect =
        RectI(trackRect.X(), trackRect.Y(), thumbPos + thumbRect.Width() / 2, trackRect.Height());
      afterThumbRect = RectI(trackRect.X() + beforeThumbRect.Width(), trackRect.Y(),
                             trackRect.MaxX() - beforeThumbRect.MaxX(), trackRect.Height());
    }
    else
    {
      thumbRect = RectI(trackRect.X() + (trackRect.Width() - thickness) / 2, trackRect.Y() + thumbPos,
                        thickness, ThumbLength(scrollbar));
      beforeThumbRect =
        RectI(trackRect.X(), trackRect.Y(), trackRect.Width(), thumbPos + thumbRect.Height() / 2);
      afterThumbRect = RectI(trackRect.X(), trackRect.Y() + beforeThumbRect.Height(), trackRect.Width(),
                             trackRect.MaxY() - beforeThumbRect.MaxY());
    }
  }

  int32 ScrollbarThemeComposite::ThumbPosition(Scrollbar &scrollbar) noexcept
  {
    if (scrollbar.Enabled())
    {
      return ScrollbarThumbPosition(TrackLength(scrollbar), ThumbLength(scrollbar), scrollbar.VisibleSize(),
                                    UsedTotalSize(scrollbar), scrollbar.CurrentPos());
    }
    return 0;
  }

  int32 ScrollbarThemeComposite::ThumbLength(Scrollbar &scrollbar) noexcept
  {
    if (!scrollbar.Enabled())
    {
      return 0;
    }

    return ScrollbarThumbLength(TrackLength(scrollbar), scrollbar.VisibleSize(), UsedTotalSize(scrollbar),
                                MinimumThumbLength(scrollbar));
  }

  Pair<int32, int32> ScrollbarThemeComposite::ThumbPositionAndLength(int32 trackLength, int32 visibleSize,
                                                                     int32 totalSize, float currentPosition,
                                                                     ScrollbarWidth width,
                                                                     bool enabled) noexcept
  {
    if (!enabled)
    {
      return {0, 0};
    }
    auto usedTotalSize = UsedTotalSize(currentPosition, visibleSize, totalSize);
    auto length = ScrollbarThumbLength(trackLength, visibleSize, usedTotalSize, MinimumThumbLength(width));
    return {ScrollbarThumbPosition(trackLength, length, visibleSize, usedTotalSize, currentPosition), length};
  }

  int32 ScrollbarThemeComposite::MinimumThumbLength(Scrollbar &scrollbar) noexcept
  {
    return MinimumThumbLength(scrollbar.WidthStyle());
  }

  int32 ScrollbarThemeComposite::MinimumThumbLength(ScrollbarWidth width) noexcept
  {
    return ScrollbarThickness(width);
  }

  int32 ScrollbarThemeComposite::TrackPosition(Scrollbar &scrollbar) noexcept
  {
    RectI constrainedTrackRect = ConstrainTrackRectToTrackPieces(scrollbar, TrackRect(scrollbar));
    return scrollbar.Orientation() == ScrollbarOrientation::Horizontal
             ? constrainedTrackRect.X() - scrollbar.X()
             : constrainedTrackRect.Y() - scrollbar.Y();
  }

  int32 ScrollbarThemeComposite::TrackLength(Scrollbar &scrollbar) noexcept
  {
    RectI constrainedTrackRect = ConstrainTrackRectToTrackPieces(scrollbar, TrackRect(scrollbar));
    return scrollbar.Orientation() == ScrollbarOrientation::Horizontal ? constrainedTrackRect.Width()
                                                                       : constrainedTrackRect.Height();
  }

  RectI ScrollbarThemeComposite::ThumbRect(Scrollbar &scrollbar) noexcept
  {
    if (!HasThumb(scrollbar))
    {
      return RectI();
    }

    RectI track = TrackRect(scrollbar);
    RectI startTrackRect;
    RectI thumbRect;
    RectI endTrackRect;
    SplitTrack(scrollbar, track, startTrackRect, thumbRect, endTrackRect);

    return thumbRect;
  }
}
