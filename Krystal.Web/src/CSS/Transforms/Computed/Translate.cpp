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

#include "Krystal.Web/CSS/Transforms/Computed/Translate.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Translate.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"

namespace krys::web::css::computed
{
  computed::TransformFunctionSizeDependencies computed::Translate::ComputeSizeDependencies() const noexcept
  {
    if (const auto &protectedValue = _value)
    {
      return protectedValue->ComputeSizeDependencies();
    }
    return {};
  }

  void computed::Translate::Apply(TransformationMatrix &transform, const SizeF &size,
                                  ZoomFactor zoom) const noexcept
  {
    if (const auto &protectedValue = _value)
    {
      protectedValue->Apply(transform, size, zoom);
    }
  }
}

namespace krys::web::css
{
  using namespace literals;

  Maybe<TransformOperation> ToPlatform<computed::Translate>::operator()(const computed::Translate &value,
                                                                        const SizeF &size,
                                                                        ZoomFactor zoom) noexcept
  {
    if (const auto &function = value._value)
    {
      return function->ToPlatform(size, zoom);
    }
    return null;
  }
}

namespace krys::web::css::traits
{
  computed::Translate ToComputed<computed::Translate>::operator()(const specified::Translate &value,
                                                                  const ComputationContext &context) noexcept
  {
    using computed::Translate;
    using computed::TranslateLengthPercentage;
    using LengthPercentage = specified::LengthPercentage<>;
    using Type = computed::TransformFunctionType;
    auto translation = [](TranslateLengthPercentage x, TranslateLengthPercentage y, computed::Length<> z,
                          Type type) -> Translate
    {
      return computed::TransformFunction(
        computed::TranslateFunction {krys::move(x), krys::move(y), krys::move(z)}, type);
    };
    auto toComputed = [&](const LengthPercentage &length)
    {
      return TranslateLengthPercentage {css::ToComputed(length, context)};
    };
    return krys::SwitchOn(
      value, [](keywords::None keyword) -> Translate { return keyword; }, [&](const LengthPercentage &x)
      { return translation(toComputed(x), 0_css_px, 0_css_px, Type::Translate); },
      [&](const SpaceSeparated<AggregateTuple<LengthPercentage, LengthPercentage>> &lengths)
      {
        return translation(toComputed(GetPart<0>(lengths)), toComputed(GetPart<1>(lengths)), 0_css_px,
                           Type::Translate);
      },
      [&](const SpaceSeparated<AggregateTuple<LengthPercentage, LengthPercentage, specified::Length<>>>
            &lengths)
      {
        return translation(toComputed(GetPart<0>(lengths)), toComputed(GetPart<1>(lengths)),
                           css::ToComputed(GetPart<2>(lengths), context), Type::Translate3D);
      });
  }

  computed::Translate Blend<computed::Translate>::operator()(const computed::Translate &from,
                                                             const computed::Translate &to,
                                                             const BlendingContext &context) noexcept
  {
    if (!from._value && !to._value)
    {
      return keywords::None {};
    }

    // A missing translate is the identity, of the other's type.
    const auto identity = [](const computed::TransformFunction &other)
    {
      return computed::TransformFunction(computed::TranslateFunction {0_css_px, 0_css_px, 0_css_px},
                                         other.GetType());
    };
    const auto fromFunction = from._value ? *from._value : identity(*to._value);
    const auto toFunction = to._value ? *to._value : identity(*from._value);

    // Functions of different types blend as the 3D one if either is 3D, else as the 2D one.
    if (fromFunction.GetType() != toFunction.GetType())
    {
      const bool is3D = fromFunction.Is3DOperation() || toFunction.Is3DOperation();
      const auto normalised = [&](const computed::TransformFunction &function)
      {
        const auto &translate = function.Get<computed::TranslateFunction>();
        return is3D ? computed::TransformFunction(translate, computed::TransformFunctionType::Translate3D)
                    : computed::TransformFunction(
                        computed::TranslateFunction {translate.X, translate.Y, 0_css_px},
                        computed::TransformFunctionType::Translate);
      };
      return css::Blend(computed::Translate {normalised(fromFunction)},
                        computed::Translate {normalised(toFunction)}, context);
    }

    return css::BlendTransformFunctions(&fromFunction, toFunction, context);
  }
}
