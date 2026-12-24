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

#include "Krystal.Maths/Geometry/RoundedRect.hpp"

namespace krys
{
  class TransformationMatrix;
}

namespace krys::web
{
  class BoxPathOperation;
  class Path;
  class RayPathOperation;
  class RenderElement;
  class ShapePathOperation;
  struct TransformOperationData;

  namespace css
  {
    class ComputedStyle;
    struct OffsetPath;
  }

  /// @brief Where an element sits relative to the containing block its motion path is resolved against.
  struct MotionPathData
  {
    RoundedRect ContainingBlockBoundingRect;
    PointF OffsetFromContainingBlock;
    PointF UsedStartingPosition;
  };

  /// @brief Resolves `offset-path` operations into paths and applies motion path transforms.
  class MotionPath
  {
  public:
    /// @brief Whether @p offsetPath is resolved against a containing block: any path but a `path()`.
    KRYS_NODISCARD static bool NeedsContainingBlock(const css::computed::OffsetPath &offsetPath) noexcept;

    /// @brief The same for a box with @p style, whose border box is @p offset from the reference box that its
    /// `offset-path` takes of its containing block, which is @p containingBlockRect.
    KRYS_NODISCARD static MotionPathData
      MotionPathDataInContainingBlock(const css::ComputedStyle &style, const RoundedRect &containingBlockRect,
                                      PointF offset) noexcept;

    /// @brief Where @p renderer sits relative to the containing block its `offset-path` is resolved against,
    /// or nothing if it has no path that needs it (none, a `path()`, or a renderer without a layer model).
    KRYS_NODISCARD static Maybe<MotionPathData>
      MotionPathDataForRenderer(const RenderElement &renderer) noexcept;

    KRYS_NODISCARD static bool
      NeedsUpdateAfterContainingBlockLayout(const css::computed::OffsetPath &) noexcept;

    static void ApplyMotionPathTransform(TransformationMatrix &, const TransformOperationData &,
                                         PointF transformOrigin, css::computed::TransformBox, const Path &,
                                         Maybe<PointF> offsetAnchor, float offsetDistance, float offsetRotate,
                                         bool offsetRotateHasAuto) noexcept;

    KRYS_NODISCARD static Maybe<Path> ComputePathForBox(const BoxPathOperation &,
                                                        const TransformOperationData &) noexcept;

    KRYS_NODISCARD static Maybe<Path> ComputePathForShape(const ShapePathOperation &,
                                                          const TransformOperationData &) noexcept;

    KRYS_NODISCARD static Maybe<Path> ComputePathForRay(const RayPathOperation &,
                                                        const TransformOperationData &) noexcept;
  };
}
