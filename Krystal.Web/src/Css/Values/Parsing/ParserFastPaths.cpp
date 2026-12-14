// Copyright 2014 The Chromium Authors. All rights reserved.
// Copyright (C) 2016-2022 Apple Inc. All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//    * Redistributions of source code must retain the above copyright
// notice, this list of conditions and the following disclaimer.
//    * Redistributions in binary form must reproduce the above
// copyright notice, this list of conditions and the following disclaimer
// in the documentation and/or other materials provided with the
// distribution.
//    * Neither the name of Google Inc. nor the names of its
// contributors may be used to endorse or promote products derived from
// this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#include "Krystal.Web/Css/Values/Parsing/ParserFastPaths.hpp"
#include "Krystal.Colour/ColourUtilities.hpp"
#include "Krystal.Colour/NamedColours.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/Css/Box/Specified/MarginEdge.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Color/ColorDescriptors.hpp"
#include "Krystal.Web/Css/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Color/Convert/ToColor.hpp"
#include "Krystal.Web/Css/Color/Convert/ToTypedColor.hpp"
#include "Krystal.Web/Css/Color/Specified/Opacity.hpp"
#include "Krystal.Web/Css/Color/Specified/Types/KeywordColor.hpp"
#include "Krystal.Web/Css/CSSOM/ParserIdioms.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/CSSOM/RuleType.hpp"
#include "Krystal.Web/Css/Display/Specified/Display.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontSize.hpp"
#include "Krystal.Web/Css/Position/Specified/InsetEdge.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/Sizing/Specified/PreferredSize.hpp"
#include "Krystal.Web/Css/SVG/Specified/SVGPaint.hpp"
#include "Krystal.Web/Css/SVG/Specified/SVGRadiusComponent.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/UI/Specified/AccentColor.hpp"
#include "Krystal.Web/Css/UI/Specified/CaretColor.hpp"
#include "Krystal.Web/Css/Values/Keywords/GlobalKeyword.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordLookup.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordVariant.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"
#include "Krystal.Web/Css/Values/Units/AngleUnit.hpp"
#include "Krystal.Web/Css/Values/Units/LengthPercentageUnit.hpp"
#include "Krystal.Web/Css/Values/Units/LengthUnit.hpp"
#include "Krystal.Web/Css/Values/Units/UnitTraits.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"
#include <array>
#include <charconv>
#include <cmath>

namespace krys::web::css
{
  Maybe<NumericRange>
    ParserFastPaths::LengthValueRangeForPropertiesSupportingSimpleLengths(PropertyId id) noexcept
  {
    switch (id)
    {
      case PropertyId::FontSize:
      case PropertyId::Height:
      case PropertyId::Width:
      case PropertyId::MinHeight:
      case PropertyId::MinWidth:
      case PropertyId::PaddingBottom:
      case PropertyId::PaddingLeft:
      case PropertyId::PaddingRight:
      case PropertyId::PaddingTop:
      case PropertyId::InlineSize:
      case PropertyId::BlockSize:
      case PropertyId::MinInlineSize:
      case PropertyId::MinBlockSize:
      case PropertyId::PaddingBlockEnd:
      case PropertyId::PaddingBlockStart:
      case PropertyId::PaddingInlineEnd:
      case PropertyId::PaddingInlineStart:
      case PropertyId::R:
      case PropertyId::Rx:
      case PropertyId::Ry:
      case PropertyId::ShapeMargin:
      {
        return NonNegative;
      }
      case PropertyId::Bottom:
      case PropertyId::Cx:
      case PropertyId::Cy:
      case PropertyId::Left:
      case PropertyId::InsetBlockEnd:
      case PropertyId::InsetBlockStart:
      case PropertyId::InsetInlineEnd:
      case PropertyId::InsetInlineStart:
      case PropertyId::MarginBottom:
      case PropertyId::MarginLeft:
      case PropertyId::MarginRight:
      case PropertyId::MarginTop:
      case PropertyId::Right:
      case PropertyId::Top:
      case PropertyId::MarginBlockEnd:
      case PropertyId::MarginBlockStart:
      case PropertyId::MarginInlineEnd:
      case PropertyId::MarginInlineStart:
      case PropertyId::X:
      case PropertyId::Y:
      {
        return All;
      }
      default:
      {
        return null;
      }
    }
  }

  namespace
  {
    template <typename Predicate>
    void SkipWhile(CSSOMStringView &string, Predicate predicate) noexcept
    {
      while (!string.empty() && predicate(string.front()))
      {
        string.remove_prefix(1);
      }
    }

    KRYS_NODISCARD Maybe<double> ParseCSSNumber(CSSOMStringView characters) noexcept
    {
      // A trailing '.' is not allowed in CSS number values.
      if (!characters.empty() && characters.back() == u8'.')
      {
        return null;
      }

      // FIXME: If we don't want to skip over leading spaces, we should use parseDouble, not
      // charactersToDouble.
      SkipWhile(characters, [](char8_t c) { return text::IsASCIIWhitespace(c); });

      auto begin = reinterpret_cast<const char *>(characters.data());
      auto end = begin + characters.size();

      double number = 0;
      auto [ptr, ec] = std::from_chars(begin, end, number);
      if (ec != std::errc {} || ptr == begin || ptr != end)
      {
        return null;
      }

      return number;
    }

    enum class RequireUnits : bool
    {
      No,
      Yes,
    };

