/*
 * Copyright (C) 2003, 2006, 2009 Apple Inc. All rights reserved.
 * Copyright (C) 2010 Google Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Maths/Geometry/GeometryForward.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include <algorithm>

namespace krys
{
  class TextStream;
}

namespace krys::web
{
  /// @brief The four corner radii of a `LayoutRoundedRect`.
  class LayoutRoundedRectRadii
  {
  private:
    LayoutSize _topLeft;
    LayoutSize _topRight;
    LayoutSize _bottomLeft;
    LayoutSize _bottomRight;

  public:
    LayoutRoundedRectRadii() noexcept = default;

    LayoutRoundedRectRadii(const LayoutSize &topLeft, const LayoutSize &topRight,
                           const LayoutSize &bottomLeft, const LayoutSize &bottomRight) noexcept
        : _topLeft(topLeft), _topRight(topRight), _bottomLeft(bottomLeft), _bottomRight(bottomRight)
    {
    }

    void SetTopLeft(const LayoutSize &size) noexcept
    {
      _topLeft = size;
    }

    void SetTopRight(const LayoutSize &size) noexcept
    {
      _topRight = size;
    }

    void SetBottomLeft(const LayoutSize &size) noexcept
    {
      _bottomLeft = size;
    }

    void SetBottomRight(const LayoutSize &size) noexcept
    {
      _bottomRight = size;
    }

    KRYS_NODISCARD const LayoutSize &TopLeft() const noexcept
    {
      return _topLeft;
    }

    KRYS_NODISCARD const LayoutSize &TopRight() const noexcept
    {
      return _topRight;
    }

    KRYS_NODISCARD const LayoutSize &BottomLeft() const noexcept
    {
      return _bottomLeft;
    }

    KRYS_NODISCARD const LayoutSize &BottomRight() const noexcept
    {
      return _bottomRight;
    }

    void SetRadiiForEdges(const LayoutRoundedRectRadii &, RectEdges<bool> includeEdges) noexcept;

    KRYS_NODISCARD bool IsZero() const noexcept;

    KRYS_NODISCARD bool AreRenderableInRect(const LayoutRect &) const noexcept;

    void MakeRenderableInRect(const LayoutRect &) noexcept;

    void Scale(float factor) noexcept;

    void Expand(LayoutUnit topWidth, LayoutUnit bottomWidth, LayoutUnit leftWidth,
                LayoutUnit rightWidth) noexcept;

    void Expand(LayoutUnit size) noexcept
    {
      Expand(size, size, size, size);
    }

    void Shrink(LayoutUnit topWidth, LayoutUnit bottomWidth, LayoutUnit leftWidth,
                LayoutUnit rightWidth) noexcept
    {
      Expand(-topWidth, -bottomWidth, -leftWidth, -rightWidth);
    }

    void Shrink(LayoutUnit size) noexcept
    {
      Shrink(size, size, size, size);
    }

    KRYS_NODISCARD LayoutRoundedRectRadii TransposedRadii() const noexcept
    {
      return {_topLeft.TransposedSize(), _topRight.TransposedSize(), _bottomLeft.TransposedSize(),
              _bottomRight.TransposedSize()};
    }

    KRYS_NODISCARD LayoutUnit MinimumRadius() const noexcept
    {
      return std::min({_topLeft.MinDimension(), _topRight.MinDimension(), _bottomLeft.MinDimension(),
                       _bottomRight.MinDimension()});
    }

    KRYS_NODISCARD LayoutUnit MaximumRadius() const noexcept
    {
      return std::max({_topLeft.MinDimension(), _topRight.MinDimension(), _bottomLeft.MinDimension(),
                       _bottomRight.MinDimension()});
    }

    KRYS_NODISCARD bool operator==(const LayoutRoundedRectRadii &) const noexcept = default;

    /// @brief The radii in floating point.
    KRYS_NODISCARD operator RoundedRect::Radii() const noexcept
    {
      return RoundedRect::Radii(SizeF(_topLeft), SizeF(_topRight), SizeF(_bottomLeft), SizeF(_bottomRight));
    }
  };

  /// @brief A layout rectangle with rounded corners.
  class LayoutRoundedRect
  {
  public:
    using Radii = LayoutRoundedRectRadii;

  private:
    LayoutRect _rect;
    Radii _radii;

  public:
    explicit LayoutRoundedRect(const LayoutRect &, const Radii & = Radii()) noexcept;

    LayoutRoundedRect(LayoutUnit, LayoutUnit, LayoutUnit width, LayoutUnit height) noexcept;

    LayoutRoundedRect(const LayoutRect &, const LayoutSize &topLeft, const LayoutSize &topRight,
                      const LayoutSize &bottomLeft, const LayoutSize &bottomRight) noexcept;

    KRYS_NODISCARD const LayoutRect &Rect() const noexcept
    {
      return _rect;
    }

    KRYS_NODISCARD const Radii &GetRadii() const noexcept
    {
      return _radii;
    }

    KRYS_NODISCARD bool IsRounded() const noexcept
    {
      return !_radii.IsZero();
    }

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return _rect.IsEmpty();
    }

    void SetRect(const LayoutRect &rect) noexcept
    {
      _rect = rect;
    }

    void SetRadii(const Radii &radii) noexcept
    {
      _radii = radii;
    }

    void SetRadiiForEdges(const Radii &radii, RectEdges<bool> includeEdges) noexcept
    {
      _radii.SetRadiiForEdges(radii, includeEdges);
    }

    void Move(const LayoutSize &size) noexcept
    {
      _rect.Move(size);
    }

    void MoveBy(const LayoutPoint &offset) noexcept
    {
      _rect.MoveBy(offset);
    }

    void Inflate(LayoutUnit size) noexcept
    {
      _rect.Inflate(size);
    }

    void InflateWithRadii(LayoutUnit size) noexcept;

    void ExpandRadii(LayoutUnit size) noexcept
    {
      _radii.Expand(size);
    }

    void ShrinkRadii(LayoutUnit size) noexcept
    {
      _radii.Shrink(size);
    }

    KRYS_NODISCARD bool IsRenderable() const noexcept;

    void AdjustRadii() noexcept;

    // Tests whether the quad intersects any part of this rounded rectangle.
    // This only works for convex quads.
    KRYS_NODISCARD bool IntersectsQuad(const QuadF &) const noexcept;

    KRYS_NODISCARD bool Contains(const LayoutRect &) const noexcept;

    KRYS_NODISCARD RoundedRect PixelSnappedRoundedRectForPainting(float deviceScaleFactor) const noexcept;

    KRYS_NODISCARD LayoutRoundedRect TransposedRect() const noexcept
    {
      return LayoutRoundedRect(_rect.TransposedRect(), _radii.TransposedRadii());
    }

    KRYS_NODISCARD bool operator==(const LayoutRoundedRect &) const noexcept = default;

    /// @brief The rounded rect in floating point, unsnapped.
    KRYS_NODISCARD explicit operator RoundedRect() const noexcept
    {
      return RoundedRect(RectF(_rect), _radii);
    }
  };

  TextStream &operator<<(TextStream &ts, const LayoutRoundedRect &roundedRect) noexcept;
}
