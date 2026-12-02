/*
 * Copyright (C) 2006-2024 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Alp Toker <alp@atoker.com>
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

#include "Krystal.Web/Html/Canvas/CanvasGradient.hpp"
#include "Krystal.Web/Graphics/Gradient.hpp"
#include "Krystal.Web/Html/Canvas/CanvasStyle.hpp"
#include <cmath>

namespace krys::web::html
{
  namespace
  {
    /// @brief A canvas gradient: no stops yet, its colours interpolated in sRGB with straight alpha.
    KRYS_NODISCARD Ref<Gradient>
      CreateCanvasGradient(Variant<LinearGradient, RadialGradient, ConicGradient> shape) noexcept
    {
      return Gradient::Create(
        {.Shape = shape,
         .Stops = {},
         .Spread = GradientSpreadMethod::Pad,
         .Interpolation = {.ColourSpace = ColourInterpolationMethod::SRGB {},
                           .AlphaPremultiplication = AlphaPremultiplication::Unpremultiplied}});
    }
  }

  CanvasGradient::CanvasGradient(const PointF &p0, const PointF &p1) noexcept
      : _gradient(CreateCanvasGradient(LinearGradient {p0, p1}))
  {
  }

  CanvasGradient::CanvasGradient(const PointF &p0, float r0, const PointF &p1, float r1) noexcept
      : _gradient(CreateCanvasGradient(RadialGradient {
          .Point0 = p0, .Point1 = p1, .StartRadius = r0, .EndRadius = r1, .AspectRatio = 1.f}))
  {
  }

  CanvasGradient::CanvasGradient(const PointF &centerPoint, float angleInRadians) noexcept
      : _gradient(CreateCanvasGradient(ConicGradient {centerPoint, angleInRadians}))
  {
  }

  Ref<CanvasGradient> CanvasGradient::Create(const PointF &p0, const PointF &p1) noexcept
  {
    return AdoptRef(*new CanvasGradient(p0, p1));
  }

  Ref<CanvasGradient> CanvasGradient::Create(const PointF &p0, float r0, const PointF &p1, float r1) noexcept
  {
    return AdoptRef(*new CanvasGradient(p0, r0, p1, r1));
  }

  Ref<CanvasGradient> CanvasGradient::Create(const PointF &centerPoint, float angleInRadians) noexcept
  {
    return AdoptRef(*new CanvasGradient(centerPoint, angleInRadians));
  }

  CanvasGradient::~CanvasGradient() noexcept = default;

#pragma region CanvasGradient

  // https://html.spec.whatwg.org/multipage/canvas.html#dom-canvasgradient-addcolorstop
  ExceptionOr<void> CanvasGradient::AddColorStop(double value, DOMStringView colorString) noexcept
  {
    // (The offset is a double, so a non-finite one is a TypeError.)
    if (!std::isfinite(value))
    {
      return Exception {ExceptionCode::TypeError};
    }

    // 1. If the offset is less than 0 or greater than 1, then throw an "IndexSizeError" DOMException.
    if (value < 0 || value > 1)
    {
      return Exception {ExceptionCode::IndexSizeError};
    }

    // 2. Let parsed color be the result of parsing color.
    // 3. If parsed color is failure, throw a "SyntaxError" DOMException.
    auto color = ParseColor(colorString);
    if (!color.IsValid())
    {
      return Exception {ExceptionCode::SyntaxError};
    }

    // 4. Place a new stop on the gradient, at offset offset relative to the whole gradient, and whose color
    //    is parsed color.
    _gradient->AddColorStop(ToGradientStop(static_cast<float>(value), color));
    return {};
  }

#pragma endregion
}