    KRYS_NODISCARD bool ParseSimpleAngle(CSSOMStringView characters, RequireUnits requireUnits,
                                         AngleUnit &unit, double &number) noexcept
    {
      // "0deg" or "1rad"
      if (characters.size() >= 4)
      {
        auto size = characters.size();
        if (text::IsASCIICaselessEqual(characters[size - 3], 'd')
            && text::IsASCIICaselessEqual(characters[size - 2], 'e')
            && text::IsASCIICaselessEqual(characters[size - 1], 'g'))
        {
          characters.remove_suffix(3);
          unit = AngleUnit::Deg;
        }
        else if (text::IsASCIICaselessEqual(characters[size - 3], 'r')
                 && text::IsASCIICaselessEqual(characters[size - 2], 'a')
                 && text::IsASCIICaselessEqual(characters[size - 1], 'd'))
        {
          characters.remove_suffix(3);
          unit = AngleUnit::Rad;
        }
        else if (requireUnits == RequireUnits::Yes)
        {
          return false;
        }
      }
      else
      {
        if (requireUnits == RequireUnits::Yes || characters.empty())
        {
          return false;
        }

        unit = AngleUnit::Deg;
      }

      auto parsedNumber = ParseCSSNumber(characters);
      number = parsedNumber.value_or(0);
      return parsedNumber.has_value();
    }

    KRYS_NODISCARD bool ParseSimpleLength(CSSOMStringView characters, UnitType &unit, double &number) noexcept
    {
      if (characters.size() > 2 && text::IsASCIICaselessEqual(characters[characters.size() - 2], 'p')
          && text::IsASCIICaselessEqual(characters[characters.size() - 1], 'x'))
      {
        characters.remove_suffix(2);
        unit = UnitType::px;
      }
      else if (!characters.empty() && characters.back() == u8'%')
      {
        characters.remove_suffix(1);
        unit = UnitType::Percentage;
      }

      auto parsedNumber = ParseCSSNumber(characters);
      number = parsedNumber.value_or(0);
      return parsedNumber.has_value();
    }

    KRYS_NODISCARD bool ParseSimpleNumberOrPercentageDividedBy100(CSSOMStringView characters,
                                                                  double &number) noexcept
    {
      bool isPercentage = false;
      if (!characters.empty() && characters.back() == u8'%')
      {
        characters.remove_suffix(1);
        isPercentage = true;
      }

      auto parsedNumber = ParseCSSNumber(characters);
      if (!parsedNumber)
      {
        return false;
      }

      number = *parsedNumber;
      if (std::isinf(number))
      {
        return false;
      }

      if (isPercentage)
      {
        number /= 100.0;
      }

      return true;
    }

    /// @brief Returns the number of characters which form a valid double and are terminated by the given
    /// terminator character.
    KRYS_NODISCARD size_t CheckForValidDouble(CSSOMStringView string, char8_t terminator) noexcept
    {
      if (string.empty())
      {
        return 0;
      }

      Maybe<size_t> decimalMarkOffset;
      size_t processedLength = 0;

      for (size_t i = 0; i < string.size(); ++i)
      {
        if (string[i] == terminator)
        {
          processedLength = i;
          break;
        }

        if (!text::IsASCIIDigit(string[i]))
        {
          if (!decimalMarkOffset && string[i] == u8'.')
          {
            decimalMarkOffset = i;
          }
          else
          {
            return 0;
          }
        }
      }

      // CSS disallows a period without a subsequent digit.
      if (decimalMarkOffset && *decimalMarkOffset == processedLength - 1)
      {
        return 0;
      }

      return processedLength;
    }

    /// @brief Returns the number of characters consumed for parsing a valid double terminated by the given
    /// terminator character.
    KRYS_NODISCARD size_t ParseDouble(CSSOMStringView string, char8_t terminator, double &value) noexcept
    {
      size_t length = CheckForValidDouble(string, terminator);
      if (!length)
      {
        return 0;
      }

      size_t position = 0;
      double localValue = 0;

      // The consumed characters here are guaranteed to be ASCII digits with or without a decimal mark.
      for (; position < length; ++position)
      {
        if (string[position] == u8'.')
        {
          break;
        }
        localValue = localValue * 10 + string[position] - u8'0';
      }

      if (++position == length)
      {
        value = localValue;
        return length;
      }

      double fraction = 0;
      double scale = 1;

      double maxScale = 1'000'000;
      while (position < length && scale < maxScale)
      {
        fraction = fraction * 10 + string[position++] - u8'0';
        scale *= 10;
      }

      value = localValue + fraction / scale;
      return length;
    }

