/*
 * Copyright (C) 2011 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"

namespace krys::web
{
  /// @brief A point, quad or both mapped through a chain of offsets and transforms, from a renderer to one of
  /// its ancestors or the other way round.
  class TransformState
  {
  public:
    enum class TransformDirection : bool
    {
      ApplyTransform,
      UnapplyInverseTransform,
    };

    enum class TransformAccumulation : bool
    {
      FlattenTransform,
      AccumulateTransform,
    };

  private:
    PointF _inputPoint;
    QuadF _inputQuad;

    // We only allocate the transform if we need to
    UniquePtr<TransformationMatrix> _accumulatedTransform;
    LayoutSize _accumulatedOffset;
    TransformDirection _direction;

  public:
    TransformState(TransformDirection mappingDirection, const PointF &p, const QuadF &quad) noexcept
        : _inputPoint(p), _inputQuad(quad), _direction(mappingDirection)
    {
    }

    TransformState(TransformDirection mappingDirection, const PointF &p) noexcept
        : _inputPoint(p), _direction(mappingDirection)
    {
    }

    TransformState(TransformDirection mappingDirection, const QuadF &quad) noexcept
        : _inputQuad(quad), _direction(mappingDirection)
    {
    }

    TransformState(const TransformState &other) noexcept
    {
      *this = other;
    }

    TransformState &operator=(const TransformState &other) noexcept;

    void Move(LayoutUnit x, LayoutUnit y,
              TransformAccumulation accumulate = TransformAccumulation::FlattenTransform) noexcept
    {
      Move(LayoutSize(x, y), accumulate);
    }

    void Move(const LayoutSize &offset,
              TransformAccumulation accumulate = TransformAccumulation::FlattenTransform) noexcept;

    void ApplyTransform(const TransformationMatrix &transformFromContainer,
                        TransformAccumulation accumulate = TransformAccumulation::FlattenTransform) noexcept;

    /// @brief The point mapped through the current transform.
    KRYS_NODISCARD PointF MappedPoint() const noexcept;

    /// @brief The quad mapped through the current transform.
    KRYS_NODISCARD QuadF MappedQuad() const noexcept;

  private:
    void Flatten() noexcept;

    void TranslateTransform(const LayoutSize &offset, TransformDirection direction) noexcept;

    KRYS_NODISCARD bool ShouldFlattenBefore(TransformAccumulation accumulate) const noexcept
    {
      return accumulate == TransformAccumulation::FlattenTransform
             && _direction != TransformDirection::ApplyTransform;
    }

    KRYS_NODISCARD bool ShouldFlattenAfter(TransformAccumulation accumulate) const noexcept
    {
      return accumulate == TransformAccumulation::FlattenTransform
             && _direction == TransformDirection::ApplyTransform;
    }

    void MapQuad(QuadF &quad) const noexcept;
  };
}
