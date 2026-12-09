/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Css/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/Css/Values/Generic/XAndY.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Evaluation.hpp"

namespace krys::web::style
{
  /// @brief Evaluates an `XAndY` against a reference box, in the box's units.
  template <typename T, typename U>
  struct Evaluation<css::SpaceSeparated<T>, krys::Point<U>>
  {
    /// @param zoom The `ZoomNeeded` or `ZoomFactor` that the point's lengths need, if any.
    template <typename... TZoom>
    KRYS_NODISCARD krys::Point<U> operator()(const css::SpaceSeparated<T> &value, krys::Size<U> referenceBox,
                                             TZoom... zoom) noexcept
    {
      return {Evaluate<U>(value->x(), referenceBox.Width(), zoom...),
              Evaluate<U>(value->y(), referenceBox.Height(), zoom...)};
    }
  };

  /// @brief Evaluates a `WidthAndHeight`, which may be `Coalescing`, against a reference box, in the box's
  /// units.
  template <typename T, typename U>
  struct Evaluation<css::SpaceSeparated<T>, krys::Size<U>>
  {
    /// @param zoom The `ZoomNeeded` or `ZoomFactor` that the size's lengths need, if any.
    template <typename... TZoom>
    KRYS_NODISCARD krys::Size<U> operator()(const css::SpaceSeparated<T> &value, krys::Size<U> referenceBox,
                                            TZoom... zoom) noexcept
    {
      return {Evaluate<U>(value->Width(), referenceBox.Width(), zoom...),
              Evaluate<U>(value->Height(), referenceBox.Height(), zoom...)};
    }
  };
}