    KRYS_NODISCARD Maybe<uint8> ParseColorIntOrPercentage(CSSOMStringView &string,
                                                          Maybe<char8_t> consumableTerminator,
                                                          UnitType &expectedUnitType) noexcept
    {
      auto current = string;
      double localValue = 0;
      bool negative = false;
      SkipWhile(current, [](char8_t c) { return text::IsASCIIWhitespace(c); });

      if (SkipExactly(current, u8'-'))
      {
        negative = true;
      }

      if (current.empty() || !text::IsASCIIDigit(current.front()))
      {
        return null;
      }

      while (!current.empty() && text::IsASCIIDigit(current.front()))
      {
        double newValue = localValue * 10 + current.front() - u8'0';
        current.remove_prefix(1);
        if (newValue >= 255)
        {
          // Clamp values at 255.
          localValue = 255;
          SkipWhile(current, [](char8_t c) { return text::IsASCIIDigit(c); });
          break;
        }
        localValue = newValue;
      }

      if (current.empty())
      {
        return null;
      }

      if (expectedUnitType == UnitType::Number && (current.front() == u8'.' || current.front() == u8'%'))
      {
        return null;
      }

      if (current.front() == u8'.')
      {
        // We already parsed the integral part, try to parse
        // the fraction part of the percentage value.
        double percentage = 0;
        size_t numCharactersParsed = ParseDouble(current, u8'%', percentage);
        if (!numCharactersParsed)
        {
          return null;
        }
        current.remove_prefix(numCharactersParsed);
        if (current.front() != u8'%')
        {
          return null;
        }
        localValue += percentage;
      }

      if (expectedUnitType == UnitType::Percentage && current.front() != u8'%')
      {
        return null;
      }

      if (SkipExactly(current, u8'%'))
      {
        expectedUnitType = UnitType::Percentage;
        localValue = localValue / 100.0 * 255.0;
        // Clamp values at 255 for percentages over 100%
        if (localValue > 255)
        {
          localValue = 255;
        }
      }
      else
      {
        expectedUnitType = UnitType::Number;
      }

      SkipWhile(current, [](char8_t c) { return text::IsASCIIWhitespace(c); });

      if (consumableTerminator && !SkipExactly(current, *consumableTerminator))
      {
        return null;
      }

      string = current;

      // Clamp negative values at zero.
      krys_debug_assert(localValue <= 255);
      return negative ? uint8 {0} : ConvertPrescaledSRGBAFloatToSRGBAByte(static_cast<float>(localValue));
    }

    KRYS_NODISCARD bool IsTenthAlpha(CSSOMStringView string) noexcept
    {
      // "0.X"
      if (string.size() == 3 && string[0] == u8'0' && string[1] == u8'.' && text::IsASCIIDigit(string[2]))
      {
        return true;
      }

      // ".X"
      if (string.size() == 2 && string[0] == u8'.' && text::IsASCIIDigit(string[1]))
      {
        return true;
      }

      return false;
    }

    KRYS_NODISCARD Maybe<uint8> ParseRGBAlphaValue(CSSOMStringView &string, char8_t terminator) noexcept
    {
      SkipWhile(string, [](char8_t c) { return text::IsASCIIWhitespace(c); });

      bool negative = false;

      if (SkipExactly(string, u8'-'))
      {
        negative = true;
      }

      size_t length = string.size();
      if (length < 2)
      {
        return null;
      }

      if (string[length - 1] != terminator || !text::IsASCIIDigit(string[length - 2]))
      {
        return null;
      }

      if (string.front() != u8'0' && string.front() != u8'1' && string.front() != u8'.')
      {
        if (CheckForValidDouble(string, terminator))
        {
          string = {};
          return negative ? uint8 {0} : uint8 {255};
        }
        return null;
      }

      if (length == 2 && string.front() != u8'.')
      {
        uint8 result = !negative && string.front() == u8'1' ? 255 : 0;
        string = {};
        return result;
      }

      if (IsTenthAlpha(string.substr(0, length - 1)))
      {
        constexpr std::array<uint8, 10> tenthAlphaValues {0, 26, 51, 77, 102, 128, 153, 179, 204, 230};
        uint8 result = negative ? uint8 {0} : tenthAlphaValues[string[length - 2] - u8'0'];
        string = {};
        return result;
      }

      double alpha = 0;
      if (!ParseDouble(string, terminator, alpha))
      {
        return null;
      }

      string = {};
      return negative ? uint8 {0} : ConvertFloatAlphaTo<uint8>(static_cast<float>(alpha));
    }

    KRYS_NODISCARD bool MightBeRGBA(CSSOMStringView characters) noexcept
    {
      if (characters.size() < 5)
      {
        return false;
      }
      return characters[4] == u8'(' && text::IsASCIICaselessEqual(characters[0], 'r')
             && text::IsASCIICaselessEqual(characters[1], 'g')
             && text::IsASCIICaselessEqual(characters[2], 'b')
             && text::IsASCIICaselessEqual(characters[3], 'a');
    }

    KRYS_NODISCARD bool MightBeRGB(CSSOMStringView characters) noexcept
    {
      if (characters.size() < 4)
      {
        return false;
      }
      return characters[3] == u8'(' && text::IsASCIICaselessEqual(characters[0], 'r')
             && text::IsASCIICaselessEqual(characters[1], 'g')
             && text::IsASCIICaselessEqual(characters[2], 'b');
    }

    KRYS_NODISCARD bool MightBeHSLA(CSSOMStringView characters) noexcept
    {
      if (characters.size() < 5)
      {
        return false;
      }
      return characters[4] == u8'(' && text::IsASCIICaselessEqual(characters[0], 'h')
             && text::IsASCIICaselessEqual(characters[1], 's')
             && text::IsASCIICaselessEqual(characters[2], 'l')
             && text::IsASCIICaselessEqual(characters[3], 'a');
    }

    KRYS_NODISCARD bool MightBeHSL(CSSOMStringView characters) noexcept
    {
      if (characters.size() < 4)
      {
        return false;
      }
      return characters[3] == u8'(' && text::IsASCIICaselessEqual(characters[0], 'h')
             && text::IsASCIICaselessEqual(characters[1], 's')
             && text::IsASCIICaselessEqual(characters[2], 'l');
    }

