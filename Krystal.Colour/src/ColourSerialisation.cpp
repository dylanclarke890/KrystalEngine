/*
 * Copyright (C) 2020-2021 Apple Inc. All rights reserved.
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

#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Colour/ColourInterpolationMethod.hpp"
#include "Krystal.Colour/ColourNormalization.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Strings/NumberFormatting.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Maths/Extras.hpp"
#include <cmath>

namespace krys
{
  namespace
  {
    void AppendNumericComponent(StringBuilder &builder, float value) noexcept
    {
      if (std::isnan(value))
      {
        builder.Append(u8"none");
        return;
      }

      if (std::isfinite(value))
      {
        FormatCssNumber(builder, value);
        return;
      }

      builder.Append(u8"calc(");
      FormatCssNumber(builder, value);
      builder.Append(u8')');
    }

    enum class HexCase : uint8
    {
      Uppercase,
      Lowercase,
    };

    void AppendHexByte(StringBuilder &builder, uint8 value, HexCase hexCase = HexCase::Uppercase) noexcept
    {
      if (hexCase == HexCase::Lowercase)
      {
        builder.Append(static_cast<char8>(text::UpperNibbleToLowercaseASCIIHexDigit(value)));
        builder.Append(static_cast<char8>(text::LowerNibbleToLowercaseASCIIHexDigit(value)));
      }
      else
      {
        builder.Append(static_cast<char8>(text::UpperNibbleToASCIIHexDigit(value)));
        builder.Append(static_cast<char8>(text::LowerNibbleToASCIIHexDigit(value)));
      }
    }

    /// @brief Appends " / <alpha>" unless the alpha is (essentially) opaque, then the closing parenthesis.
    void AppendAlphaAndClose(StringBuilder &builder, float alpha) noexcept
    {
      if (!AreEssentiallyEqual(alpha, 1.0f))
      {
        builder.Append(u8" / ");
        AppendNumericComponent(builder, alpha);
      }

      builder.Append(u8')');
    }

    template <typename ColourType>
    KRYS_NODISCARD utf8_string SerialisationUsingColorFunction(const ColourType &colour) noexcept
    {
      static_assert(SameType<typename ColourType::ComponentType, float>);

      auto [c1, c2, c3, alpha] = colour.Unresolved();

      StringBuilder builder;
      builder.Append(u8"color(");
      builder.Append(CssName(ColourSpaceFor<ColourType>));
      builder.Append(u8' ');
      AppendNumericComponent(builder, c1);
      builder.Append(u8' ');
      AppendNumericComponent(builder, c2);
      builder.Append(u8' ');
      AppendNumericComponent(builder, c3);
      AppendAlphaAndClose(builder, alpha);
      return krys::move(builder).ToString();
    }

    KRYS_NODISCARD utf8_string SerialisationUsingColorFunction(const SRGBA<uint8> &colour) noexcept
    {
      return SerialisationUsingColorFunction(ConvertColour<SRGBA<float>>(colour));
    }

    template <typename ColourType>
    KRYS_NODISCARD utf8_string SerialisationOfLabLikeColoursForCss(const ColourType &colour) noexcept
    {
      static_assert(SameType<typename ColourType::ComponentType, float>);

      // https://www.w3.org/TR/css-color-4/#serializing-lab-lch
      auto [c1, c2, c3, alpha] = colour.Unresolved();

      StringBuilder builder;
      builder.Append(CssName(ColourSpaceFor<ColourType>));
      builder.Append(u8'(');
      AppendNumericComponent(builder, c1);
      builder.Append(u8' ');
      AppendNumericComponent(builder, c2);
      builder.Append(u8' ');
      AppendNumericComponent(builder, c3);
      AppendAlphaAndClose(builder, alpha);
      return krys::move(builder).ToString();
    }

    template <typename ColourType>
    KRYS_NODISCARD utf8_string SerialisationOfLCHLikeColoursForCss(const ColourType &colour) noexcept
    {
      static_assert(SameType<typename ColourType::ComponentType, float>);

      // https://www.w3.org/TR/css-color-4/#serializing-lab-lch

      // NOTE: It is unclear whether normalizing the hue component for serialization is required. The question
      // has been raised with the editors as https://github.com/w3c/csswg-drafts/issues/7782.

      auto [c1, c2, c3, alpha] = colour.Unresolved();

      StringBuilder builder;
      builder.Append(CssName(ColourSpaceFor<ColourType>));
      builder.Append(u8'(');
      AppendNumericComponent(builder, c1);
      builder.Append(u8' ');
      AppendNumericComponent(builder, c2);
      builder.Append(u8' ');
      AppendNumericComponent(builder, NormalizeHue(c3));
      AppendAlphaAndClose(builder, alpha);
      return krys::move(builder).ToString();
    }

    // MARK: SRGBA<uint8> overloads

    KRYS_NODISCARD char8 DecimalDigit(uint32 number) noexcept
    {
      krys_debug_assert(number < 10);
      return static_cast<char8>(u8'0' + number);
    }

    KRYS_NODISCARD Array<char8, 4> FractionDigitsForFractionalAlphaValue(uint8 alpha) noexcept
    {
      krys_debug_assert(alpha > 0);
      krys_debug_assert(alpha < 0xFF);

      if (((alpha * 100 + 0x7F) / 0xFF * 0xFF + 50) / 100 != alpha)
      {
        return {{DecimalDigit(alpha * 10 / 0xFF % 10), DecimalDigit(alpha * 100 / 0xFF % 10),
                 DecimalDigit((alpha * 1'000 + 0x7F) / 0xFF % 10), u8'\0'}};
      }

      if (uint32 thirdDigit = (alpha * 100 + 0x7F) / 0xFF % 10)
      {
        return {{DecimalDigit(alpha * 10 / 0xFF), DecimalDigit(thirdDigit), u8'\0', u8'\0'}};
      }

      return {{DecimalDigit((alpha * 10 + 0x7F) / 0xFF), u8'\0', u8'\0', u8'\0'}};
    }

    KRYS_NODISCARD utf8_string SerialisationForCss(SRGBA<uint8> colour,
                                                   bool useColorFunctionSerialisation) noexcept
    {
      if (useColorFunctionSerialisation)
      {
        return SerialisationUsingColorFunction(colour);
      }

      auto [red, green, blue, alpha] = colour.Resolved();

      StringBuilder builder;
      builder.Append(alpha == 0xFF ? u8"rgb(" : u8"rgba(");
      builder.Append(red);
      builder.Append(u8", ");
      builder.Append(green);
      builder.Append(u8", ");
      builder.Append(blue);

      switch (alpha)
      {
        case 0:
        {
          builder.Append(u8", 0)");
          break;
        }
        case 0xFF:
        {
          builder.Append(u8')');
          break;
        }
        default:
        {
          builder.Append(u8", 0.");
          builder.Append(FractionDigitsForFractionalAlphaValue(alpha).data());
          builder.Append(u8')');
          break;
        }
      }

      return krys::move(builder).ToString();
    }

    KRYS_NODISCARD utf8_string SerialisationForHtml(SRGBA<uint8> colour,
                                                    bool useColorFunctionSerialisation) noexcept
    {
      if (useColorFunctionSerialisation)
      {
        return SerialisationUsingColorFunction(colour);
      }

      auto [red, green, blue, alpha] = colour.Resolved();
      if (alpha == 0xFF)
      {
        StringBuilder builder;
        builder.Append(u8"#");
        AppendHexByte(builder, red, HexCase::Lowercase);
        AppendHexByte(builder, green, HexCase::Lowercase);
        AppendHexByte(builder, blue, HexCase::Lowercase);
        return krys::move(builder).ToString();
      }

      return SerialisationForCss(Colour {colour});
    }

    KRYS_NODISCARD utf8_string SerialisationForRenderTreeAsText(SRGBA<uint8> colour,
                                                                bool useColorFunctionSerialisation) noexcept
    {
      if (useColorFunctionSerialisation)
      {
        return SerialisationUsingColorFunction(colour);
      }

      auto [red, green, blue, alpha] = colour.Resolved();

      StringBuilder builder;
      builder.Append(u8"#");
      AppendHexByte(builder, red);
      AppendHexByte(builder, green);
      AppendHexByte(builder, blue);
      if (alpha < 0xFF)
      {
        AppendHexByte(builder, alpha);
      }

      return krys::move(builder).ToString();
    }

    // MARK: SRGBA<float> overloads

    KRYS_NODISCARD utf8_string SerialisationForCss(const SRGBA<float> &colour,
                                                   bool useColorFunctionSerialisation) noexcept
    {
      if (useColorFunctionSerialisation)
      {
        return SerialisationUsingColorFunction(colour);
      }

      return SerialisationForCss(ConvertColour<SRGBA<uint8>>(colour), false);
    }

    KRYS_NODISCARD utf8_string SerialisationForHtml(const SRGBA<float> &colour,
                                                    bool useColorFunctionSerialisation) noexcept
    {
      if (useColorFunctionSerialisation)
      {
        return SerialisationUsingColorFunction(colour);
      }

      return SerialisationForHtml(ConvertColour<SRGBA<uint8>>(colour), false);
    }

    KRYS_NODISCARD utf8_string SerialisationForRenderTreeAsText(const SRGBA<float> &colour,
                                                                bool useColorFunctionSerialisation) noexcept
    {
      return SerialisationForCss(colour, useColorFunctionSerialisation);
    }

    // MARK: Colour types always serialised with color()

    // A98RGB, DisplayP3, ExtendedA98RGB, ExtendedDisplayP3, ExtendedLinearDisplayP3, ExtendedLinearSRGBA,
    // ExtendedProPhotoRGB, ExtendedRec2020, ExtendedSRGBA, LinearDisplayP3, LinearSRGBA, ProPhotoRGB,
    // Rec2020, XYZA<D50> and XYZA<D65> serialise with color() in every context.
    template <typename ColourType>
    concept SerialisedUsingColorFunction =
      SameAsAnyOf<ColourType, A98RGB<float>, DisplayP3<float>, ExtendedA98RGB<float>,
                  ExtendedDisplayP3<float>, ExtendedLinearDisplayP3<float>, ExtendedLinearSRGBA<float>,
                  ExtendedProPhotoRGB<float>, ExtendedRec2020<float>, ExtendedSRGBA<float>,
                  LinearDisplayP3<float>, LinearSRGBA<float>, ProPhotoRGB<float>, Rec2020<float>,
                  XYZA<float, WhitePoint::D50>, XYZA<float, WhitePoint::D65>>;

    template <SerialisedUsingColorFunction ColourType>
    KRYS_NODISCARD utf8_string SerialisationForCss(const ColourType &colour, bool) noexcept
    {
      return SerialisationUsingColorFunction(colour);
    }

    template <SerialisedUsingColorFunction ColourType>
    KRYS_NODISCARD utf8_string SerialisationForHtml(const ColourType &colour, bool) noexcept
    {
      return SerialisationUsingColorFunction(colour);
    }

    template <SerialisedUsingColorFunction ColourType>
    KRYS_NODISCARD utf8_string SerialisationForRenderTreeAsText(const ColourType &colour, bool) noexcept
    {
      return SerialisationUsingColorFunction(colour);
    }

    // MARK: HSLA<float> and HWBA<float> overloads

    template <typename ColourType>
    concept SerialisedAsLegacyRGB = SameAsAnyOf<ColourType, HSLA<float>, HWBA<float>>;

    template <SerialisedAsLegacyRGB ColourType>
    KRYS_NODISCARD utf8_string SerialisationForCss(const ColourType &colour,
                                                   bool useColorFunctionSerialisation) noexcept
    {
      // FIXME: The spec is not completely clear on whether missing components should be
      // carried forward here, but it seems like people are leaning toward thinking they
      // should be. See https://github.com/w3c/csswg-drafts/issues/10254.

      if (useColorFunctionSerialisation)
      {
        return SerialisationUsingColorFunction(
          ConvertColourCarryingForwardMissing<ExtendedSRGBA<float>>(colour));
      }

      return SerialisationForCss(ConvertColour<SRGBA<uint8>>(colour), false);
    }

    template <SerialisedAsLegacyRGB ColourType>
    KRYS_NODISCARD utf8_string SerialisationForHtml(const ColourType &colour,
                                                    bool useColorFunctionSerialisation) noexcept
    {
      return SerialisationForHtml(ConvertColour<SRGBA<uint8>>(colour), useColorFunctionSerialisation);
    }

    template <SerialisedAsLegacyRGB ColourType>
    KRYS_NODISCARD utf8_string SerialisationForRenderTreeAsText(const ColourType &colour,
                                                                bool useColorFunctionSerialisation) noexcept
    {
      return SerialisationForRenderTreeAsText(ConvertColour<SRGBA<uint8>>(colour),
                                              useColorFunctionSerialisation);
    }

    // MARK: Lab<float>, LCHA<float>, OKLab<float> and OKLCHA<float> overloads

    template <typename ColourType>
    concept SerialisedAsLabLike = SameAsAnyOf<ColourType, Lab<float>, OKLab<float>>;

    template <typename ColourType>
    concept SerialisedAsLCHLike = SameAsAnyOf<ColourType, LCHA<float>, OKLCHA<float>>;

    template <typename ColourType>
    concept SerialisedWithOwnFunction = SerialisedAsLabLike<ColourType> || SerialisedAsLCHLike<ColourType>;

    template <SerialisedWithOwnFunction ColourType>
    KRYS_NODISCARD utf8_string SerialisationForCss(const ColourType &colour, bool) noexcept
    {
      if constexpr (SerialisedAsLabLike<ColourType>)
      {
        return SerialisationOfLabLikeColoursForCss(colour);
      }
      else
      {
        return SerialisationOfLCHLikeColoursForCss(colour);
      }
    }

    template <SerialisedWithOwnFunction ColourType>
    KRYS_NODISCARD utf8_string SerialisationForHtml(const ColourType &colour,
                                                    bool useColorFunctionSerialisation) noexcept
    {
      return SerialisationForCss(colour, useColorFunctionSerialisation);
    }

    template <SerialisedWithOwnFunction ColourType>
    KRYS_NODISCARD utf8_string SerialisationForRenderTreeAsText(const ColourType &colour,
                                                                bool useColorFunctionSerialisation) noexcept
    {
      return SerialisationForCss(colour, useColorFunctionSerialisation);
    }
  }

  utf8_string SerialisationForCss(const Colour &colour) noexcept
  {
    return colour.CallOnUnderlyingType(
      [&](const auto &underlyingColour)
      { return SerialisationForCss(underlyingColour, colour.UsesColorFunctionSerialisation()); });
  }

  utf8_string SerialisationForHtml(const Colour &colour) noexcept
  {
    return colour.CallOnUnderlyingType(
      [&](const auto &underlyingColour)
      { return SerialisationForHtml(underlyingColour, colour.UsesColorFunctionSerialisation()); });
  }

  utf8_string SerialisationForRenderTreeAsText(const Colour &colour) noexcept
  {
    return colour.CallOnUnderlyingType(
      [&](const auto &underlyingColour)
      {
        return SerialisationForRenderTreeAsText(underlyingColour, colour.UsesColorFunctionSerialisation());
      });
  }

  utf8_stringview CssName(ColourSpace colourSpace) noexcept
  {
    switch (colourSpace)
    {
      case ColourSpace::A98RGB:
      case ColourSpace::ExtendedA98RGB:
      {
        return u8"a98-rgb";
      }
      case ColourSpace::DisplayP3:
      case ColourSpace::ExtendedDisplayP3:
      {
        return u8"display-p3";
      }
      case ColourSpace::HSL:
      {
        return u8"hsl";
      }
      case ColourSpace::HWB:
      {
        return u8"hwb";
      }
      case ColourSpace::LCH:
      {
        return u8"lch";
      }
      case ColourSpace::Lab:
      {
        return u8"lab";
      }
      case ColourSpace::LinearDisplayP3:
      case ColourSpace::ExtendedLinearDisplayP3:
      {
        return u8"display-p3-linear";
      }
      case ColourSpace::LinearSRGB:
      case ColourSpace::ExtendedLinearSRGB:
      {
        return u8"srgb-linear";
      }
      case ColourSpace::OKLCH:
      {
        return u8"oklch";
      }
      case ColourSpace::OKLab:
      {
        return u8"oklab";
      }
      case ColourSpace::ProPhotoRGB:
      case ColourSpace::ExtendedProPhotoRGB:
      {
        return u8"prophoto-rgb";
      }
      case ColourSpace::Rec2020:
      case ColourSpace::ExtendedRec2020:
      {
        return u8"rec2020";
      }
      case ColourSpace::SRGB:
      case ColourSpace::ExtendedSRGB:
      {
        return u8"srgb";
      }
      case ColourSpace::XYZ_D50:
      {
        return u8"xyz-d50";
      }
      case ColourSpace::XYZ_D65:
      {
        return u8"xyz-d65";
      }
    }

    krys_unreachable();
  }

  utf8_stringview CssName(ColourInterpolationColourSpace colourSpace) noexcept
  {
    switch (colourSpace)
    {
      case ColourInterpolationColourSpace::HSL:             return u8"hsl";
      case ColourInterpolationColourSpace::HWB:             return u8"hwb";
      case ColourInterpolationColourSpace::LCH:             return u8"lch";
      case ColourInterpolationColourSpace::Lab:             return u8"lab";
      case ColourInterpolationColourSpace::OKLCH:           return u8"oklch";
      case ColourInterpolationColourSpace::OKLab:           return u8"oklab";
      case ColourInterpolationColourSpace::SRGB:            return u8"srgb";
      case ColourInterpolationColourSpace::SRGBLinear:      return u8"srgb-linear";
      case ColourInterpolationColourSpace::DisplayP3:       return u8"display-p3";
      case ColourInterpolationColourSpace::DisplayP3Linear: return u8"display-p3-linear";
      case ColourInterpolationColourSpace::A98RGB:          return u8"a98-rgb";
      case ColourInterpolationColourSpace::ProPhotoRGB:     return u8"prophoto-rgb";
      case ColourInterpolationColourSpace::Rec2020:         return u8"rec2020";
      case ColourInterpolationColourSpace::XYZD50:          return u8"xyz-d50";
      case ColourInterpolationColourSpace::XYZD65:          return u8"xyz-d65";
    }
    krys_unreachable();
  }

  void SerialisationForCss(StringBuilder &builder, HueInterpolationMethod method) noexcept
  {
    switch (method)
    {
      case HueInterpolationMethod::Shorter:    break;
      case HueInterpolationMethod::Longer:     builder.Append(u8" longer hue"); break;
      case HueInterpolationMethod::Increasing: builder.Append(u8" increasing hue"); break;
      case HueInterpolationMethod::Decreasing: builder.Append(u8" decreasing hue"); break;
    }
  }

  void SerialisationForCss(StringBuilder &builder, const ColourInterpolationMethod &method) noexcept
  {
    krys::SwitchOn(method.ColourSpace,
                   [&]<typename MethodColourSpace>(const MethodColourSpace &colourSpace)
                   {
                     builder.Append(CssName(colourSpace.InterpolationColourSpace));
                     if constexpr (hasHueInterpolationMethod<MethodColourSpace>)
                     {
                       SerialisationForCss(builder, colourSpace.HueInterpolationMethod);
                     }
                   });
  }

  utf8_string SerialisationForCss(const ColourInterpolationMethod &method) noexcept
  {
    StringBuilder builder;
    SerialisationForCss(builder, method);
    return krys::move(builder).ToString();
  }
}
