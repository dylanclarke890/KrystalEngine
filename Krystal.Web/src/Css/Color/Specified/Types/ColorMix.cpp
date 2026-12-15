/*
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Color/Specified/Types/ColorMix.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Color/PlatformColorResolutionState.hpp"
#include "Krystal.Web/Css/Color/Specified/Internals/ColorMixResolver.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumberSerialisation.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD bool SumTo100Percent(const specified::ColorMix::Component::PercentageType &a,
                                        const specified::ColorMix::Component::PercentageType &b) noexcept
    {
      return a.IsLiteral() && b.IsLiteral() && a.GetLiteral()->Value + b.GetLiteral()->Value == 100.0;
    }

    KRYS_NODISCARD Maybe<PercentageLiteral<>>
      SubtractFrom100Percent(const specified::ColorMix::Component::PercentageType &percentage) noexcept
    {
      return percentage.IsLiteral()
               ? std::make_optional(PercentageLiteral<> {100.0 - percentage.GetLiteral()->Value})
               : null;
    }

    void SerialiseColorMixPercentage1(StringBuilder &builder, const specified::ColorMix &value) noexcept
    {
      if (value.MixComponents1.Percentage && value.MixComponents2.Percentage)
      {
        if (*value.MixComponents1.Percentage == 50_css_percentage
            && *value.MixComponents2.Percentage == 50_css_percentage)
        {
          return;
        }
        builder.Append(u8' ');
        Serialise(builder, *value.MixComponents1.Percentage);
      }
      else if (value.MixComponents1.Percentage)
      {
        if (*value.MixComponents1.Percentage == 50_css_percentage)
        {
          return;
        }
        builder.Append(u8' ');
        Serialise(builder, *value.MixComponents1.Percentage);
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
        Serialise(builder, *subtractedPercent);
      }
    }

    void SerialiseColorMixPercentage2(StringBuilder &builder, const specified::ColorMix &value) noexcept
    {
      if (value.MixComponents1.Percentage && value.MixComponents2.Percentage)
      {
        if (SumTo100Percent(*value.MixComponents1.Percentage, *value.MixComponents2.Percentage))
        {
          return;
        }

        builder.Append(u8' ');
        Serialise(builder, *value.MixComponents2.Percentage);
      }
      else if (value.MixComponents2.Percentage)
      {
        if (*value.MixComponents2.Percentage == 50_css_percentage)
        {
          return;
        }
        if (!value.MixComponents2.Percentage->IsCalc())
        {
          return;
        }

        builder.Append(u8' ');
        Serialise(builder, *value.MixComponents2.Percentage);
      }
    }
  }
}

namespace krys::web::css::specified
{
  Colour CreateColor(const ColorMix &unresolved, PlatformColorResolutionState &state) noexcept
  {
    PlatformColorResolutionStateNester nester {state};

    auto component1Color = CreateColor(unresolved.MixComponents1.Color, state);
    if (!component1Color.IsValid())
    {
      return {};
    }

    auto component2Color = CreateColor(unresolved.MixComponents2.Color, state);
    if (!component2Color.IsValid())
    {
      return {};
    }

    Maybe<computed::Percentage<NumericRange {0, 100}>> percentage1;
    Maybe<computed::Percentage<NumericRange {0, 100}>> percentage2;
    if (RequiresConversionData(unresolved.MixComponents1.Percentage)
        || RequiresConversionData(unresolved.MixComponents2.Percentage))
    {
      if (!state.ConversionData)
      {
        return {};
      }

      percentage1 = ToComputed<Maybe<computed::Percentage<NumericRange {0, 100}>>>(
        unresolved.MixComponents1.Percentage, *state.ConversionData);
      percentage2 = ToComputed<Maybe<computed::Percentage<NumericRange {0, 100}>>>(
        unresolved.MixComponents2.Percentage, *state.ConversionData);
    }
    else
    {
      percentage1 = ToComputed<Maybe<computed::Percentage<NumericRange {0, 100}>>>(
        unresolved.MixComponents1.Percentage, NoConversionDataRequiredTag {});
      percentage2 = ToComputed<Maybe<computed::Percentage<NumericRange {0, 100}>>>(
        unresolved.MixComponents2.Percentage, NoConversionDataRequiredTag {});
    }

    return Mix(ColorMixResolver {
      unresolved.ColourInterpolationMethod,
      ColorMixResolver::Component {krys::move(component1Color), krys::move(percentage1)},
      ColorMixResolver::Component {krys::move(component2Color), krys::move(percentage2)},
    });
  }

  bool ContainsCurrentColor(const ColorMix &unresolved) noexcept
  {
    return ContainsCurrentColor(unresolved.MixComponents1.Color)
           || ContainsCurrentColor(unresolved.MixComponents2.Color);
  }

  bool ContainsColorSchemeDependentColor(const ColorMix &unresolved) noexcept
  {
    return ContainsColorSchemeDependentColor(unresolved.MixComponents1.Color)
           || ContainsColorSchemeDependentColor(unresolved.MixComponents2.Color);
  }
}

namespace krys::web::css::traits
{
  void Serialise<specified::ColorMix>::operator()(StringBuilder &builder,
                                                  const specified::ColorMix &value) noexcept
  {
    builder.Append(u8"color-mix(");
    if (value.ColourInterpolationMethod != specified::DefaultInterpolationMethodForColorMix)
    {
      builder.Append(u8"in ");
      krys::SerialisationForCss(builder, value.ColourInterpolationMethod);
      builder.Append(u8", ");
    }

    css::Serialise(builder, value.MixComponents1.Color);
    SerialiseColorMixPercentage1(builder, value);
    builder.Append(u8", ");
    css::Serialise(builder, value.MixComponents2.Color);
    SerialiseColorMixPercentage2(builder, value);
    builder.Append(u8')');
  }

  void CollectDependencies<specified::ColorMix>::operator()(ComputedStyleDependencies &dependencies,
                                                            const specified::ColorMix &value) noexcept
  {
    css::CollectDependencies(dependencies, value.MixComponents1.Color);
    css::CollectDependencies(dependencies, value.MixComponents1.Percentage);
    css::CollectDependencies(dependencies, value.MixComponents2.Color);
    css::CollectDependencies(dependencies, value.MixComponents2.Percentage);
  }
}