    KRYS_NODISCARD Maybe<SRGBA<uint8>> FinishParsingHexColor(uint32 value, size_t length) noexcept
    {
      switch (length)
      {
        case 3:
        {
          // #234 converts to #223344.
          auto r = static_cast<uint8>((value & 0x0F00) >> 8);
          auto g = static_cast<uint8>((value & 0x00F0) >> 4);
          auto b = static_cast<uint8>(value & 0x000F);
          return SRGBA<uint8>(static_cast<uint8>(r << 4 | r), static_cast<uint8>(g << 4 | g),
                              static_cast<uint8>(b << 4 | b));
        }
        case 4:
        {
          // #234a converts to #223344aa.
          auto r = static_cast<uint8>((value & 0xF000) >> 12);
          auto g = static_cast<uint8>((value & 0x0F00) >> 8);
          auto b = static_cast<uint8>((value & 0x00F0) >> 4);
          auto a = static_cast<uint8>(value & 0x000F);
          return SRGBA<uint8>(static_cast<uint8>(r << 4 | r), static_cast<uint8>(g << 4 | g),
                              static_cast<uint8>(b << 4 | b), static_cast<uint8>(a << 4 | a));
        }
        case 6:
        {
          return AsSRGBA(packed_colour::ARGB {0xFF'00'00'00 | value});
        }
        case 8:
        {
          return AsSRGBA(packed_colour::RGBA {value});
        }
        default:
        {
          return null;
        }
      }
    }

    KRYS_NODISCARD Maybe<SRGBA<uint8>> ParseHexColorInternal(CSSOMStringView characters) noexcept
    {
      if (characters.size() != 3 && characters.size() != 4 && characters.size() != 6
          && characters.size() != 8)
      {
        return null;
      }

      uint32 value = 0;
      for (auto digit : characters)
      {
        if (!text::IsASCIIHexDigit(digit))
        {
          return null;
        }
        value <<= 4;
        value |= text::ToASCIIHexValue(digit);
      }

      return FinishParsingHexColor(value, characters.size());
    }

    KRYS_NODISCARD Maybe<SRGBA<uint8>> ParseLegacyHSL(CSSOMStringView characters) noexcept
    {
      // Commas only exist in the legacy syntax.
      size_t delimiter = characters.find(u8',');
      if (delimiter == CSSOMStringView::npos)
      {
        return null;
      }

      auto skipWhitespace = [](CSSOMStringView &characters)
      {
        SkipWhile(characters, [](char8_t c) { return IsCSSSpace(c); });
      };

      auto parsePercentageWithOptionalLeadingWhitespace = [&](CSSOMStringView &characters) -> Maybe<double>
      {
        skipWhitespace(characters);

        double value = 0;
        size_t numCharactersParsed = ParseDouble(characters, u8'%', value);
        if (!numCharactersParsed)
        {
          return null;
        }

        characters.remove_prefix(numCharactersParsed);
        if (!SkipExactly(characters, u8'%'))
        {
          return null;
        }

        return value;
      };

      auto skipComma = [](CSSOMStringView &characters)
      {
        return SkipExactly(characters, u8',');
      };

      double hue = 0;
      auto angleChars = characters.substr(0, delimiter);
      auto angleUnit = AngleUnit::Deg;
      if (!ParseSimpleAngle(angleChars, RequireUnits::No, angleUnit, hue))
      {
        return null;
      }

      characters.remove_prefix(delimiter);
      if (!skipComma(characters))
      {
        return null;
      }

      auto saturation = parsePercentageWithOptionalLeadingWhitespace(characters);
      if (!saturation)
      {
        return null;
      }

      if (!skipComma(characters))
      {
        return null;
      }

      auto lightness = parsePercentageWithOptionalLeadingWhitespace(characters);
      if (!lightness)
      {
        return null;
      }

      auto parseAlpha = [&](CSSOMStringView &characters) -> Maybe<double>
      {
        skipWhitespace(characters);

        size_t numCharactersParsed;
        double alpha = 1;
        if ((numCharactersParsed = ParseDouble(characters, u8')', alpha)))
        {
          characters.remove_prefix(numCharactersParsed);
          return alpha;
        }

        if ((numCharactersParsed = ParseDouble(characters, u8'%', alpha)))
        {
          characters.remove_prefix(numCharactersParsed + 1); // Skip the '%'
          return alpha / 100.0;
        }

        return null;
      };

      double alpha = 1.0;
      // Alpha is optional for both hsl() and hsla().
      if (skipComma(characters))
      {
        auto alphaValue = parseAlpha(characters);
        if (!alphaValue)
        {
          return null;
        }

        alpha = *alphaValue;
      }

      skipWhitespace(characters);

      if (characters.empty() || characters.front() != u8')')
      {
        return null;
      }

      auto parsedColor = StyleColorParseType<HSLFunctionLegacy> {
        computed::Angle<> {static_cast<float>(ConvertUnit<AngleUnit::Deg>(hue, angleUnit))},
        computed::Percentage<> {static_cast<float>(*saturation)},
        computed::Percentage<> {static_cast<float>(*lightness)},
        computed::Number<> {static_cast<float>(alpha)},
      };
      auto typedColor = ConvertToTypedColor<HSLFunctionLegacy>(parsedColor, 1.0);
      auto resultColor = ConvertToColor<HSLFunctionLegacy, ColorFunctionForm::Absolute>(typedColor, 0);
      return resultColor.TryGetAsSRGBABytes();
    }

    KRYS_NODISCARD Maybe<SRGBA<uint8>> ParseNumericColor(CSSOMStringView characters,
                                                         const ParserContext &context) noexcept
    {
      if (characters.size() >= 4 && characters.front() == u8'#')
      {
        if (auto hexColor = ParseHexColorInternal(characters.substr(1)))
        {
          return *hexColor;
        }
      }

      if (IsQuirksModeBehavior(context.Mode) && (characters.size() == 3 || characters.size() == 6))
      {
        if (auto hexColor = ParseHexColorInternal(characters))
        {
          return *hexColor;
        }
      }

      if (MightBeRGB(characters) || MightBeRGBA(characters))
      {
        auto expectedUnitType = UnitType::Unknown;
        auto current = MightBeRGBA(characters) ? characters.substr(5) : characters.substr(4);

        // Red and green will both terminate with ','.
        auto red = ParseColorIntOrPercentage(current, u8',', expectedUnitType);
        if (!red)
        {
          return null;
        }
        auto green = ParseColorIntOrPercentage(current, u8',', expectedUnitType);
        if (!green)
        {
          return null;
        }

        // Blue may terminate with ',' or ')', but do not consume either terminator.
        auto blue = ParseColorIntOrPercentage(current, null, expectedUnitType);
        if (!blue)
        {
          return null;
        }
        if (current.empty())
        {
          return null;
        }

        // Finish parsing rgb if no alpha value.
        if (current.front() == u8')')
        {
          current.remove_prefix(1);
          if (!current.empty())
          {
            return null;
          }
          return SRGBA<uint8> {*red, *green, *blue};
        }

        // Parse alpha value if present.
        if (current.front() == u8',')
        {
          current.remove_prefix(1);
          auto alpha = ParseRGBAlphaValue(current, u8')');
          if (!alpha)
          {
            return null;
          }
          if (!current.empty())
          {
            return null;
          }
          return SRGBA<uint8> {*red, *green, *blue, *alpha};
        }

        return null;
      }

      // hsl() and hsla() are synonyms.
      if (MightBeHSLA(characters))
      {
        return ParseLegacyHSL(characters.substr(5));
      }

      if (MightBeHSL(characters))
      {
        return ParseLegacyHSL(characters.substr(4));
      }

      return null;
    }

    KRYS_NODISCARD Maybe<SRGBA<uint8>> ParseNamedColorInternal(CSSOMStringView characters) noexcept
    {
      std::array<char8_t, 64> buffer; // Easily big enough for the longest color name.
      if (characters.size() > buffer.size() - 1)
      {
        return null;
      }

      for (size_t i = 0; i < characters.size(); ++i)
      {
        auto character = characters[i];
        if (!character || !text::IsASCII(character))
        {
          return null;
        }
        buffer[i] = text::ToASCIILower(character);
      }

      return FindNamedColour(utf8_stringview {buffer.data(), characters.size()});
    }
  }

  Maybe<SRGBA<uint8>> ParserFastPaths::ParseSimpleColor(CSSOMStringView string,
                                                        const ParserContext &context) noexcept
  {
    if (auto color = ParseNumericColor(string, context))
    {
      return color;
    }
    return ParseNamedColorInternal(string);
  }

  Maybe<SRGBA<uint8>> ParserFastPaths::ParseHexColor(CSSOMStringView string) noexcept
  {
    return ParseHexColorInternal(string);
  }

  Maybe<SRGBA<uint8>> ParserFastPaths::ParseNamedColor(CSSOMStringView string) noexcept
  {
    return ParseNamedColorInternal(string);
  }

  namespace
  {
    /// @brief A length in pixels or a percentage, as the value @p property's parser makes.
    KRYS_NODISCARD Maybe<Property> CreateSimpleLengthValue(PropertyId property, double number,
                                                           UnitType unit) noexcept
    {
      auto create = [&]<typename T>(std::type_identity<T>)
      {
        auto typedUnit =
          unit == UnitType::Percentage ? LengthPercentageUnit::Percentage : LengthPercentageUnit::Px;
        return Property(property, T {typedUnit, number});
      };

      switch (property)
      {
        case PropertyId::Bottom:
        case PropertyId::InsetBlockEnd:
        case PropertyId::InsetBlockStart:
        case PropertyId::InsetInlineEnd:
        case PropertyId::InsetInlineStart:
        case PropertyId::Left:
        case PropertyId::Right:
        case PropertyId::Top:
        {
          return create(std::type_identity<specified::InsetEdge> {});
        }
        case PropertyId::MarginBlockEnd:
        case PropertyId::MarginBlockStart:
        case PropertyId::MarginBottom:
        case PropertyId::MarginInlineEnd:
        case PropertyId::MarginInlineStart:
        case PropertyId::MarginLeft:
        case PropertyId::MarginRight:
        case PropertyId::MarginTop:
        {
          return create(std::type_identity<specified::MarginEdge> {});
        }
        case PropertyId::PaddingBlockEnd:
        case PropertyId::PaddingBlockStart:
        case PropertyId::PaddingBottom:
        case PropertyId::PaddingInlineEnd:
        case PropertyId::PaddingInlineStart:
        case PropertyId::PaddingLeft:
        case PropertyId::PaddingRight:
        case PropertyId::PaddingTop:
        {
          return create(std::type_identity<specified::LengthPercentage<NonNegative>> {});
        }
        case PropertyId::BlockSize:
        case PropertyId::Height:
        case PropertyId::InlineSize:
        case PropertyId::MinBlockSize:
        case PropertyId::MinHeight:
        case PropertyId::MinInlineSize:
        case PropertyId::MinWidth:
        case PropertyId::Width:
        {
          return create(std::type_identity<specified::PreferredSize> {});
        }
        case PropertyId::Rx:
        case PropertyId::Ry:
        {
          return create(std::type_identity<specified::SVGRadiusComponent> {});
        }
        case PropertyId::R:
        case PropertyId::ShapeMargin:
        {
          return create(std::type_identity<specified::LengthPercentage<NonNegative>> {});
        }
        case PropertyId::Cx:
        case PropertyId::Cy:
        case PropertyId::X:
        case PropertyId::Y:
        {
          return create(std::type_identity<specified::LengthPercentage<All>> {});
        }
        case PropertyId::FontSize:
        {
          auto typedUnit =
            unit == UnitType::Percentage ? LengthPercentageUnit::Percentage : LengthPercentageUnit::Px;
          return Property(property,
                          specified::FontSize {specified::LengthPercentage<NonNegative> {typedUnit, number}});
        }
        default:
        {
          krys_debug_assert(false);
          return null;
        }
      }
    }

    KRYS_NODISCARD Maybe<Property> ParseSimpleLengthValue(PropertyId property, CSSOMStringView string,
                                                          ParserMode parserMode,
                                                          NumericRange valueRange) noexcept
    {
      krys_debug_assert(!string.empty());

      double number;
      auto unit = UnitType::Number;
      if (!ParseSimpleLength(string, unit, number))
      {
        return null;
      }

      if (unit == UnitType::Number)
      {
        if (number && parserMode != ParserMode::SVGAttribute)
        {
          return null;
        }

        unit = UnitType::px;
      }

      if (number < valueRange.Min || number > valueRange.Max)
      {
        return null;
      }

      if (std::isinf(number))
      {
        return null;
      }

      return CreateSimpleLengthValue(property, number, unit);
    }

    KRYS_NODISCARD Maybe<specified::Color> ParseColorRaw(CSSOMStringView string,
                                                         const ParserContext &context) noexcept
    {
      krys_debug_assert(!string.empty());

      auto keywordId = KeywordIdFromName(string);
      if (specified::IsColorKeyword(keywordId))
      {
        if (!parse_property::IsColorKeywordAllowed(keywordId, context))
        {
          return null;
        }

        return specified::Color {specified::KeywordColor {keywordId}};
      }

      if (auto color = ParseNumericColor(string, context))
      {
        return specified::Color {specified::ResolvedColor {*color}};
      }

      return null;
    }

    KRYS_NODISCARD Maybe<Property> ParseColor(PropertyId property, CSSOMStringView string,
                                              const ParserContext &context) noexcept
    {
      if (auto color = ParseColorRaw(string, context))
      {
        return Property(property, krys::move(*color));
      }
      return null;
    }

    KRYS_NODISCARD bool IsUniversalKeyword(CSSOMStringView string) noexcept
    {
      // These keywords can be used for all properties.
      return text::IsASCIICaselessEqual(string, CSSOMStringView {u8"initial"})
             || text::IsASCIICaselessEqual(string, CSSOMStringView {u8"inherit"})
             || text::IsASCIICaselessEqual(string, CSSOMStringView {u8"unset"})
             || text::IsASCIICaselessEqual(string, CSSOMStringView {u8"revert"})
             || text::IsASCIICaselessEqual(string, CSSOMStringView {u8"revert-layer"});
    }

    KRYS_NODISCARD Maybe<Property> ParseKeywordValue(PropertyId property, CSSOMStringView string,
                                                     PropertyParserState &state) noexcept
    {
      krys_debug_assert(!string.empty());

      if (!PropertyParsing::IsStylePropertyEligibleForKeywordFastPath(property))
      {
        // All properties, including non-keyword properties, accept the CSS-wide keywords.
        if (!IsUniversalKeyword(string))
        {
          return null;
        }

        // Leave shorthands to parse CSS-wide keywords using PropertyParser.
        if (ShorthandForProperty(property).Size())
        {
          return null;
        }
      }

      auto keywordId = KeywordIdFromName(string);
      if (keywordId == KeywordId::Invalid)
      {
        return null;
      }

      if (auto keyword = FromKeywordId<GlobalKeyword>(keywordId))
      {
        return Property(property, *keyword);
      }

      if (PropertyParsing::IsKeywordValidForStyleProperty(property, keywordId, state))
      {
        // Null for a property whose keywords mix with other values, which is left to its parser.
        return PropertyParsing::CreateKeywordProperty(property, keywordId);
      }

      return null;
    }

    /// @brief Takes the text of an argument from the start of @p buffer, up to the delimiter that @p isLast
    /// makes a `)`.
    KRYS_NODISCARD Maybe<CSSOMStringView> TakeTransformArgument(CSSOMStringView &buffer, bool isLast) noexcept
    {
      auto delimiter = buffer.find(isLast ? u8')' : u8',');
      if (delimiter == CSSOMStringView::npos)
      {
        return null;
      }
      auto argument = buffer.substr(0, delimiter);
      buffer.remove_prefix(delimiter + 1);
      return argument;
    }

    /// @brief A length in pixels or a percentage.
    KRYS_NODISCARD Maybe<specified::LengthPercentage<>>
      ParseTransformLengthPercentageArgument(CSSOMStringView &buffer, bool isLast) noexcept
    {
      auto argument = TakeTransformArgument(buffer, isLast);
      auto unit = UnitType::Number;
      double number;
      if (!argument || !ParseSimpleLength(*argument, unit, number) || (unit == UnitType::Number && number))
      {
        return null;
      }
      return specified::LengthPercentage<> {
        unit == UnitType::Percentage ? LengthPercentageUnit::Percentage : LengthPercentageUnit::Px, number};
    }

    /// @brief A length in pixels.
    KRYS_NODISCARD Maybe<specified::Length<>> ParseTransformLengthArgument(CSSOMStringView &buffer) noexcept
    {
      auto length = ParseTransformLengthPercentageArgument(buffer, true);
      auto literal = length ? length->GetLiteral() : null;
      if (!literal || literal->Unit == LengthPercentageUnit::Percentage)
      {
        return null;
      }
      return specified::Length<> {LengthUnit::Px, literal->Value};
    }

    KRYS_NODISCARD Maybe<specified::Angle<>> ParseTransformAngleArgument(CSSOMStringView &buffer) noexcept
    {
      auto argument = TakeTransformArgument(buffer, true);
      auto angleUnit = AngleUnit::Deg;
      double number;
      if (!argument || !ParseSimpleAngle(*argument, RequireUnits::Yes, angleUnit, number))
      {
        return null;
      }
      return specified::Angle<> {angleUnit, number};
    }

    template <typename T, size_t N>
    KRYS_NODISCARD Maybe<CommaSeparated<Array<T, N>>>
      ParseTransformNumberArguments(CSSOMStringView &buffer) noexcept
    {
      std::array<double, N> numbers;
      for (size_t i = 0uz; i < N; ++i)
      {
        auto argument = TakeTransformArgument(buffer, i == N - 1uz);
        auto number = argument ? ParseCSSNumber(*argument) : null;
        if (!number)
        {
          return null;
        }
        numbers[i] = *number;
      }
      return [&]<size_t... Is>(std::index_sequence<Is...>)
      {
        return CommaSeparated<Array<T, N>> {T {specified::Number<>::Literal {numbers[Is]}}...};
      }(std::make_index_sequence<N> {});
    }

    /// @brief Whether `buffer` starts with `prefix`, ignoring ASCII case. `prefix` must be lowercase.
    KRYS_NODISCARD bool StartsWithLettersIgnoringASCIICase(CSSOMStringView buffer,
                                                           CSSOMStringView prefix) noexcept
    {
      return buffer.size() >= prefix.size()
             && text::IsASCIICaselessEqual(buffer.substr(0, prefix.size()), prefix);
    }

    KRYS_NODISCARD Maybe<specified::TransformFunction>
      ParseSimpleTransformFunction(CSSOMStringView &buffer) noexcept
    {
      // Also guarantees indexes up to buffer[8] are safe to access below.
      constexpr auto shortestValidTransformStringLength = 9uz; // "rotate(0)"
      if (buffer.size() < shortestValidTransformStringLength)
      {
        return null;
      }

      if (StartsWithLettersIgnoringASCIICase(buffer, u8"translate"))
      {
        // Also guarantees indexes up to buffer[11] are safe to access below.
        constexpr auto shortestValidTranslateStringLength = 12uz; // "translate(0)"
        if (buffer.size() < shortestValidTranslateStringLength)
        {
          return null;
        }

        auto c9 = text::ToASCIILower(buffer[9]);
        if (c9 == u8'(')
        {
          buffer.remove_prefix(10uz);
          auto x = ParseTransformLengthPercentageArgument(buffer, false);
          auto y = x ? ParseTransformLengthPercentageArgument(buffer, true) : null;
          if (!y)
          {
            return null;
          }
          // As the full parser leaves it out.
          if (y->IsKnownZero())
          {
            return specified::TranslateFunction {{{krys::move(*x), null}}};
          }
          return specified::TranslateFunction {{{krys::move(*x), krys::move(y)}}};
        }
        if (c9 == u8'3' && text::ToASCIILower(buffer[10]) == u8'd' && buffer[11] == u8'(')
        {
          buffer.remove_prefix(12uz);
          auto x = ParseTransformLengthPercentageArgument(buffer, false);
          auto y = x ? ParseTransformLengthPercentageArgument(buffer, false) : null;
          auto z = y ? ParseTransformLengthArgument(buffer) : null;
          if (!z)
          {
            return null;
          }
          return specified::Translate3DFunction {{{krys::move(*x), krys::move(*y), krys::move(*z)}}};
        }
        if (buffer[10] != u8'(')
        {
          return null;
        }
        buffer.remove_prefix(11uz);
        if (c9 == u8'z')
        {
          auto z = ParseTransformLengthArgument(buffer);
          return z ? Maybe<specified::TransformFunction> {specified::TranslateZFunction {krys::move(*z)}}
                   : null;
        }
        if (c9 != u8'x' && c9 != u8'y')
        {
          return null;
        }
        auto length = ParseTransformLengthPercentageArgument(buffer, true);
        if (!length)
        {
          return null;
        }
        if (c9 == u8'x')
        {
          return specified::TranslateXFunction {krys::move(*length)};
        }
        return specified::TranslateYFunction {krys::move(*length)};
      }

      if (StartsWithLettersIgnoringASCIICase(buffer, u8"matrix3d("))
      {
        buffer.remove_prefix(9);
        auto numbers = ParseTransformNumberArguments<specified::Number<>, 16uz>(buffer);
        if (!numbers)
        {
          return null;
        }

        return specified::Matrix3DFunction {krys::move(*numbers)};
      }

      if (StartsWithLettersIgnoringASCIICase(buffer, u8"scale3d("))
      {
        buffer.remove_prefix(8);
        auto factors = ParseTransformNumberArguments<specified::ScaleFactor, 3uz>(buffer);
        if (!factors)
        {
          return null;
        }

        return specified::Scale3DFunction {krys::move(*factors)};
      }

      if (StartsWithLettersIgnoringASCIICase(buffer, u8"rotate"))
      {
        bool isRotateZ = text::ToASCIILower(buffer[6]) == u8'z' && buffer[7] == u8'(';
        if (!isRotateZ && buffer[6] != u8'(')
        {
          return null;
        }

        buffer.remove_prefix(isRotateZ ? 8uz : 7uz);
        auto angle = ParseTransformAngleArgument(buffer);
        if (!angle)
        {
          return null;
        }

        if (isRotateZ)
        {
          return specified::RotateZFunction {krys::move(*angle)};
        }
        return specified::RotateFunction {krys::move(*angle)};
      }

      return null;
    }

    KRYS_NODISCARD Maybe<Property> ParseSimpleTransform(CSSOMStringView buffer) noexcept
    {
      krys_debug_assert(!buffer.empty());

      specified::TransformList list;
      while (!buffer.empty())
      {
        SkipWhile(buffer, [](char8_t c) { return IsCSSSpace(c); });
        if (buffer.empty())
        {
          break;
        }

        auto function = ParseSimpleTransformFunction(buffer);
        if (!function)
        {
          return null;
        }

        list->push_back(krys::move(*function));
      }

      if (list.empty())
      {
        return null;
      }

      return Property(PropertyId::Transform, specified::Transform {krys::move(list)});
    }

    KRYS_NODISCARD Maybe<Property> ParseDisplay(CSSOMStringView string) noexcept
    {
      krys_debug_assert(!string.empty());

      auto keywordId = KeywordIdFromName(string);
      switch (keywordId)
      {
        case KeywordId::None:
        // <display-outside>
        case KeywordId::Block:
        case KeywordId::Inline:
        // <display-inside> (except for KeywordId::Flow since it becomes "block")
        case KeywordId::Flex:
        case KeywordId::FlowRoot:
        case KeywordId::Grid:
        case KeywordId::Table:
        // <display-internal>
        case KeywordId::TableCaption:
        case KeywordId::TableCell:
        case KeywordId::TableColumnGroup:
        case KeywordId::TableColumn:
        case KeywordId::TableHeaderGroup:
        case KeywordId::TableFooterGroup:
        case KeywordId::TableRow:
        case KeywordId::TableRowGroup:
        // <display-legacy>
        case KeywordId::InlineBlock:
        case KeywordId::InlineFlex:
        case KeywordId::InlineGrid:
        case KeywordId::InlineTable:
        // No layout support for the full <display-listitem> syntax, so treat it as <display-legacy>
        case KeywordId::ListItem:
        {
          auto keyword = FromKeywordId<specified::DisplayKeyword>(keywordId);
          return keyword ? Maybe<Property> {Property(PropertyId::Display, specified::Display {*keyword})}
                         : null;
        }
        default:
        {
          if (auto keyword = FromKeywordId<GlobalKeyword>(keywordId))
          {
            return Property(PropertyId::Display, *keyword);
          }

          return null;
        }
      }
    }

    KRYS_NODISCARD Maybe<Property> ParseOpacity(CSSOMStringView string) noexcept
    {
      double number;
      if (!ParseSimpleNumberOrPercentageDividedBy100(string, number))
      {
        return null;
      }

      return Property(PropertyId::Opacity, specified::Opacity {specified::Number<> {number}});
    }

    KRYS_NODISCARD Maybe<Property> ParseColorWithAuto(PropertyId property, CSSOMStringView string,
                                                      const ParserContext &context) noexcept
    {
      krys_debug_assert(!string.empty());

      auto create = [&]<typename T>(T value) -> Property
      {
        if (property == PropertyId::AccentColor)
        {
          return Property(property, specified::AccentColor {krys::move(value)});
        }
        return Property(property, specified::CaretColor {krys::move(value)});
      };

      if (KeywordIdFromName(string) == KeywordId::Auto)
      {
        return create(keywords::Auto {});
      }

      if (auto color = ParseColorRaw(string, context))
      {
        return create(krys::move(*color));
      }
      return null;
    }
  }

  Maybe<Property> ParserFastPaths::MaybeParseValue(PropertyId property, CSSOMStringView string,
                                                   PropertyParserState &state) noexcept
  {
    // Some at-rules like @keyframes, @position-try restrict which properties
    // are allowed inside the rule. Fallback to slow path for at-rules since
    // the restriction logic is in the slow-path parser (PropertyParser).
    if (state.CurrentRule != RuleType::Style)
    {
      return null;
    }

    switch (property)
    {
      case PropertyId::Display:
      {
        return ParseDisplay(string);
      }
      case PropertyId::Opacity:
      {
        return ParseOpacity(string);
      }
      case PropertyId::Transform:
      {
        return ParseSimpleTransform(string);
      }
      case PropertyId::CaretColor:
      case PropertyId::AccentColor:
      {
        if (IsExposed(property))
        {
          return ParseColorWithAuto(property, string, state.Context);
        }

        break;
      }
      default:
      {
        break;
      }
    }

    if (IsColorProperty(property))
    {
      auto context = state.Context;
      if (!AcceptsQuirkyColor(property))
      {
        context.Mode = ParserMode::HTMLStandard;
      }

      // `fill` and `stroke` take a <paint>, which a colour is one of.
      if (property == PropertyId::Fill || property == PropertyId::Stroke)
      {
        if (auto color = ParseColorRaw(string, context))
        {
          return Property(property, specified::SVGPaint {krys::move(*color)});
        }
        return null;
      }

      return ParseColor(property, string, context);
    }

    if (auto valueRange = LengthValueRangeForPropertiesSupportingSimpleLengths(property))
    {
      if (auto result = ParseSimpleLengthValue(property, string, state.Context.Mode, *valueRange))
      {
        return result;
      }
    }

    return ParseKeywordValue(property, string, state);
  }
}
