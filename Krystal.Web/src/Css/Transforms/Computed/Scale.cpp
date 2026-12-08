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

#include "Krystal.Web/Css/Transforms/Computed/Scale.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include <tuple>

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Scale.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"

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

namespace krys::web::css
{
  computed::Scale traits::ToComputed<computed::Scale>::operator()(const specified::Scale &value,
                                                                  const style::BuilderState &state) noexcept
  {
    using computed::Scale;
    using specified::ScaleFactor;
    auto scaling = [&](const ScaleFactor &x, const ScaleFactor &y, const ScaleFactor *z) -> Scale
    {
      using Factor = computed::NumberOrPercentageResolvedToNumber<>;
      return computed::TransformFunction(
        computed::ScaleFunction {css::ToComputed(x, state), css::ToComputed(y, state),
                                 z ? css::ToComputed(*z, state) : Factor {1_css_number}},
        computed::TransformFunctionType::Scale);
    };
    return krys::SwitchOn(
      value, [](keywords::None keyword) -> Scale { return keyword; },
      [&](const ScaleFactor &factor) { return scaling(factor, factor, nullptr); },
      [&](const SpaceSeparated<std::tuple<ScaleFactor, ScaleFactor>> &factors)
      { return scaling(get<0>(factors), get<1>(factors), nullptr); },
      [&](const SpaceSeparated<std::tuple<ScaleFactor, ScaleFactor, ScaleFactor>> &factors)
      { return scaling(get<0>(factors), get<1>(factors), &get<2>(factors)); });
  }

  computed::Scale traits::Blend<computed::Scale>::operator()(const computed::Scale &from,
                                                             const computed::Scale &to,
                                                             const BlendingContext &context) noexcept
  {
    if (!from._value && !to._value)
    {
      return keywords::None {};
    }

    // A missing scale is the identity, of the other's type.
    const auto identity = [](const computed::TransformFunction &other)
    {
      return computed::TransformFunction(computed::ScaleFunction {}, other.GetType());
    };
    const auto fromFunction = from._value ? *from._value : identity(*to._value);
    const auto toFunction = to._value ? *to._value : identity(*from._value);

    // Functions of different types blend as the 3D one if either is 3D, else as the 2D one.
    if (fromFunction.GetType() != toFunction.GetType())
    {
      const bool is3D = fromFunction.Is3DOperation() || toFunction.Is3DOperation();
      const auto normalised = [&](const computed::TransformFunction &function)
      {
        const auto &scale = function.Get<computed::ScaleFunction>();
        return is3D ? computed::TransformFunction(scale, computed::TransformFunctionType::Scale3D)
                    : computed::TransformFunction(computed::ScaleFunction {scale.X, scale.Y, 1_css_number},
                                                  computed::TransformFunctionType::Scale);
      };
      return css::Blend(computed::Scale {normalised(fromFunction)}, computed::Scale {normalised(toFunction)},
                        context);
    }

    return style::BlendTransformFunctions(&fromFunction, toFunction, context);
  }
}
