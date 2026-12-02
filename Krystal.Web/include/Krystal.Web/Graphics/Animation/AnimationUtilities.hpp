/*
 * Copyright (C) 2011-2019 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/CompositeOperation.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Web/Graphics/Animation/IterationCompositeOperation.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include <cmath>

namespace krys::web
{
  /// @brief The progress and composite operations used to blend two values.
  struct BlendingContext
  {
    double Progress {0};
    bool IsDiscrete {false};
    krys::CompositeOperation CompositeOperation {krys::CompositeOperation::Replace};
    web::IterationCompositeOperation IterationCompositeOperation {web::IterationCompositeOperation::Replace};
    double CurrentIteration {0};
    Colour FromCurrentColor {};
    Colour ToCurrentColor {};

    BlendingContext(double progress = 0, bool isDiscrete = false,
                    krys::CompositeOperation compositeOperation = krys::CompositeOperation::Replace,
                    web::IterationCompositeOperation iterationCompositeOperation =
                      web::IterationCompositeOperation::Replace,
                    double currentIteration = 0, Colour fromCurrentColor = {},
                    Colour toCurrentColor = {}) noexcept
        : Progress(progress), IsDiscrete(isDiscrete), CompositeOperation(compositeOperation),
          IterationCompositeOperation(iterationCompositeOperation), CurrentIteration(currentIteration),
          FromCurrentColor(krys::move(fromCurrentColor)), ToCurrentColor(krys::move(toCurrentColor))
    {
    }

    KRYS_NODISCARD bool IsReplace() const noexcept
    {
      return CompositeOperation == krys::CompositeOperation::Replace
             && IterationCompositeOperation == web::IterationCompositeOperation::Replace;
    }

    void NormalizeProgress() noexcept
    {
      // https://drafts.csswg.org/web-animations-1/#discrete
      // The property's values cannot be meaningfully combined, thus it is not additive and
      // interpolation swaps from Va to Vb at 50% (p=0.5).
      if (IsDiscrete)
      {
        Progress = Progress < 0.5 ? 0 : 1;
        CompositeOperation = krys::CompositeOperation::Replace;
      }
    }
  };

  KRYS_NODISCARD inline int32 Blend(int32 from, int32 to, const BlendingContext &context) noexcept
  {
    if (context.IterationCompositeOperation == IterationCompositeOperation::Accumulate
        && context.CurrentIteration)
    {
      auto iterationIncrement = static_cast<int32>(context.CurrentIteration * static_cast<double>(to));
      from += iterationIncrement;
      to += iterationIncrement;
    }

    if (context.CompositeOperation == CompositeOperation::Replace)
    {
      return static_cast<int32>(
        RoundTowardsPositiveInfinity(from + (static_cast<double>(to) - from) * context.Progress));
    }

    return static_cast<int32>(
      RoundTowardsPositiveInfinity(static_cast<double>(from) + static_cast<double>(from)
                                   + static_cast<double>(to - from) * context.Progress));
  }

  KRYS_NODISCARD inline uint32 Blend(uint32 from, uint32 to, const BlendingContext &context) noexcept
  {
    if (context.IterationCompositeOperation == IterationCompositeOperation::Accumulate
        && context.CurrentIteration)
    {
      auto iterationIncrement = static_cast<uint32>(context.CurrentIteration * static_cast<double>(to));
      from += iterationIncrement;
      to += iterationIncrement;
    }

    if (context.CompositeOperation == CompositeOperation::Replace)
    {
      return static_cast<uint32>(std::lround(from + (static_cast<double>(to) - from) * context.Progress));
    }

    return static_cast<uint32>(
      std::lround(from + from + (static_cast<double>(to) - from) * context.Progress));
  }

  KRYS_NODISCARD inline double Blend(double from, double to, const BlendingContext &context) noexcept
  {
    if (context.IterationCompositeOperation == IterationCompositeOperation::Accumulate
        && context.CurrentIteration)
    {
      auto iterationIncrement = context.CurrentIteration * to;
      from += iterationIncrement;
      to += iterationIncrement;
    }

    if (context.CompositeOperation == CompositeOperation::Replace)
    {
      return from + (to - from) * context.Progress;
    }

    return from + from + (to - from) * context.Progress;
  }

  KRYS_NODISCARD inline float Blend(float from, float to, const BlendingContext &context) noexcept
  {
    if (context.IterationCompositeOperation == IterationCompositeOperation::Accumulate
        && context.CurrentIteration)
    {
      auto iterationIncrement = static_cast<float>(context.CurrentIteration * to);
      from += iterationIncrement;
      to += iterationIncrement;
    }

    if (context.CompositeOperation == CompositeOperation::Replace)
    {
      return static_cast<float>(from + (to - from) * context.Progress);
    }

    return static_cast<float>(from + from + (to - from) * context.Progress);
  }

  KRYS_NODISCARD inline LayoutUnit Blend(LayoutUnit from, LayoutUnit to,
                                         const BlendingContext &context) noexcept
  {
    return LayoutUnit(Blend(from.ToFloat(), to.ToFloat(), context));
  }

  KRYS_NODISCARD inline PointI Blend(const PointI &from, const PointI &to,
                                     const BlendingContext &context) noexcept
  {
    return PointI(Blend(from.X(), to.X(), context), Blend(from.Y(), to.Y(), context));
  }

  KRYS_NODISCARD inline PointF Blend(const PointF &from, const PointF &to,
                                     const BlendingContext &context) noexcept
  {
    return PointF(Blend(from.X(), to.X(), context), Blend(from.Y(), to.Y(), context));
  }

  KRYS_NODISCARD inline LayoutPoint Blend(const LayoutPoint &from, const LayoutPoint &to,
                                          const BlendingContext &context) noexcept
  {
    return LayoutPoint(Blend(from.X(), to.X(), context), Blend(from.Y(), to.Y(), context));
  }

  /// @brief Blends colours for animation: legacy sRGB colours in premultiplied sRGB, others in OKLab, as CSS
  /// Color 4 interpolates them; @p context's composite operation adds them instead.
  KRYS_NODISCARD Colour Blend(const Colour &from, const Colour &to, const BlendingContext &context) noexcept;

  /// @brief Blends colours' 8-bit sRGB components for animation, without premultiplying.
  KRYS_NODISCARD Colour BlendWithoutPremultiply(const Colour &from, const Colour &to,
                                                const BlendingContext &context) noexcept;
}
