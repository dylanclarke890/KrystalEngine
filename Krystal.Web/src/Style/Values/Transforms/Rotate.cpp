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

#include "Krystal.Web/Style/Values/Transforms/Rotate.hpp"

#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Builder/BuilderState.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesBlending.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueCreation.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  void Rotate::Apply(TransformationMatrix &transform, const SizeF &size) const noexcept
  {
    if (const auto &protectedValue = _value)
    {
      protectedValue->Apply(transform, size);
    }
  }

  // MARK: - Conversion

  Rotate CSSValueConversion<Rotate>::operator()(BuilderState &state, const css::Value &value) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#propdef-rotate
    // none | <angle> | [ x | y | z | <number>{3} ] && <angle>

    if (const auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      krys_debug_assert(primitiveValue->ValueId() == css::ValueId::None);
      return css::keywords::None {};
    }

    auto list = RequiredListDowncast<css::ValueList, css::PrimitiveValue>(state, value);
    if (!list)
    {
      return css::keywords::None {};
    }

    // Only an angle was specified.
    if (list->size() == 1)
    {
      return TransformFunction(RotateFunction {0, 0, 1, ConvertCSSValueToStyle<Angle<>>(state, (*list)[0])},
                               TransformFunctionType::Rotate);
    }

    // An axis identifier and angle were specified.
    if (list->size() == 2)
    {
      auto axis = (*list)[0].ValueId();
      auto angle = ConvertCSSValueToStyle<Angle<>>(state, (*list)[1]);

      switch (axis)
      {
        case css::ValueId::X:
          return TransformFunction(RotateFunction {1_css_number, 0_css_number, 0_css_number, angle},
                                   TransformFunctionType::RotateX);
        case css::ValueId::Y:
          return TransformFunction(RotateFunction {0_css_number, 1_css_number, 0_css_number, angle},
                                   TransformFunctionType::RotateY);
        case css::ValueId::Z:
          return TransformFunction(RotateFunction {0_css_number, 0_css_number, 1_css_number, angle},
                                   TransformFunctionType::RotateZ);
        default: break;
      }
      krys_debug_assert_msg(false, "Unreachable");
      return TransformFunction(RotateFunction {0, 0, 1, angle}, TransformFunctionType::Rotate);
    }

    krys_debug_assert(list->size() == 4);

    // An axis vector and angle were specified.
    auto x = ConvertCSSValueToStyle<Number<>>(state, (*list)[0]);
    auto y = ConvertCSSValueToStyle<Number<>>(state, (*list)[1]);
    auto z = ConvertCSSValueToStyle<Number<>>(state, (*list)[2]);
    auto angle = ConvertCSSValueToStyle<Angle<>>(state, (*list)[3]);

    return TransformFunction(RotateFunction {x, y, z, angle}, TransformFunctionType::Rotate3D);
  }

  // MARK: - Blending

  Rotate Blending<Rotate>::Blend(const Rotate &from, const Rotate &to,
                                 const BlendingContext &context) noexcept
  {
    if (!from._value && !to._value)
    {
      return css::keywords::None {};
    }

    // A missing rotate is the identity, of the other's type.
    const auto identity = [](const TransformFunction &other)
    {
      return TransformFunction(RotateFunction {0, 0, 1, 0_css_deg}, other.GetType());
    };
    const auto fromFunction = from._value ? *from._value : identity(*to._value);
    const auto toFunction = to._value ? *to._value : identity(*from._value);

    // Functions of different types blend as the 3D one if either is 3D, else as the 2D one.
    if (fromFunction.GetType() != toFunction.GetType())
    {
      const bool is3D = fromFunction.Is3DOperation() || toFunction.Is3DOperation();
      const auto normalised = [&](const TransformFunction &function)
      {
        const auto &rotate = function.Get<RotateFunction>();
        return is3D
                 ? TransformFunction(rotate, TransformFunctionType::Rotate3D)
                 : TransformFunction(RotateFunction {0, 0, 1, rotate.Angle}, TransformFunctionType::Rotate);
      };
      return Blend(Rotate {normalised(fromFunction)}, Rotate {normalised(toFunction)}, context);
    }

    return BlendTransformFunctions(&fromFunction, toFunction, context);
  }

  // MARK: - Platform

  Maybe<TransformOperation> ToPlatform<Rotate>::operator()(const Rotate &value, const SizeF &size) noexcept
  {
    if (const auto &function = value._value)
    {
      return function->ToPlatform(size);
    }
    return null;
  }
}
