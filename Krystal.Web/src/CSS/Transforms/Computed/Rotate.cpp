/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/CSS/Transforms/Computed/Rotate.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Rotate.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"

namespace krys::web::css::computed
{
  void computed::Rotate::Apply(TransformationMatrix &transform, const SizeF &size) const noexcept
  {
    if (const auto &protectedValue = _value)
    {
      protectedValue->Apply(transform, size, ZoomFactor {1.0f, 1.0f});
    }
  }
}

namespace krys::web::css
{
  using namespace literals;

  Maybe<TransformOperation> ToPlatform<computed::Rotate>::operator()(const computed::Rotate &value,
                                                                     const SizeF &size) noexcept
  {
    if (const auto &function = value._value)
    {
      return function->ToPlatform(size, ZoomFactor {1.0f, 1.0f});
    }
    return null;
  }
}

namespace krys::web::css::traits
{
  computed::Rotate ToComputed<computed::Rotate>::operator()(const specified::Rotate &value,
                                                            const ComputationContext &context) noexcept
  {
    using computed::Rotate;
    using Type = computed::TransformFunctionType;
    auto rotation = [&](computed::Number<> x, computed::Number<> y, computed::Number<> z,
                        const specified::Angle<> &angle, Type type) -> Rotate
    {
      return computed::TransformFunction(computed::RotateFunction {x, y, z, css::ToComputed(angle, context)},
                                         type);
    };
    return krys::SwitchOn(
      value, [](keywords::None keyword) -> Rotate { return keyword; },
      [&](const specified::Angle<> &angle) -> Rotate
      { return rotation(0_css_number, 0_css_number, 1_css_number, angle, Type::Rotate); },
      [&](const SpaceSeparated<AggregateTuple<keywords::X, specified::Angle<>>> &x) -> Rotate
      { return rotation(1_css_number, 0_css_number, 0_css_number, GetPart<1>(x), Type::RotateX); },
      [&](const SpaceSeparated<AggregateTuple<keywords::Y, specified::Angle<>>> &y) -> Rotate
      { return rotation(0_css_number, 1_css_number, 0_css_number, GetPart<1>(y), Type::RotateY); },
      [&](const auto &vector) -> Rotate
      {
        return rotation(css::ToComputed(GetPart<0>(vector), context),
                        css::ToComputed(GetPart<1>(vector), context),
                        css::ToComputed(GetPart<2>(vector), context), GetPart<3>(vector), Type::Rotate3D);
      });
  }

  computed::Rotate Blend<computed::Rotate>::operator()(const computed::Rotate &from,
                                                       const computed::Rotate &to,
                                                       const BlendingContext &context) noexcept
  {
    if (!from._value && !to._value)
    {
      return keywords::None {};
    }

    // A missing rotate is the identity, of the other's type.
    const auto identity = [](const computed::TransformFunction &other)
    {
      return computed::TransformFunction(computed::RotateFunction {0, 0, 1, 0_css_deg}, other.GetType());
    };
    const auto fromFunction = from._value ? *from._value : identity(*to._value);
    const auto toFunction = to._value ? *to._value : identity(*from._value);

    // Functions of different types blend as the 3D one if either is 3D, else as the 2D one.
    if (fromFunction.GetType() != toFunction.GetType())
    {
      const bool is3D = fromFunction.Is3DOperation() || toFunction.Is3DOperation();
      const auto normalised = [&](const computed::TransformFunction &function)
      {
        const auto &rotate = function.Get<computed::RotateFunction>();
        return is3D ? computed::TransformFunction(rotate, computed::TransformFunctionType::Rotate3D)
                    : computed::TransformFunction(computed::RotateFunction {0, 0, 1, rotate.Angle},
                                                  computed::TransformFunctionType::Rotate);
      };
      return css::Blend(computed::Rotate {normalised(fromFunction)},
                        computed::Rotate {normalised(toFunction)}, context);
    }

    return css::BlendTransformFunctions(&fromFunction, toFunction, context);
  }
}
