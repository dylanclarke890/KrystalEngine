/*
 * Copyright (C) 2021-2022 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Colour/AlphaPremultiplication.hpp"
#include "Krystal.Colour/ColourInterpolationMethod.hpp"
#include "Krystal.Colour/ColourNormalization.hpp"
#include "Krystal.Colour/ColourTypes.hpp"

namespace krys
{
  class Colour;

  // Provides support for premulitplied and unpremultiplied operations on two color
  // operands. https://www.w3.org/TR/css-values-4/#combine-colors

  template <AlphaPremultiplication, typename InterpolationMethodColourSpace>
  typename InterpolationMethodColourSpace::ColourType InterpolateColourComponents(
    InterpolationMethodColourSpace, typename InterpolationMethodColourSpace::ColourType color1,
    double color1Multiplier, typename InterpolationMethodColourSpace::ColourType color2,
    double color2Multiplier) noexcept;

  template <AlphaPremultiplication, typename InterpolationMethodColourSpace>
  typename InterpolationMethodColourSpace::ColourType
    AddColourComponents(InterpolationMethodColourSpace,
                        typename InterpolationMethodColourSpace::ColourType color1,
                        typename InterpolationMethodColourSpace::ColourType color2) noexcept;

  // MARK: - Pre-interpolation normalization/fixup.

  std::pair<float, float> FixupHueComponentsPriorToInterpolation(HueInterpolationMethod, float component1,
                                                                 float component2) noexcept;

  // MARK: - Premultiplication-agnostic interpolation helpers.

  inline float InterpolateComponentWithoutAccountingForNaN(float componentFromColor1, double color1Multiplier,
                                                           float componentFromColor2,
                                                           double color2Multiplier) noexcept
  {
    return static_cast<float>((componentFromColor1 * color1Multiplier)
                              + (componentFromColor2 * color2Multiplier));
  }

  inline float InterpolateComponentAccountingForNaN(float componentFromColor1, double color1Multiplier,
                                                    float componentFromColor2,
                                                    double color2Multiplier) noexcept
  {
    if (std::isnan(componentFromColor1))
    {
      return componentFromColor2;
    }

    if (std::isnan(componentFromColor2))
    {
      return componentFromColor1;
    }

    return InterpolateComponentWithoutAccountingForNaN(componentFromColor1, color1Multiplier,
                                                       componentFromColor2, color2Multiplier);
  }

  template <typename InterpolationMethodColourSpace>
  float InterpolateHue(InterpolationMethodColourSpace interpolationMethodColorSpace,
                       float componentFromColor1, double color1Multiplier, float componentFromColor2,
                       double color2Multiplier) noexcept
  {
    if (std::isnan(componentFromColor1))
    {
      return componentFromColor2;
    }

    if (std::isnan(componentFromColor2))
    {
      return componentFromColor1;
    }

    auto [fixedupComponent1, fixedupComponent2] = FixupHueComponentsPriorToInterpolation(
      interpolationMethodColorSpace.HueInterpolationMethod, componentFromColor1, componentFromColor2);
    return InterpolateComponentWithoutAccountingForNaN(fixedupComponent1, color1Multiplier, fixedupComponent2,
                                                       color2Multiplier);
  }

  // MARK: - Premultiplied interpolation.

  struct PremultipliedAlphaState
  {
    float AlphaForPremultiplicationOfColour1;
    float AlphaForPremultiplicationOfColour2;
    float AlphaForUnpremultiplication;
    float ResultAlpha;
  };

  inline PremultipliedAlphaState InterpolateAlphaPremulitplied(float alphaForColor1, double color1Multiplier,
                                                               float alphaForColor2,
                                                               double color2Multiplier) noexcept
  {
    // If both alpha channels are none/missing, no premultiplication is performed and the resulting color will
    // have a none/missing alpha channel. If only one alpha channels is none/missing, the other alpha channel
    // is used premultiplication of both colors and is the resulting color's alpha channel. If neither alpha
    // channel is none/missing, each alpha channel is used for the premultiplication of its associated color
    // and the interpolated result of the two alpha channels is the resulting color's alpha channel.

    if (std::isnan(alphaForColor1))
    {
      if (std::isnan(alphaForColor2))
      {
        return {1.0f, 1.0f, 1.0f, std::numeric_limits<float>::quiet_NaN()};
      }

      return {alphaForColor2, alphaForColor2, alphaForColor2, alphaForColor2};
    }

    if (std::isnan(alphaForColor2))
    {
      return {alphaForColor1, alphaForColor1, alphaForColor1, alphaForColor1};
    }

    auto interpolatedAlpha = std::clamp(InterpolateComponentWithoutAccountingForNaN(
                                          alphaForColor1, color1Multiplier, alphaForColor2, color2Multiplier),
                                        0.0f, 1.0f);
    return {alphaForColor1, alphaForColor2, interpolatedAlpha, interpolatedAlpha};
  }

  template <size_t I, typename InterpolationMethodColourSpace>
  float InterpolateComponentUsingPremultipliedAlpha(
    InterpolationMethodColourSpace interpolationMethodColorSpace, ColourComponents<float, 4> colorComponents1,
    double color1Multiplier, ColourComponents<float, 4> colorComponents2, double color2Multiplier,
    PremultipliedAlphaState interpolatedAlpha) noexcept
  {
    using ColourType = typename InterpolationMethodColourSpace::ColourType;
    constexpr auto componentInfo = ColourType::Model::ComponentInfo;

    if constexpr (componentInfo[I].Type == ColourComponentType::Angle)
    {
      return InterpolateHue(interpolationMethodColorSpace, colorComponents1[I], color1Multiplier,
                            colorComponents2[I], color2Multiplier);
    }
    else
    {
      if (std::isnan(colorComponents1[I]))
      {
        return colorComponents2[I];
      }

      if (std::isnan(colorComponents2[I]))
      {
        return colorComponents1[I];
      }

      auto premultipliedComponent1 =
        colorComponents1[I] * interpolatedAlpha.AlphaForPremultiplicationOfColour1;
      auto premultipliedComponent2 =
        colorComponents2[I] * interpolatedAlpha.AlphaForPremultiplicationOfColour2;

      auto premultipliedResult = InterpolateComponentWithoutAccountingForNaN(
        premultipliedComponent1, color1Multiplier, premultipliedComponent2, color2Multiplier);

      if (interpolatedAlpha.AlphaForUnpremultiplication == 0.0f)
      {
        return premultipliedResult;
      }

      return premultipliedResult / interpolatedAlpha.AlphaForUnpremultiplication;
    }
  }

  // MARK: - Unpremultiplied interpolation.

  inline float InterpolateAlphaUnpremulitplied(float alphaForColor1, double color1Multiplier,
                                               float alphaForColor2, double color2Multiplier) noexcept
  {
    return InterpolateComponentAccountingForNaN(alphaForColor1, color1Multiplier, alphaForColor2,
                                                color2Multiplier);
  }

  template <size_t I, typename InterpolationMethodColourSpace>
  float InterpolateComponentUsingUnpremultipliedAlpha(
    InterpolationMethodColourSpace interpolationMethodColorSpace, ColourComponents<float, 4> colorComponents1,
    double color1Multiplier, ColourComponents<float, 4> colorComponents2, double color2Multiplier) noexcept
  {
    using ColourType = typename InterpolationMethodColourSpace::ColourType;
    constexpr auto componentInfo = ColourType::Model::ComponentInfo;

    if constexpr (componentInfo[I].Type == ColourComponentType::Angle)
    {
      return InterpolateHue(interpolationMethodColorSpace, colorComponents1[I], color1Multiplier,
                            colorComponents2[I], color2Multiplier);
    }
    else
    {
      return InterpolateComponentAccountingForNaN(colorComponents1[I], color1Multiplier, colorComponents2[I],
                                                  color2Multiplier);
    }
  }

  // MARK: - Interpolation.

  template <AlphaPremultiplication alphaPremultiplication, typename InterpolationMethodColourSpace>
  typename InterpolationMethodColourSpace::ColourType InterpolateColourComponents(
    InterpolationMethodColourSpace interpolationMethodColorSpace,
    typename InterpolationMethodColourSpace::ColourType color1, double color1Multiplier,
    typename InterpolationMethodColourSpace::ColourType color2, double color2Multiplier) noexcept
  {
    auto colorComponents1 = AsColourComponents(color1.Unresolved());
    auto colorComponents2 = AsColourComponents(color2.Unresolved());

    if constexpr (alphaPremultiplication == AlphaPremultiplication::Premultiplied)
    {
      auto interpolatedAlpha = InterpolateAlphaPremulitplied(colorComponents1[3], color1Multiplier,
                                                             colorComponents2[3], color2Multiplier);
      auto interpolatedComponent1 = InterpolateComponentUsingPremultipliedAlpha<0>(
        interpolationMethodColorSpace, colorComponents1, color1Multiplier, colorComponents2, color2Multiplier,
        interpolatedAlpha);
      auto interpolatedComponent2 = InterpolateComponentUsingPremultipliedAlpha<1>(
        interpolationMethodColorSpace, colorComponents1, color1Multiplier, colorComponents2, color2Multiplier,
        interpolatedAlpha);
      auto interpolatedComponent3 = InterpolateComponentUsingPremultipliedAlpha<2>(
        interpolationMethodColorSpace, colorComponents1, color1Multiplier, colorComponents2, color2Multiplier,
        interpolatedAlpha);

      return CreateColourTypeByNormalizingComponents<typename InterpolationMethodColourSpace::ColourType>(
        {interpolatedComponent1, interpolatedComponent2, interpolatedComponent3,
         interpolatedAlpha.ResultAlpha});
    }
    else
    {
      auto interpolatedAlpha = InterpolateAlphaUnpremulitplied(colorComponents1[3], color1Multiplier,
                                                               colorComponents2[3], color2Multiplier);
      auto interpolatedComponent1 = InterpolateComponentUsingUnpremultipliedAlpha<0>(
        interpolationMethodColorSpace, colorComponents1, color1Multiplier, colorComponents2,
        color2Multiplier);
      auto interpolatedComponent2 = InterpolateComponentUsingUnpremultipliedAlpha<1>(
        interpolationMethodColorSpace, colorComponents1, color1Multiplier, colorComponents2,
        color2Multiplier);
      auto interpolatedComponent3 = InterpolateComponentUsingUnpremultipliedAlpha<2>(
        interpolationMethodColorSpace, colorComponents1, color1Multiplier, colorComponents2,
        color2Multiplier);

      return CreateColourTypeByNormalizingComponents<typename InterpolationMethodColourSpace::ColourType>(
        {interpolatedComponent1, interpolatedComponent2, interpolatedComponent3, interpolatedAlpha});
    }
  }

  // MARK: - Addition.

  template <AlphaPremultiplication alphaPremultiplication, typename InterpolationMethodColourSpace>
  typename InterpolationMethodColourSpace::ColourType
    AddColourComponents(InterpolationMethodColourSpace interpolationMethodColorSpace,
                        typename InterpolationMethodColourSpace::ColourType color1,
                        typename InterpolationMethodColourSpace::ColourType color2) noexcept
  {
    // Color addition can utilize the existing interpolation infrastructure by
    // combining two colors at 100% strength each.
    return InterpolateColourComponents<alphaPremultiplication>(interpolationMethodColorSpace, color1, 1.0,
                                                               color2, 1.0);
  }

  /// @brief Mixes @p colour1 and @p colour2, weighted by their multipliers, in @p method's colour space (each
  /// converted to it, carrying missing components forward) and premultiplication.
  /// @see https://drafts.csswg.org/css-color-4/#interpolation
  KRYS_NODISCARD Colour InterpolateColours(const ColourInterpolationMethod &method, const Colour &colour1,
                                           double colour1Multiplier, const Colour &colour2,
                                           double colour2Multiplier) noexcept;
}
