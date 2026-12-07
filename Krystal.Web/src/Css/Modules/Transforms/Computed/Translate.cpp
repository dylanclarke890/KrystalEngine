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

#include "Krystal.Web/Css/Modules/Transforms/Computed/Translate.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Transforms/Specified/Translate.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValueMappings.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::css::computed
{
  css::computed::TransformFunctionSizeDependencies
    css::computed::Translate::ComputeSizeDependencies() const noexcept
  {
    if (const auto &protectedValue = _value)
    {
      return protectedValue->ComputeSizeDependencies();
    }
    return {};
  }

  void css::computed::Translate::Apply(TransformationMatrix &transform, const SizeF &size) const noexcept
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
  css::computed::Translate
    CSSValueConversion<css::computed::Translate>::operator()(BuilderState &state,
                                                             const css::Value &value) noexcept
  {
    auto translate = css::SpecifiedFrom<css::specified::Translate>(value);
    if (!translate)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::None {};
    }

    using css::computed::Translate;
    using css::computed::TranslateLengthPercentage;
    using LengthPercentage = css::specified::LengthPercentage<>;
    using Type = css::computed::TransformFunctionType;
    auto translation = [](TranslateLengthPercentage x, TranslateLengthPercentage y, css::computed::Length<> z,
                          Type type) -> Translate
    {
      return css::computed::TransformFunction(
        css::computed::TranslateFunction {krys::move(x), krys::move(y), krys::move(z)}, type);
    };
    auto toStyle = [&](const LengthPercentage &length)
    {
      return TranslateLengthPercentage {ConvertToStyle(length, state)};
    };
    return krys::SwitchOn(
      *translate, [](css::keywords::None keyword) -> Translate { return keyword; },
      [&](const LengthPercentage &x) { return translation(toStyle(x), 0_css_px, 0_css_px, Type::Translate); },
      [&](const css::SpaceSeparatedTuple<LengthPercentage, LengthPercentage> &lengths)
      { return translation(toStyle(get<0>(lengths)), toStyle(get<1>(lengths)), 0_css_px, Type::Translate); },
      [&](
        const css::SpaceSeparatedTuple<LengthPercentage, LengthPercentage, css::specified::Length<>> &lengths)
      {
        return translation(toStyle(get<0>(lengths)), toStyle(get<1>(lengths)),
                           ConvertToStyle(get<2>(lengths), state), Type::Translate3D);
      });
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::Translate>::operator()(css::ValuePool &, const RenderStyle &style,
                                                           const css::computed::Translate &value) noexcept
  {
    using css::specified::Translate;
    return krys::SwitchOn(
      value, [](css::keywords::None keyword) -> Ref<css::Value>
      { return css::TypedValue<Translate>::Create(Translate {keyword}); },
      [&](const css::computed::Translate::Function &function) -> Ref<css::Value>
      {
        const auto &translate = function.Value.Get<css::computed::TranslateFunction>();
        auto toCSS = [&](const css::computed::TranslateLengthPercentage &length)
        {
          return ConvertToCSS(*length.TrySpecified(), style);
        };
        using LengthPercentage = css::specified::LengthPercentage<>;
        if (!translate.Z.IsZero())
        {
          return css::TypedValue<Translate>::Create(
            css::SpaceSeparatedTuple<LengthPercentage, LengthPercentage, css::specified::Length<>> {
              toCSS(translate.X), toCSS(translate.Y), ConvertToCSS(translate.Z, style)});
        }
        if (!translate.Y.IsKnownZero() || translate.Y.IsPercent())
        {
          return css::TypedValue<Translate>::Create(
            css::SpaceSeparatedTuple<LengthPercentage, LengthPercentage> {toCSS(translate.X),
                                                                          toCSS(translate.Y)});
        }
        return css::TypedValue<Translate>::Create(toCSS(translate.X));
      });
  }

  // MARK: - Blending
  css::computed::Translate Blending<css::computed::Translate>::Blend(const css::computed::Translate &from,
                                                                     const css::computed::Translate &to,
                                                                     const BlendingContext &context) noexcept
  {
    if (!from._value && !to._value)
    {
      return css::keywords::None {};
    }

    // A missing translate is the identity, of the other's type.
    const auto identity = [](const css::computed::TransformFunction &other)
    {
      return css::computed::TransformFunction(css::computed::TranslateFunction {0_css_px, 0_css_px, 0_css_px},
                                              other.GetType());
    };
    const auto fromFunction = from._value ? *from._value : identity(*to._value);
    const auto toFunction = to._value ? *to._value : identity(*from._value);

    // Functions of different types blend as the 3D one if either is 3D, else as the 2D one.
    if (fromFunction.GetType() != toFunction.GetType())
    {
      const bool is3D = fromFunction.Is3DOperation() || toFunction.Is3DOperation();
      const auto normalised = [&](const css::computed::TransformFunction &function)
      {
        const auto &translate = function.Get<css::computed::TranslateFunction>();
        return is3D ? css::computed::TransformFunction(translate,
                                                       css::computed::TransformFunctionType::Translate3D)
                    : css::computed::TransformFunction(
                        css::computed::TranslateFunction {translate.X, translate.Y, 0_css_px},
                        css::computed::TransformFunctionType::Translate);
      };
      return Blend(css::computed::Translate {normalised(fromFunction)},
                   css::computed::Translate {normalised(toFunction)}, context);
    }

    return BlendTransformFunctions(&fromFunction, toFunction, context);
  }

  // MARK: - Platform
  Maybe<TransformOperation>
    ToPlatform<css::computed::Translate>::operator()(const css::computed::Translate &value,
                                                     const SizeF &size) noexcept
  {
    if (const auto &function = value._value)
    {
      return function->ToPlatform(size);
    }
    return null;
  }
}
