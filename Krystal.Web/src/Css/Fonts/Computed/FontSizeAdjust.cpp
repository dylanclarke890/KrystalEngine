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

#include "Krystal.Web/Css/Fonts/Computed/FontSizeAdjust.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontSizeAdjust.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordConversion.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordSerialisation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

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

namespace krys::web::css
{
  namespace
  {
    using FontSizeAdjustMetric = computed::FontSizeAdjust::Metric;

    KRYS_NODISCARD FontSizeAdjustMetric
      ComputedFontSizeAdjustMetric(const Maybe<specified::FontSizeAdjustMetric> &metric) noexcept
    {
      if (!metric)
      {
        return style::DefaultMetric;
      }
      return krys::SwitchOn(
        *metric, [](keywords::ExHeight) { return FontSizeAdjustMetric::ExHeight; },
        [](keywords::CapHeight) { return FontSizeAdjustMetric::CapHeight; },
        [](keywords::ChWidth) { return FontSizeAdjustMetric::ChWidth; },
        [](keywords::IcWidth) { return FontSizeAdjustMetric::IcWidth; },
        [](keywords::IcHeight) { return FontSizeAdjustMetric::IcHeight; });
    }

    KRYS_NODISCARD Maybe<specified::FontSizeAdjustMetric>
      SpecifiedFontSizeAdjustMetric(FontSizeAdjustMetric metric) noexcept
    {
      switch (metric)
      {
        case FontSizeAdjustMetric::ExHeight:  return null;
        case FontSizeAdjustMetric::CapHeight: return specified::FontSizeAdjustMetric {keywords::CapHeight {}};
        case FontSizeAdjustMetric::ChWidth:   return specified::FontSizeAdjustMetric {keywords::ChWidth {}};
        case FontSizeAdjustMetric::IcWidth:   return specified::FontSizeAdjustMetric {keywords::IcWidth {}};
        case FontSizeAdjustMetric::IcHeight:  return specified::FontSizeAdjustMetric {keywords::IcHeight {}};
      }
      std::unreachable();
    }
  }

  computed::FontSizeAdjust
    ToComputed<computed::FontSizeAdjust>::operator()(const specified::FontSizeAdjust &value,
                                                     const style::BuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value.Value, [](keywords::None) -> computed::FontSizeAdjust { return keywords::None {}; },
      [&](const specified::FontSizeAdjustValue &specified) -> computed::FontSizeAdjust
      {
        auto metric = ComputedFontSizeAdjustMetric(specified.Metric);
        return krys::SwitchOn(
          specified.Value,
          [&](keywords::FromFont) -> computed::FontSizeAdjust
          {
            // We cannot determine the primary font here, so we defer resolving the
            // aspect value for from-font to when the primary font is created.
            // See FontCascade::PrimaryFont().
            return {metric, keywords::FromFont {}};
          },
          [&](const specified::Number<NonNegative, float> &number) -> computed::FontSizeAdjust
          { return {metric, ConvertToComputed(number, state)}; });
      });
  }

  void Serialiser<computed::FontSizeAdjust>::operator()(StringBuilder &builder,
                                                        const computed::FontSizeAdjust &value,
                                                        const RenderStyle &style) noexcept
  {
    if (value.IsNone())
    {
      Serialise(builder, keywords::None {}, style);
      return;
    }

    auto metric = value.GetMetric();
    auto metricValue = value.ResolvedMetricValue(style);

    if (!metricValue)
    {
      Serialise(builder, keywords::None {}, style);
      return;
    }

    if (metric == style::DefaultMetric)
    {
      Serialise(builder, computed::FontSizeAdjust::Number {*metricValue}, style);
      return;
    }

    Serialise(builder, SpaceSeparatedTuple {metric, computed::FontSizeAdjust::Number {*metricValue}}, style);
  }
}
