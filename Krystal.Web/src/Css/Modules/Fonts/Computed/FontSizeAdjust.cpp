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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Fonts/Computed/FontSizeAdjust.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontSizeAdjust.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::css::computed
{
  Maybe<float> FontSizeAdjust::ResolvedMetricValue(const RenderStyle &style) const noexcept
  {
    if (_platform.ShouldResolveFromFont())
    {
      return _platform.Resolve(style.ComputedFontSize(), style.MetricsOfPrimaryFont());
    }
    return _platform.Value;
  }
}

namespace krys::web::style
{
  constexpr auto DefaultMetric = css::computed::FontSizeAdjust::Metric::ExHeight;

  namespace
  {
    using FontSizeAdjustMetric = css::computed::FontSizeAdjust::Metric;

    KRYS_NODISCARD FontSizeAdjustMetric
      ComputedFontSizeAdjustMetric(const Maybe<css::specified::FontSizeAdjustMetric> &metric) noexcept
    {
      if (!metric)
      {
        return DefaultMetric;
      }
      return krys::SwitchOn(
        *metric, [](css::keywords::ExHeight) { return FontSizeAdjustMetric::ExHeight; },
        [](css::keywords::CapHeight) { return FontSizeAdjustMetric::CapHeight; },
        [](css::keywords::ChWidth) { return FontSizeAdjustMetric::ChWidth; },
        [](css::keywords::IcWidth) { return FontSizeAdjustMetric::IcWidth; },
        [](css::keywords::IcHeight) { return FontSizeAdjustMetric::IcHeight; });
    }

    KRYS_NODISCARD Maybe<css::specified::FontSizeAdjustMetric>
      SpecifiedFontSizeAdjustMetric(FontSizeAdjustMetric metric) noexcept
    {
      switch (metric)
      {
        case FontSizeAdjustMetric::ExHeight: return null;
        case FontSizeAdjustMetric::CapHeight:
          return css::specified::FontSizeAdjustMetric {css::keywords::CapHeight {}};
        case FontSizeAdjustMetric::ChWidth:
          return css::specified::FontSizeAdjustMetric {css::keywords::ChWidth {}};
        case FontSizeAdjustMetric::IcWidth:
          return css::specified::FontSizeAdjustMetric {css::keywords::IcWidth {}};
        case FontSizeAdjustMetric::IcHeight:
          return css::specified::FontSizeAdjustMetric {css::keywords::IcHeight {}};
      }
      std::unreachable();
    }
  }

  // MARK: - Conversion
  css::computed::FontSizeAdjust
    CSSValueConversion<css::computed::FontSizeAdjust>::operator()(BuilderState &state,
                                                                  const css::Value &value) noexcept
  {
    // The font shorthand's system fonts set it to their keyword.
    if (css::parse_property::IsSystemFontShorthand(value.ValueId()))
    {
      return css::keywords::None {};
    }

    const auto *adjust = RequiredDowncast<css::TypedValue<css::specified::FontSizeAdjust>>(state, value);
    if (!adjust)
    {
      return css::keywords::None {};
    }
    return krys::SwitchOn(
      adjust->Get().Value,
      [](css::keywords::None) -> css::computed::FontSizeAdjust { return css::keywords::None {}; },
      [&](const css::specified::FontSizeAdjustValue &specified) -> css::computed::FontSizeAdjust
      {
        auto metric = ComputedFontSizeAdjustMetric(specified.Metric);
        return krys::SwitchOn(
          specified.Value,
          [&](css::keywords::FromFont) -> css::computed::FontSizeAdjust
          {
            // We cannot determine the primary font here, so we defer resolving the
            // aspect value for from-font to when the primary font is created.
            // See FontCascade::PrimaryFont().
            return {metric, css::keywords::FromFont {}};
          },
          [&](const css::specified::Number<css::NonNegative, float> &number) -> css::computed::FontSizeAdjust
          { return {metric, ConvertToStyle(number, state)}; });
      });
  }

  Ref<css::Value> CSSValueCreation<css::computed::FontSizeAdjust>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::FontSizeAdjust &value) noexcept
  {
    using css::specified::FontSizeAdjust;
    Maybe<float> metricValue;
    if (!value.IsNone())
    {
      metricValue = value.ResolvedMetricValue(style);
    }
    if (!metricValue)
    {
      return css::TypedValue<FontSizeAdjust>::Create(FontSizeAdjust {css::keywords::None {}});
    }
    return css::TypedValue<FontSizeAdjust>::Create(FontSizeAdjust {css::specified::FontSizeAdjustValue {
      .Metric = SpecifiedFontSizeAdjustMetric(value.GetMetric()),
      .Value = ConvertToCSS(css::computed::FontSizeAdjust::Number {*metricValue}, style),
    }});
  }

  // MARK: - Serialization
  void Serialiser<css::computed::FontSizeAdjust>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &style,
    const css::computed::FontSizeAdjust &value) noexcept
  {
    if (value.IsNone())
    {
      Serialise(builder, context, style, css::keywords::None {});
      return;
    }

    auto metric = value.GetMetric();
    auto metricValue = value.ResolvedMetricValue(style);

    if (!metricValue)
    {
      Serialise(builder, context, style, css::keywords::None {});
      return;
    }

    if (metric == DefaultMetric)
    {
      Serialise(builder, context, style, css::computed::FontSizeAdjust::Number {*metricValue});
      return;
    }

    Serialise(builder, context, style,
              css::SpaceSeparatedTuple {metric, css::computed::FontSizeAdjust::Number {*metricValue}});
  }

  // MARK: Blending
  bool Blending<css::computed::FontSizeAdjust>::CanBlend(const css::computed::FontSizeAdjust &a,
                                                         const css::computed::FontSizeAdjust &b) noexcept
  {
    return a.GetMetric() == b.GetMetric() && a.MetricValue() && b.MetricValue();
  }

  css::computed::FontSizeAdjust
    Blending<css::computed::FontSizeAdjust>::Blend(const css::computed::FontSizeAdjust &a,
                                                   const css::computed::FontSizeAdjust &b,
                                                   const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      return !context.Progress ? a : b;
    }

    krys_debug_assert(CanBlend(a, b));
    return {a.GetMetric(), style::Blend(css::computed::FontSizeAdjust::Number {*a.MetricValue()},
                                        css::computed::FontSizeAdjust::Number {*b.MetricValue()}, context)};
  }
}
