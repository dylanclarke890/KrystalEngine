/*
 * Copyright (C) 2009-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Move.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerAnimationValue.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformOperations.hpp"

namespace krys::web
{
  /// @brief Used to store one transform value in a keyframe list.
  class GraphicsLayerTransformAnimationValue : public GraphicsLayerAnimationValue
  {
  private:
    TransformOperations _value;

  public:
    GraphicsLayerTransformAnimationValue(double keyTime, TransformOperations value,
                                         const TimingFunction *timingFunction = nullptr) noexcept
        : GraphicsLayerAnimationValue(keyTime, timingFunction), _value(krys::move(value))
    {
    }

    GraphicsLayerTransformAnimationValue(double keyTime, Maybe<TransformOperation> value,
                                         const TimingFunction *timingFunction = nullptr) noexcept
        : GraphicsLayerAnimationValue(keyTime, timingFunction),
          _value(value ? TransformOperations {krys::move(*value)} : TransformOperations {})
    {
    }

    explicit GraphicsLayerTransformAnimationValue(const GraphicsLayerTransformAnimationValue &other) noexcept
        : GraphicsLayerAnimationValue(other), _value(other._value)
    {
    }

    GraphicsLayerTransformAnimationValue(GraphicsLayerTransformAnimationValue &&) noexcept = default;

    KRYS_NODISCARD UniquePtr<GraphicsLayerAnimationValue> Clone() const noexcept override
    {
      return CreateUnique<GraphicsLayerTransformAnimationValue>(*this);
    }

    KRYS_NODISCARD const TransformOperations &Value() const noexcept
    {
      return _value;
    }
  };
}
