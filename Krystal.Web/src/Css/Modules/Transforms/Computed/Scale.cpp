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

#include "Krystal.Web/Css/Modules/Transforms/Computed/Scale.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::css::computed
{
  void css::computed::Scale::Apply(TransformationMatrix &transform, const SizeF &size) const noexcept
  {
    if (const auto &protectedValue = _value)
    {
      protectedValue->Apply(transform, size);
    }
  }
}

namespace krys::web::style
{
  using namespace css::literals;

  // MARK: - Conversion
  css::computed::Scale CSSValueConversion<css::computed::Scale>::operator()(BuilderState &state,
                                                                            const css::Value &value) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#propdef-scale
    // none | [ <number> | <percentage> ]{1,3}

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

    auto sx = ConvertCSSValueToStyle<css::computed::NumberOrPercentageResolvedToNumber<>>(state, (*list)[0]);
    auto sy =
      list->size() > 1
        ? ConvertCSSValueToStyle<css::computed::NumberOrPercentageResolvedToNumber<>>(state, (*list)[1])
        : sx;
    auto sz =
      list->size() > 2
        ? ConvertCSSValueToStyle<css::computed::NumberOrPercentageResolvedToNumber<>>(state, (*list)[2])
        : css::computed::NumberOrPercentageResolvedToNumber<> {1_css_number};

    return css::computed::TransformFunction(css::computed::ScaleFunction {sx, sy, sz},
                                            css::computed::TransformFunctionType::Scale);
  }

  // MARK: - Blending
  css::computed::Scale Blending<css::computed::Scale>::Blend(const css::computed::Scale &from,
                                                             const css::computed::Scale &to,
                                                             const BlendingContext &context) noexcept
  {
    if (!from._value && !to._value)
    {
      return css::keywords::None {};
    }

    // A missing scale is the identity, of the other's type.
    const auto identity = [](const css::computed::TransformFunction &other)
    {
      return css::computed::TransformFunction(css::computed::ScaleFunction {}, other.GetType());
    };
    const auto fromFunction = from._value ? *from._value : identity(*to._value);
    const auto toFunction = to._value ? *to._value : identity(*from._value);

    // Functions of different types blend as the 3D one if either is 3D, else as the 2D one.
    if (fromFunction.GetType() != toFunction.GetType())
    {
      const bool is3D = fromFunction.Is3DOperation() || toFunction.Is3DOperation();
      const auto normalised = [&](const css::computed::TransformFunction &function)
      {
        const auto &scale = function.Get<css::computed::ScaleFunction>();
        return is3D ? css::computed::TransformFunction(scale, css::computed::TransformFunctionType::Scale3D)
                    : css::computed::TransformFunction(
                        css::computed::ScaleFunction {scale.X, scale.Y, 1_css_number},
                        css::computed::TransformFunctionType::Scale);
      };
      return Blend(css::computed::Scale {normalised(fromFunction)},
                   css::computed::Scale {normalised(toFunction)}, context);
    }

    return BlendTransformFunctions(&fromFunction, toFunction, context);
  }

  // MARK: - Platform
  Maybe<TransformOperation> ToPlatform<css::computed::Scale>::operator()(const css::computed::Scale &value,
                                                                         const SizeF &size) noexcept
  {
    if (const auto &function = value._value)
    {
      return function->ToPlatform(size);
    }
    return null;
  }
}
