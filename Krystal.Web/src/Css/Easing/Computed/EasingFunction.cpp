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

#include "Krystal.Web/Css/Easing/Computed/EasingFunction.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

#include "Krystal.Core/Strings/NumberFormatting.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Easing/Computed/CubicBezierEasingFunction.hpp"
#include "Krystal.Web/Css/Easing/Computed/LinearEasingFunction.hpp"
#include "Krystal.Web/Css/Easing/Computed/StepsEasingFunction.hpp"
#include "Krystal.Web/Css/Easing/Specified/EasingFunction.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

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

namespace krys::web::css
{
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

  TimingFunction CreateTimingFunctionDeprecated(const css::specified::EasingFunction &function) noexcept
  {
    return EasingFunctionFor(function, [](const auto &parameters)
                             { return CreateTimingFunctionDeprecated(parameters); })
      .Value;
  }

  Maybe<TimingFunction> CreateTimingFunctionDeprecated(const css::Property &property) noexcept
  {
    // A keyframe's animation-timing-function is a list, of which it uses the first.
    const auto *functions =
      property.TryGet<css::CommaSeparated<SmallList<css::specified::EasingFunction, 0>>>();
    return functions ? Maybe<TimingFunction> {CreateTimingFunctionDeprecated((*functions)[0])} : null;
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

  /// @brief Appends @p function, a cubic Bézier curve as its control points.
  static void AppendTimingFunction(StringBuilder &text, const TimingFunction &function) noexcept
  {
    auto appendNumber = [&](double number, CSSOMStringView suffix = u8"")
    {
      css::FormatCSSNumberValue(text, {number, suffix});
    };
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
          appendNumber(linear.Points[i].Value);
          text.Append(u8' ');
          appendNumber(linear.Points[i].Progress * 100, u8"%");
        }
        text.Append(u8')');
      },
      [&](const CubicBezierTimingFunction &cubicBezier)
      {
        text.Append(u8"cubic-bezier(");
        appendNumber(cubicBezier.X1);
        text.Append(u8", ");
        appendNumber(cubicBezier.Y1);
        text.Append(u8", ");
        appendNumber(cubicBezier.X2);
        text.Append(u8", ");
        appendNumber(cubicBezier.Y2);
        text.Append(u8')');
      },
      [&](const StepsTimingFunction &steps)
      {
        text.Append(u8"steps(");
        appendNumber(steps.Steps);
        if (steps.Position != StepPosition::End && steps.Position != StepPosition::JumpEnd)
        {
          text.Append(u8", ");
          text.Append(StepPositionText(steps.Position));
        }
        text.Append(u8')');
      },
      // CSS has no springs.
      [](const SpringTimingFunction &) { krys_unreachable(); });
  }

  utf8_string CssText(const TimingFunction &function) noexcept
  {
    StringBuilder text;
    const auto *cubicBezier = std::get_if<CubicBezierTimingFunction>(&function.Function());
    if (const auto *keyword = cubicBezier ? CubicBezierKeywordText(*cubicBezier) : nullptr)
    {
      text.Append(keyword);
    }
    else
    {
      AppendTimingFunction(text, function);
    }
    return krys::move(text).ToString();
  }
}

namespace krys::web::css
{
  KRYS_NODISCARD static computed::EasingFunction
    CreateEasingFunction(const css::StyleBuilderState &state,
                         const specified::EasingFunction &function) noexcept
  {
    return css::EasingFunctionFor(function, [&](const auto &parameters)
                                  { return CreateTimingFunction(state, parameters); });
  }
}

namespace krys::web::css::traits
{
  computed::EasingFunction
    ToComputed<computed::EasingFunction>::operator()(const specified::EasingFunction &value,
                                                     const css::StyleBuilderState &state) noexcept
  {
    return CreateEasingFunction(state, value);
  }

  void Serialise<computed::EasingFunction>::operator()(StringBuilder &builder,
                                                       const computed::EasingFunction &value) noexcept
  {
    if (value.Keyword)
    {
      builder.Append(
        css::CubicBezierKeywordText(std::get<CubicBezierTimingFunction>(value.Value.Function())));
      return;
    }
    css::AppendTimingFunction(builder, value.Value);
  }
}
