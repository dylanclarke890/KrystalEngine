/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Color/Computed/ColorMix.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Color/ColorResolutionState.hpp"
#include "Krystal.Web/Css/Color/Specified/ColorMixResolver.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"

namespace krys::web::css::computed
{
  namespace
  {
    KRYS_NODISCARD bool SumTo100Percent(const ColorMix::Component::PercentageType &a,
                                        const ColorMix::Component::PercentageType &b) noexcept
    {
      return a.Value + b.Value == 100.0;
    }

    KRYS_NODISCARD Maybe<ColorMix::Component::PercentageType>
      SubtractFrom100Percent(const ColorMix::Component::PercentageType &percentage) noexcept
    {
      return ColorMix::Component::PercentageType {100.0 - percentage.Value};
    }

    void SerialiseColorMixPercentage(StringBuilder &builder,
                                     const ColorMix::Component::PercentageType &percentage) noexcept
    {
      css::Serialise(builder, css::PercentageRaw<> {percentage.Value});
    }

    void SerialisationForColorMixPercentage1(StringBuilder &builder, const ColorMix &value) noexcept
    {
      if (value.MixComponents1.Percentage && value.MixComponents2.Percentage)
      {
        if (*value.MixComponents1.Percentage == 50_css_percentage
            && *value.MixComponents2.Percentage == 50_css_percentage)
        {
          return;
        }
        builder.Append(u8' ');
        SerialiseColorMixPercentage(builder, *value.MixComponents1.Percentage);
      }
      else if (value.MixComponents1.Percentage)
      {
        if (*value.MixComponents1.Percentage == 50_css_percentage)
        {
          return;
        }
        builder.Append(u8' ');
        SerialiseColorMixPercentage(builder, *value.MixComponents1.Percentage);
      }
      else if (value.MixComponents2.Percentage)
      {
        if (*value.MixComponents2.Percentage == 50_css_percentage)
        {
          return;
        }

        auto subtractedPercent = SubtractFrom100Percent(*value.MixComponents2.Percentage);
        if (!subtractedPercent)
        {
          return;
        }

        builder.Append(u8' ');
        SerialiseColorMixPercentage(builder, *subtractedPercent);
      }
    }

    void SerialisationForColorMixPercentage2(StringBuilder &builder, const ColorMix &value) noexcept
    {
      if (value.MixComponents1.Percentage && value.MixComponents2.Percentage)
      {
        if (SumTo100Percent(*value.MixComponents1.Percentage, *value.MixComponents2.Percentage))
        {
          return;
        }

        builder.Append(u8' ');
        SerialiseColorMixPercentage(builder, *value.MixComponents2.Percentage);
      }
    }
  }

  using namespace css::literals;

  // MARK: - Resolve

  Colour ResolveColor(const ColorMix &colorMix, const Colour &currentColor) noexcept
  {
    return css::specified::Mix(css::specified::ColorMixResolver {
      colorMix.ColourInterpolationMethod,
      css::specified::ColorMixResolver::Component {colorMix.MixComponents1.Color.ResolveColor(currentColor),
                                                   colorMix.MixComponents1.Percentage},
      css::specified::ColorMixResolver::Component {colorMix.MixComponents2.Color.ResolveColor(currentColor),
                                                   colorMix.MixComponents2.Percentage},
    });
  }

  // MARK: - Current Color

  bool ContainsCurrentColor(const ColorMix &colorMix) noexcept
  {
    return css::computed::ContainsCurrentColor(colorMix.MixComponents1.Color)
           || css::computed::ContainsCurrentColor(colorMix.MixComponents2.Color);
  }

  void SerialisationForCSSTokenization(StringBuilder &builder, const ColorMix &colorMix) noexcept
  {
    builder.Append(u8"color-mix(");

    if (colorMix.ColourInterpolationMethod != css::specified::DefaultInterpolationMethodForColorMix)
    {
      builder.Append(u8"in ");
      krys::SerialisationForCss(builder, colorMix.ColourInterpolationMethod);
      builder.Append(u8", ");
    }

    SerialisationForCSSTokenization(builder, colorMix.MixComponents1.Color);
    SerialisationForColorMixPercentage1(builder, colorMix);
    builder.Append(u8", ");
    SerialisationForCSSTokenization(builder, colorMix.MixComponents2.Color);
    SerialisationForColorMixPercentage2(builder, colorMix);
    builder.Append(u8')');
  }

  CSSOMString SerialisationForCSSTokenization(const ColorMix &colorMix) noexcept
  {
    StringBuilder builder;
    SerialisationForCSSTokenization(builder, colorMix);
    return krys::move(builder).ToString();
  }
}

namespace krys::web::style
{
  css::computed::Color ToComputedColor(const css::specified::ColorMix &unresolved,
                                       ColorResolutionState &state) noexcept
  {
    ColorResolutionStateNester nester {state};

    auto component1Color = ToComputedColor(unresolved.MixComponents1.Color, state);
    auto component2Color = ToComputedColor(unresolved.MixComponents2.Color, state);

    auto percentage1 = css::ConvertToComputed<Maybe<css::computed::ColorMix::Component::PercentageType>>(
      unresolved.MixComponents1.Percentage, state.ConversionData);
    auto percentage2 = css::ConvertToComputed<Maybe<css::computed::ColorMix::Component::PercentageType>>(
      unresolved.MixComponents2.Percentage, state.ConversionData);

    if (!component1Color.IsResolvedColor() || !component2Color.IsResolvedColor())
    {
      // If the either component is not resolved, we cannot fully resolve the color
      // yet. Instead, we resolve the calc values using the conversion data, and return
      // a css::computed::ColorMix to be resolved at use time.
      return css::computed::Color {css::computed::ColorMix {
        unresolved.ColourInterpolationMethod,
        css::computed::ColorMix::Component {krys::move(component1Color), krys::move(percentage1)},
        css::computed::ColorMix::Component {krys::move(component2Color), krys::move(percentage2)},
      }};
    }

    return css::specified::Mix(css::specified::ColorMixResolver {
      unresolved.ColourInterpolationMethod,
      css::specified::ColorMixResolver::Component {component1Color.GetResolvedColor(),
                                                   krys::move(percentage1)},
      css::specified::ColorMixResolver::Component {component2Color.GetResolvedColor(),
                                                   krys::move(percentage2)},
    });
  }
}
