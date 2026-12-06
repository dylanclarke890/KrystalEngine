/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Modules/Easing/Computed/EasingFunction.hpp"

#include "Krystal.Core/Strings/NumberFormatting.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Easing/Computed/CubicBezierEasingFunction.hpp"
#include "Krystal.Web/Css/Modules/Easing/Computed/LinearEasingFunction.hpp"
#include "Krystal.Web/Css/Modules/Easing/Computed/SpringEasingFunction.hpp"
#include "Krystal.Web/Css/Modules/Easing/Computed/StepsEasingFunction.hpp"
#include "Krystal.Web/Css/Modules/Easing/Specified/EasingFunction.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/EasingFunctionValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"

namespace krys::web::css::computed
{
  EasingFunction EasingFunction::FromKeyword(CubicBezierKeyword keyword) noexcept
  {
    switch (keyword)
    {
      case CubicBezierKeyword::Ease:      return {CubicBezierTimingFunction::Ease(), keyword};
      case CubicBezierKeyword::EaseIn:    return {CubicBezierTimingFunction::EaseIn(), keyword};
      case CubicBezierKeyword::EaseOut:   return {CubicBezierTimingFunction::EaseOut(), keyword};
      case CubicBezierKeyword::EaseInOut: return {CubicBezierTimingFunction::EaseInOut(), keyword};
    }
    krys_unreachable();
  }
}

namespace krys::web::style
{
  KRYS_NODISCARD static css::specified::EasingFunction
    ToCSSEasingFunction(const css::computed::EasingFunction &function, const RenderStyle &style) noexcept
  {
    if (function.Keyword)
    {
      switch (*function.Keyword)
      {
        case css::computed::CubicBezierKeyword::Ease:      return {css::keywords::Ease {}};
        case css::computed::CubicBezierKeyword::EaseIn:    return {css::keywords::EaseIn {}};
        case css::computed::CubicBezierKeyword::EaseOut:   return {css::keywords::EaseOut {}};
        case css::computed::CubicBezierKeyword::EaseInOut: return {css::keywords::EaseInOut {}};
      }
    }

    return krys::SwitchOn(
      function.Value.Function(),
      [&](const LinearTimingFunction &linear) -> css::specified::EasingFunction
      {
        if (linear.Points.empty())
        {
          return {css::keywords::Linear {}};
        }
        return {ToCSSLinearEasingFunction(linear, style)};
      },
      [&](const CubicBezierTimingFunction &cubicBezier) -> css::specified::EasingFunction
      { return {ToCSSCubicBezierEasingFunction(cubicBezier, style)}; },
      [&](const StepsTimingFunction &steps) -> css::specified::EasingFunction
      { return {ToCSSStepsEasingFunction(steps, style)}; },
      [&](const SpringTimingFunction &spring) -> css::specified::EasingFunction
      { return {ToCSSSpringEasingFunction(spring, style)}; });
  }

  /// @brief The easing @p function gives, its numbers resolved by @p resolve, which takes the function of
  /// each kind and gives its timing function.
  template <typename Resolve>
  KRYS_NODISCARD static css::computed::EasingFunction
    EasingFunctionFor(const css::specified::EasingFunction &function, Resolve resolve) noexcept
  {
    return krys::SwitchOn(
      function.Value, [](const css::keywords::Linear &) -> css::computed::EasingFunction
      { return {TimingFunction {}}; }, [](const css::keywords::Ease &)
      { return css::computed::EasingFunction::FromKeyword(css::computed::CubicBezierKeyword::Ease); },
      [](const css::keywords::EaseIn &)
      { return css::computed::EasingFunction::FromKeyword(css::computed::CubicBezierKeyword::EaseIn); },
      [](const css::keywords::EaseOut &)
      { return css::computed::EasingFunction::FromKeyword(css::computed::CubicBezierKeyword::EaseOut); },
      [](const css::keywords::EaseInOut &)
      { return css::computed::EasingFunction::FromKeyword(css::computed::CubicBezierKeyword::EaseInOut); },
      [](const css::keywords::StepStart &) -> css::computed::EasingFunction
      { return {StepsTimingFunction {1, StepPosition::Start}}; },
      [](const css::keywords::StepEnd &) -> css::computed::EasingFunction
      { return {StepsTimingFunction {1, StepPosition::End}}; },
      [&](const auto &parameters) -> css::computed::EasingFunction { return {resolve(parameters)}; });
  }

  KRYS_NODISCARD static css::computed::EasingFunction
    CreateEasingFunction(BuilderState &state, const css::specified::EasingFunction &function) noexcept
  {
    return EasingFunctionFor(function,
                             [&](const auto &parameters) { return CreateTimingFunction(state, parameters); });
  }

  TimingFunction CreateTimingFunctionDeprecated(const css::specified::EasingFunction &function) noexcept
  {
    return EasingFunctionFor(function, [](const auto &parameters)
                             { return CreateTimingFunctionDeprecated(parameters); })
      .Value;
  }

  /// @brief The easing a keyword gives; empty if @p valueId isn't one.
  KRYS_NODISCARD static Maybe<css::computed::EasingFunction>
    EasingFunctionForValueId(css::ValueId valueId) noexcept
  {
    switch (valueId)
    {
      case css::ValueId::Linear: return css::computed::EasingFunction {TimingFunction {}};
      case css::ValueId::Ease:
        return css::computed::EasingFunction::FromKeyword(css::computed::CubicBezierKeyword::Ease);
      case css::ValueId::EaseIn:
        return css::computed::EasingFunction::FromKeyword(css::computed::CubicBezierKeyword::EaseIn);
      case css::ValueId::EaseOut:
        return css::computed::EasingFunction::FromKeyword(css::computed::CubicBezierKeyword::EaseOut);
      case css::ValueId::EaseInOut:
        return css::computed::EasingFunction::FromKeyword(css::computed::CubicBezierKeyword::EaseInOut);
      case css::ValueId::StepStart:
        return css::computed::EasingFunction {StepsTimingFunction {1, StepPosition::Start}};
      case css::ValueId::StepEnd:
        return css::computed::EasingFunction {StepsTimingFunction {1, StepPosition::End}};
      default: return null;
    }
  }

