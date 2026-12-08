/*
 * Copyright (C) 2008-2021 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Images/Specified/Gradient.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"
#include <tuple>

namespace krys::web::css
{
  // MARK: - Gradient Color Stop
  namespace
  {
    template <typename C, typename P>
    void ColorStopSerialisationForCSS(StringBuilder &builder,
                                      const specified::GradientColorStop<C, P> &stop) noexcept
    {
      if (stop.Color && stop.Position)
      {
        Serialise(builder, *stop.Color);
        builder.Append(u8' ');
        Serialise(builder, *stop.Position);
      }
      else if (stop.Color)
      {
        Serialise(builder, *stop.Color);
      }
      else if (stop.Position)
      {
        Serialise(builder, *stop.Position);
      }
    }
  }

  // MARK: - Gradient Color Interpolation
  namespace
  {
    bool AppendColorInterpolationMethod(StringBuilder &builder,
                                        specified::GradientColorInterpolationMethod colorInterpolationMethod,
                                        bool needsLeadingSpace) noexcept
    {
      return krys::SwitchOn(
        colorInterpolationMethod.Method.ColourSpace,
        [&](const ColourInterpolationMethod::OKLab &)
        {
          if (colorInterpolationMethod.DefaultMethod
              != specified::GradientColorInterpolationMethod::Default::OKLab)
          {
            builder.Append(needsLeadingSpace ? u8" in oklab" : u8"in oklab");
            return true;
          }
          return false;
        },
        [&](const ColourInterpolationMethod::SRGB &)
        {
          if (colorInterpolationMethod.DefaultMethod
              != specified::GradientColorInterpolationMethod::Default::SRGB)
          {
            builder.Append(needsLeadingSpace ? u8" in srgb" : u8"in srgb");
            return true;
          }
          return false;
        },
        [&]<typename MethodColourSpace>(const MethodColourSpace &methodColorSpace)
        {
          builder.Append(needsLeadingSpace ? u8" in " : u8"in ");
          builder.Append(CssName(methodColorSpace.InterpolationColourSpace));
          if constexpr (hasHueInterpolationMethod<MethodColourSpace>)
          {
            SerialisationForCss(builder, methodColorSpace.HueInterpolationMethod);
          }
          return true;
        });
    }
  }
}

namespace krys::web::css::traits
{
  void Serialise<specified::GradientAngularColorStop>::operator()(
    StringBuilder &builder, const specified::GradientAngularColorStop &stop) noexcept
  {
    ColorStopSerialisationForCSS(builder, stop);
  }

  void Serialise<specified::GradientLinearColorStop>::operator()(
    StringBuilder &builder, const specified::GradientLinearColorStop &stop) noexcept
  {
    ColorStopSerialisationForCSS(builder, stop);
  }

  // MARK: - LinearGradient
  void Serialise<specified::LinearGradient>::operator()(StringBuilder &builder,
                                                        const specified::LinearGradient &gradient) noexcept
  {
    bool wroteSomething = false;

    krys::SwitchOn(
      gradient.GradientLine,
      [&](const css::specified::Angle<> &angle)
      {
        krys::SwitchOn(
          angle,
          [&](const css::specified::Angle<>::Literal &angle)
          {
            if (ConvertToValueInUnitsOf<AngleUnit::Deg>(angle) == 180)
            {
              return;
            }

            css::Serialise(builder, angle);
            wroteSomething = true;
          },
          [&](const css::specified::Angle<>::Calc &angleCalc)
          {
            css::Serialise(builder, angleCalc);
            wroteSomething = true;
          });
      },
      [&](const specified::Horizontal &horizontal)
      {
        builder.Append(u8"to ");
        css::Serialise(builder, horizontal);
        wroteSomething = true;
      },
      [&](const specified::Vertical &vertical)
      {
        if (std::holds_alternative<keywords::Bottom>(vertical))
        {
          return;
        }

        builder.Append(u8"to ");
        css::Serialise(builder, vertical);
        wroteSomething = true;
      },
      [&](const SpaceSeparated<std::tuple<specified::Horizontal, specified::Vertical>> &pair)
      {
        builder.Append(u8"to ");
        css::Serialise(builder, pair);
        wroteSomething = true;
      });

    if (AppendColorInterpolationMethod(builder, gradient.ColourInterpolationMethod, wroteSomething))
    {
      wroteSomething = true;
    }

    if (wroteSomething)
    {
      builder.Append(u8", ");
    }

    css::Serialise(builder, gradient.Stops);
  }

  // MARK: - RadialGradient
  void Serialise<specified::RadialGradient::Ellipse>::operator()(
    StringBuilder &builder, const specified::RadialGradient::Ellipse &ellipse) noexcept
  {
    auto lengthBefore = builder.Length();

    krys::SwitchOn(
      ellipse.Size,
      [&](const specified::RadialGradient::Ellipse::SizeType &size) { css::Serialise(builder, size); },
      [&](const specified::RadialGradient::Extent &extent)
      {
        if (!std::holds_alternative<keywords::FarthestCorner>(extent))
        {
          css::Serialise(builder, extent);
        }
      });

    if (ellipse.Position)
    {
      if (!IsCenterPosition(*ellipse.Position))
      {
        bool wroteSomething = builder.Length() != lengthBefore;
        if (wroteSomething)
        {
          builder.Append(u8' ');
        }

        builder.Append(u8"at ");
        css::Serialise(builder, *ellipse.Position);
      }
    }
  }

  void Serialise<specified::RadialGradient::Circle>::operator()(
    StringBuilder &builder, const specified::RadialGradient::Circle &circle) noexcept
  {
    krys::SwitchOn(
      circle.Size,
      [&](const specified::RadialGradient::Circle::Length &length) { css::Serialise(builder, length); },
      [&](const specified::RadialGradient::Extent &extent)
      {
        if (!std::holds_alternative<keywords::FarthestCorner>(extent))
        {
          builder.Append(u8"circle ");
          css::Serialise(builder, extent);
        }
        else
        {
          builder.Append(u8"circle");
        }
      });

    if (circle.Position)
    {
      if (!IsCenterPosition(*circle.Position))
      {
        builder.Append(u8" at ");
        css::Serialise(builder, *circle.Position);
      }
    }
  }

  void Serialise<specified::RadialGradient>::operator()(StringBuilder &builder,
                                                        const specified::RadialGradient &gradient) noexcept
  {
    auto lengthBefore = builder.Length();
    css::Serialise(builder, gradient.GradientBox);
    bool wroteSomething = builder.Length() != lengthBefore;

    if (AppendColorInterpolationMethod(builder, gradient.ColourInterpolationMethod, wroteSomething))
    {
      wroteSomething = true;
    }

    if (wroteSomething)
    {
      builder.Append(u8", ");
    }

    css::Serialise(builder, gradient.Stops);
  }

  // MARK: - ConicGradient
  void Serialise<specified::ConicGradient::GradientBoxType>::operator()(
    StringBuilder &builder, const specified::ConicGradient::GradientBoxType &gradientBox) noexcept
  {
    bool wroteSomething = false;

    if (gradientBox.Angle)
    {
      krys::SwitchOn(
        *gradientBox.Angle,
        [&](const css::specified::Angle<>::Literal &angle)
        {
          if (angle.Value)
          {
            builder.Append(u8"from ");
            css::Serialise(builder, angle);
            wroteSomething = true;
          }
        },
        [&](const css::specified::Angle<>::Calc &angleCalc)
        {
          builder.Append(u8"from ");
          css::Serialise(builder, angleCalc);
          wroteSomething = true;
        });
    }

    if (gradientBox.Position && !IsCenterPosition(*gradientBox.Position))
    {
      if (wroteSomething)
      {
        builder.Append(u8' ');
      }
      builder.Append(u8"at ");
      css::Serialise(builder, *gradientBox.Position);
    }
  }

  void Serialise<specified::ConicGradient>::operator()(StringBuilder &builder,
                                                       const specified::ConicGradient &gradient) noexcept
  {
    auto lengthBefore = builder.Length();
    css::Serialise(builder, gradient.GradientBox);
    bool wroteSomething = builder.Length() != lengthBefore;

    if (AppendColorInterpolationMethod(builder, gradient.ColourInterpolationMethod, wroteSomething))
    {
      wroteSomething = true;
    }

    if (wroteSomething)
    {
      builder.Append(u8", ");
    }

    css::Serialise(builder, gradient.Stops);
  }
}
