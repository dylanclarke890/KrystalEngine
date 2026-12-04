/*
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Graphics/Paths/PathElement.hpp"
#include "Krystal.Web/Graphics/Paths/PathSegment.hpp"

namespace krys
{
  class AffineTransform;
}

namespace krys::web
{
  /// @brief A path's segments, shared between copies of the path until one changes them.
  class PathStream final : public ThreadSafeRefCounted<PathStream>
  {
  private:
    List<PathSegment> _segments;

  public:
    KRYS_NODISCARD static Ref<PathStream> Create() noexcept;

    KRYS_NODISCARD static Ref<PathStream> Create(PathSegment &&) noexcept;

    KRYS_NODISCARD static Ref<PathStream> Create(const List<PointF> &) noexcept;

    KRYS_NODISCARD static Ref<PathStream> Create(List<PathSegment> &&) noexcept;

    /// @brief A copy, for a path about to change segments it shares.
    KRYS_NODISCARD Ref<PathStream> Copy() const noexcept;

    KRYS_NODISCARD bool DefinitelyEqual(const PathStream &) const noexcept;

    /// @brief Adds @p segment, split into a move and the rest if it includes its starting point.
    void AddSegment(PathSegment segment) noexcept;

    void Add(PathMoveTo) noexcept;

    void Add(PathLineTo) noexcept;

    void Add(PathQuadCurveTo) noexcept;

    void Add(PathBezierCurveTo) noexcept;

    void Add(PathArcTo) noexcept;

    void Add(PathArc) noexcept;

    void Add(PathClosedArc) noexcept;

    void Add(PathEllipse) noexcept;

    void Add(PathEllipseInRect) noexcept;

    void Add(PathRect) noexcept;

    void Add(PathRoundedRect) noexcept;

    void Add(PathCloseSubpath) noexcept;

    KRYS_NODISCARD const List<PathSegment> &Segments() const noexcept
    {
      return _segments;
    }

    void ApplySegments(const PathSegmentApplier &) const noexcept;

    /// @return Whether every segment could be applied as elements (if not, none were).
    KRYS_NODISCARD bool ApplyElements(const PathElementApplier &) const noexcept;

    /// @return Whether every segment could be transformed (if not, none were).
    KRYS_NODISCARD bool Transform(const AffineTransform &) noexcept;

    KRYS_NODISCARD Maybe<PathSegment> SingleSegment() const noexcept;

    KRYS_NODISCARD bool IsClosed() const noexcept;

    KRYS_NODISCARD PointF CurrentPoint() const noexcept;

    KRYS_NODISCARD RectF FastBoundingRect() const noexcept;

    KRYS_NODISCARD RectF BoundingRect() const noexcept;

    KRYS_NODISCARD static RectF ComputeFastBoundingRect(std::span<const PathSegment>) noexcept;

    KRYS_NODISCARD static RectF ComputeBoundingRect(std::span<const PathSegment>) noexcept;

  private:
    PathStream() noexcept = default;

    explicit PathStream(PathSegment &&) noexcept;

    explicit PathStream(List<PathSegment> &&) noexcept;

    KRYS_NODISCARD const PathMoveTo *LastIfMoveTo() const noexcept;
  };
}