  Maybe<TimingFunction> CreateTimingFunctionDeprecated(const css::Value &value) noexcept
  {
    if (const auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      if (auto function = EasingFunctionForValueId(primitiveValue->ValueId()))
      {
        return krys::move(function->Value);
      }
      return null;
    }
    if (const auto *easingFunctionValue = DynamicDowncast<css::EasingFunctionValue>(value))
    {
      return CreateTimingFunctionDeprecated(easingFunctionValue->GetEasingFunction());
    }
    return null;
  }

  /// @brief The keyword whose curve @p function is, if it's one.
  KRYS_NODISCARD static const char8_t *
    CubicBezierKeywordText(const CubicBezierTimingFunction &function) noexcept
  {
    if (function == CubicBezierTimingFunction::Ease())
    {
      return u8"ease";
    }
    if (function == CubicBezierTimingFunction::EaseIn())
    {
      return u8"ease-in";
    }
    if (function == CubicBezierTimingFunction::EaseOut())
    {
      return u8"ease-out";
    }
    if (function == CubicBezierTimingFunction::EaseInOut())
    {
      return u8"ease-in-out";
    }
    return nullptr;
  }

  KRYS_NODISCARD static const char8_t *StepPositionText(StepPosition position) noexcept
  {
    switch (position)
    {
      case StepPosition::JumpStart: return u8"jump-start";
      case StepPosition::JumpEnd:   return u8"jump-end";
      case StepPosition::JumpNone:  return u8"jump-none";
      case StepPosition::JumpBoth:  return u8"jump-both";
      case StepPosition::Start:     return u8"start";
      case StepPosition::End:       return u8"end";
    }
    krys_unreachable();
  }

  utf8_string CssText(const TimingFunction &function) noexcept
  {
    StringBuilder text;
    krys::SwitchOn(
      function.Function(),
      [&](const LinearTimingFunction &linear)
      {
        if (linear.Points.empty())
        {
          text.Append(u8"linear");
          return;
        }
        text.Append(u8"linear(");
        for (size_t i = 0; i < linear.Points.size(); ++i)
        {
          if (i)
          {
            text.Append(u8", ");
          }
          FormatCssNumber(text, linear.Points[i].Value);
          text.Append(u8' ');
          FormatCssNumber(text, linear.Points[i].Progress * 100);
          text.Append(u8'%');
        }
        text.Append(u8')');
      },
      [&](const CubicBezierTimingFunction &cubicBezier)
      {
        if (const auto *keyword = CubicBezierKeywordText(cubicBezier))
        {
          text.Append(keyword);
          return;
        }
        text.Append(u8"cubic-bezier(");
        FormatCssNumber(text, cubicBezier.X1);
        text.Append(u8", ");
        FormatCssNumber(text, cubicBezier.Y1);
        text.Append(u8", ");
        FormatCssNumber(text, cubicBezier.X2);
        text.Append(u8", ");
        FormatCssNumber(text, cubicBezier.Y2);
        text.Append(u8')');
      },
      [&](const StepsTimingFunction &steps)
      {
        text.Append(u8"steps(");
        FormatCssNumber(text, steps.Steps);
        if (steps.Position != StepPosition::End && steps.Position != StepPosition::JumpEnd)
        {
          text.Append(u8", ");
          text.Append(StepPositionText(steps.Position));
        }
        text.Append(u8')');
      },
      [&](const SpringTimingFunction &spring)
      {
        text.Append(u8"spring(");
        FormatCssNumber(text, spring.Mass);
        text.Append(u8' ');
        FormatCssNumber(text, spring.Stiffness);
        text.Append(u8' ');
        FormatCssNumber(text, spring.Damping);
        text.Append(u8' ');
        FormatCssNumber(text, spring.InitialVelocity);
        text.Append(u8')');
      });
    return krys::move(text).ToString();
  }

  // MARK: - Conversion

  css::computed::EasingFunction
    CSSValueConversion<css::computed::EasingFunction>::operator()(BuilderState &state,
                                                                  const css::Value &value) noexcept
  {
    if (const auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      if (auto function = EasingFunctionForValueId(primitiveValue->ValueId()))
      {
        return krys::move(*function);
      }
    }
    else if (const auto *easingFunctionValue = DynamicDowncast<css::EasingFunctionValue>(value))
    {
      return CreateEasingFunction(state, easingFunctionValue->GetEasingFunction());
    }

    state.SetCurrentPropertyInvalidAtComputedValueTime();
    return {TimingFunction {}};
  }

  Ref<css::Value> CSSValueCreation<css::computed::EasingFunction>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::EasingFunction &value) noexcept
  {
    return css::EasingFunctionValue::Create(ToCSSEasingFunction(value, style));
  }

  // MARK: - Serialization

  void Serialiser<css::computed::EasingFunction>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &style,
    const css::computed::EasingFunction &value) noexcept
  {
    // FIXME: Optimize by avoiding CSSEasingFunction conversion.
    css::Serialise(builder, context, ToCSSEasingFunction(value, style));
  }
}
