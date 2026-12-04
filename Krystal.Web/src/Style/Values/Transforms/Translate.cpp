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

#include "Krystal.Web/Style/Values/Transforms/Translate.hpp"

#include "Krystal.Web/Css/Values/PrimitiveValueMappings.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Builder/BuilderState.hpp"
#include "Krystal.Web/Style/Values/Primitives/LengthWrapperBlending.hpp"
#include "Krystal.Web/Style/Values/Primitives/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesBlending.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueCreation.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  TransformFunctionSizeDependencies Translate::ComputeSizeDependencies() const noexcept
  {
    if (const auto &protectedValue = _value)
    {
      return protectedValue->ComputeSizeDependencies();
    }
    return {};
  }

  void Translate::Apply(TransformationMatrix &transform, const SizeF &size) const noexcept
  {
    if (const auto &protectedValue = _value)
    {
      protectedValue->Apply(transform, size);
    }
  }

  // MARK: - Conversion

  Translate CSSValueConversion<Translate>::operator()(BuilderState &state, const css::Value &value) noexcept
  {
    // https://drafts.csswg.org/css-transforms-2/#propdef-translate
    // none | <length-percentage> [ <length-percentage> <length>? ]?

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

    auto type = list->size() > 2 ? TransformFunctionType::Translate3D : TransformFunctionType::Translate;
    auto tx = ConvertCSSValueToStyle<TranslateLengthPercentage>(state, (*list)[0]);
    auto ty = list->size() > 1 ? ConvertCSSValueToStyle<TranslateLengthPercentage>(state, (*list)[1])
                               : TranslateLengthPercentage {0_css_px};
    auto tz = list->size() > 2 ? ConvertCSSValueToStyle<style::Length<>>(state, (*list)[2])
                               : style::Length<> {0_css_px};

    return TransformFunction(TranslateFunction {krys::move(tx), krys::move(ty), krys::move(tz)}, type);
  }

  // MARK: - Blending

  Translate Blending<Translate>::Blend(const Translate &from, const Translate &to,
                                       const BlendingContext &context) noexcept
  {
    if (!from._value && !to._value)
    {
      return css::keywords::None {};
    }

    // A missing translate is the identity, of the other's type.
    const auto identity = [](const TransformFunction &other)
    {
      return TransformFunction(TranslateFunction {0_css_px, 0_css_px, 0_css_px}, other.GetType());
    };
    const auto fromFunction = from._value ? *from._value : identity(*to._value);
    const auto toFunction = to._value ? *to._value : identity(*from._value);

    // Functions of different types blend as the 3D one if either is 3D, else as the 2D one.
    if (fromFunction.GetType() != toFunction.GetType())
    {
      const bool is3D = fromFunction.Is3DOperation() || toFunction.Is3DOperation();
      const auto normalised = [&](const TransformFunction &function)
      {
        const auto &translate = function.Get<TranslateFunction>();
        return is3D ? TransformFunction(translate, TransformFunctionType::Translate3D)
                    : TransformFunction(TranslateFunction {translate.X, translate.Y, 0_css_px},
                                        TransformFunctionType::Translate);
      };
      return Blend(Translate {normalised(fromFunction)}, Translate {normalised(toFunction)}, context);
    }

    return BlendTransformFunctions(&fromFunction, toFunction, context);
  }

  // MARK: - Platform

  Maybe<TransformOperation> ToPlatform<Translate>::operator()(const Translate &value,
                                                              const SizeF &size) noexcept
  {
    if (const auto &function = value._value)
    {
      return function->ToPlatform(size);
    }
    return null;
  }
}
