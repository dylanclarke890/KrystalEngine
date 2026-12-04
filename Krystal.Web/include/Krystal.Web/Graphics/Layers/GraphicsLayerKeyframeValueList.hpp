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

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Maths/TimingFunction.hpp"
#include "Krystal.Paint/FilterFunction.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayerClient.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformOperations.hpp"

namespace krys::web
{
  /// @brief A keyframe of an animation the compositor runs: the animated property's value at a point in
  /// the animation.
  struct GraphicsLayerKeyframe
  {
    /// @brief An opacity, a transform (for `transform`, `rotate`, `scale` and `translate`) or a filter list.
    using ValueType = Variant<float, TransformOperations, List<krys::FilterFunction>>;

    /// @brief Where the keyframe is in an iteration, from 0 to 1.
    double KeyTime;
    ValueType Value;
    /// @brief The timing function from this keyframe to the next, if the keyframe has its own.
    Maybe<krys::TimingFunction> Easing {};

    template <typename T>
    KRYS_NODISCARD const T &Get() const noexcept KRYS_LIFETIME_BOUND
    {
      const auto *value = std::get_if<T>(&Value);
      krys_assert(value);
      return *value;
    }
  };

  /// @brief An animated property's keyframes, in order. The property decides the type of their values.
  class GraphicsLayerKeyframeValueList
  {
  private:
    List<GraphicsLayerKeyframe> _keyframes;
    AnimatedProperty _property;

  public:
    explicit GraphicsLayerKeyframeValueList(AnimatedProperty property) noexcept : _property(property)
    {
    }

    KRYS_NODISCARD AnimatedProperty Property() const noexcept
    {
      return _property;
    }

    KRYS_NODISCARD size_t Size() const noexcept
    {
      return _keyframes.size();
    }

    KRYS_NODISCARD const GraphicsLayerKeyframe &At(size_t i) const noexcept KRYS_LIFETIME_BOUND
    {
      return _keyframes.at(i);
    }

    /// @brief Adds @p keyframe after those at or before its key time.
    void Insert(GraphicsLayerKeyframe keyframe) noexcept;
  };
}
