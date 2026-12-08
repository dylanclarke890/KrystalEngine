/*
 * Copyright (C) 2004, 2005, 2006 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006, 2007 Rob Buis <buis@kde.org>
 * Copyright (C) 2007-2025 Apple Inc. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "Krystal.Web/Svg/SVGLengthValue.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/Css/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/Svg/SVGLengthContext.hpp"
#include <limits>

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD SVGLengthType CssLengthUnitToSVGLengthType(css::LengthPercentageUnit unit) noexcept
    {
      switch (unit)
      {
          // clang-format off
        case css::LengthPercentageUnit::Px:         return SVGLengthType::Pixels;
        case css::LengthPercentageUnit::Percentage: return SVGLengthType::Percentage;
        case css::LengthPercentageUnit::Em:         return SVGLengthType::Ems;
        case css::LengthPercentageUnit::Ex:         return SVGLengthType::Exs;
        case css::LengthPercentageUnit::Cm:         return SVGLengthType::Centimeters;
        case css::LengthPercentageUnit::Mm:         return SVGLengthType::Millimeters;
        case css::LengthPercentageUnit::In:         return SVGLengthType::Inches;
        case css::LengthPercentageUnit::Pt:         return SVGLengthType::Points;
        case css::LengthPercentageUnit::Pc:         return SVGLengthType::Picas;
        case css::LengthPercentageUnit::Lh:         return SVGLengthType::Lh;
        case css::LengthPercentageUnit::Ch:         return SVGLengthType::Ch;
        default:                                    return SVGLengthType::Unknown;
          // clang-format on
      }
    }

    KRYS_NODISCARD css::LengthPercentageUnit SVGLengthTypeToCSSLengthUnit(SVGLengthType type) noexcept
    {
      switch (type)
      {
          // clang-format off
        case SVGLengthType::Number:
        case SVGLengthType::Pixels:      return css::LengthPercentageUnit::Px;
        case SVGLengthType::Percentage:  return css::LengthPercentageUnit::Percentage;
        case SVGLengthType::Ems:         return css::LengthPercentageUnit::Em;
        case SVGLengthType::Exs:         return css::LengthPercentageUnit::Ex;
        case SVGLengthType::Centimeters: return css::LengthPercentageUnit::Cm;
        case SVGLengthType::Millimeters: return css::LengthPercentageUnit::Mm;
        case SVGLengthType::Inches:      return css::LengthPercentageUnit::In;
        case SVGLengthType::Points:      return css::LengthPercentageUnit::Pt;
        case SVGLengthType::Picas:       return css::LengthPercentageUnit::Pc;
        case SVGLengthType::Lh:          return css::LengthPercentageUnit::Lh;
        case SVGLengthType::Ch:          return css::LengthPercentageUnit::Ch;
        default:                         return css::LengthPercentageUnit::Px;
          // clang-format on
      }
    }

    KRYS_NODISCARD Variant<css::specified::Number<>, css::specified::LengthPercentage<>>
      CreateVariantForLengthType(float value, SVGLengthType lengthType) noexcept
    {
      if (lengthType == SVGLengthType::Number)
      {
        return css::specified::Number<>(value);
      }

      if (lengthType == SVGLengthType::Unknown)
      {
        // For unknown types (like container units), fall back to Number
        // FIXME: Add support for container units
        return css::specified::Number<>(value);
      }

      return css::specified::LengthPercentage<>(SVGLengthTypeToCSSLengthUnit(lengthType), value);
    }
  }

  SVGLengthValue::SVGLengthValue(SVGLengthMode lengthMode, DOMStringView valueAsString) noexcept
      : _value(css::specified::Number<>(0)), _lengthMode(lengthMode)
  {
    (void)SetValueAsString(valueAsString);
  }

  SVGLengthValue::SVGLengthValue(float valueInSpecifiedUnits, SVGLengthType lengthType,
                                 SVGLengthMode lengthMode) noexcept
      : _value(CreateVariantForLengthType(valueInSpecifiedUnits, lengthType)), _lengthMode(lengthMode)
  {
  }

  SVGLengthValue::SVGLengthValue(const SVGLengthContext &context, float value, SVGLengthType lengthType,
                                 SVGLengthMode lengthMode) noexcept
      : _value(CreateVariantForLengthType(0, lengthType)), _lengthMode(lengthMode)
  {
    (void)SetValue(context, value);
  }

  SVGLengthValue SVGLengthValue::Construct(SVGLengthMode lengthMode, DOMStringView valueAsString,
                                           SVGParsingError &parseError,
                                           SVGLengthNegativeValuesMode negativeValuesMode,
                                           Maybe<DOMStringView> fallbackValue) noexcept
  {
    SVGLengthValue length(lengthMode);

    parseError = SVGParsingError::None;
    if (length.SetValueAsString(valueAsString).HasException())
    {
      parseError = SVGParsingError::ParsingFailed;
    }
    else if (negativeValuesMode == SVGLengthNegativeValuesMode::Forbid && length.ValueInSpecifiedUnits() < 0)
    {
      parseError = SVGParsingError::ForbiddenNegativeValue;
    }

    // If parsing failed or value is null, and we have a fallback, use it
    if (fallbackValue && (parseError != SVGParsingError::None || !valueAsString.data()))
    {
      return SVGLengthValue(lengthMode, *fallbackValue);
    }

    return length;
  }

  ExceptionOr<void> SVGLengthValue::SetValueAsString(DOMStringView valueAsString,
                                                     SVGLengthMode lengthMode) noexcept
  {
    _lengthMode = lengthMode;
    return SetValueAsString(valueAsString);
  }

  SVGLengthType SVGLengthValue::LengthType() const noexcept
  {
    return krys::SwitchOn(
      _value, [](const css::specified::Number<> &) -> SVGLengthType { return SVGLengthType::Number; },
      [](const css::specified::LengthPercentage<> &length) -> SVGLengthType
      {
        if (auto literal = length.GetLiteral())
        {
          return CssLengthUnitToSVGLengthType(literal->Unit);
        }

        return SVGLengthType::Unknown;
      });
  }

  bool SVGLengthValue::IsZero() const noexcept
  {
    return krys::SwitchOn(_value, [](const auto &value) { return value.IsKnownZero(); });
  }

  bool SVGLengthValue::IsRelative() const noexcept
  {
    return krys::SwitchOn(
      _value, [](const css::specified::Number<> &) { return false; },
      [](const css::specified::LengthPercentage<> &length)
      {
        if (auto literal = length.GetLiteral())
        {
          using Unit = css::LengthPercentageUnit;
          switch (literal->Unit)
          {
            case Unit::Percentage:
            case Unit::Em:
            case Unit::Ex:
            case Unit::Ch:
            case Unit::Lh:
            case Unit::Rem:
            case Unit::Rex:
            case Unit::Rlh:
            case Unit::Rch:
            {
              return true;
            }
            default:
            {
              return false;
            }
          }
        }

        return false;
      });
  }

  float SVGLengthValue::Value(const SVGLengthContext &context) const noexcept
  {
    auto result = ValueForBindings(context);
    if (result.HasException())
    {
      return 0;
    }
    return result.ReleaseValue();
  }

  float SVGLengthValue::ValueAsPercentage() const noexcept
  {
    return krys::SwitchOn(
      _value,
      [](const css::specified::Number<> &number) -> float
      {
        if (auto literal = number.GetLiteral())
        {
          return static_cast<float>(literal->Value);
        }

        return 0.0f;
      },
      [](const css::specified::LengthPercentage<> &length) -> float
      {
        if (auto literal = length.GetLiteral())
        {
          if (literal->Unit == css::LengthPercentageUnit::Percentage)
          {
            return static_cast<float>(literal->Value / 100.0f);
          }

          return static_cast<float>(literal->Value);
        }

        return 0.0f;
      });
  }

  float SVGLengthValue::ValueInSpecifiedUnits() const noexcept
  {
    // Per SVG spec: return 0 for non-scalar values like calc()
    // https://svgwg.org/svg2-draft/types.html#__svg__SVGLength__valueInSpecifiedUnits

    return krys::SwitchOn(_value,
                          [](const auto &value)
                          {
                            if (auto literal = value.GetLiteral())
                            {
                              return ClampTo<float>(literal->Value);
                            }

                            return 0.f;
                          });
  }

  DOMString SVGLengthValue::ValueAsString() const noexcept
  {
    return krys::SwitchOn(_value,
                          [](const auto &value)
                          {
                            if (auto literal = value.GetLiteral())
                            {
                              // FIXME: Handle calc() expressions and consider exponential notation for very
                              // large/small values
                              float numericValue = ClampTo<float>(literal->Value);
                              return css::FormatCSSNumberValue(
                                css::SerialisableNumber {numericValue, css::UnitString(literal->Unit)});
                            }

                            return DOMString();
                          });
  }

  DOMStringAtom SVGLengthValue::ValueAsAtomString() const noexcept
  {
    return DOMStringAtom(ValueAsString());
  }

  ExceptionOr<float> SVGLengthValue::ValueForBindings(const SVGLengthContext &context) const noexcept
  {
    return krys::SwitchOn(
      _value,
      [&](const css::specified::Number<> &number) -> ExceptionOr<float>
      {
        if (auto literal = number.GetLiteral())
        {
          return static_cast<float>(literal->Value);
        }

        return Exception {ExceptionCode::NotFoundError};
      },
      [&](const css::specified::LengthPercentage<> &length) -> ExceptionOr<float>
      {
        if (auto literal = length.GetLiteral())
        {
          return context.ResolveValueToUserUnits(static_cast<float>(literal->Value), literal->Unit,
                                                 _lengthMode);
        }

        return Exception {ExceptionCode::NotFoundError};
      });
  }

  void SVGLengthValue::SetValueInSpecifiedUnits(float value) noexcept
  {
    _value = krys::SwitchOn(
      _value,
      [&](const css::specified::Number<> &) -> decltype(_value) { return css::specified::Number<>(value); },
      [&](const css::specified::LengthPercentage<> &current) -> decltype(_value)
      {
        if (auto literal = current.GetLiteral())
        {
          return css::specified::LengthPercentage<>(literal->Unit, value);
        }

        return css::specified::Number<>(value);
      });
  }

  ExceptionOr<void> SVGLengthValue::SetValue(const SVGLengthContext &context, float value) noexcept
  {
    return krys::SwitchOn(
      _value,
      [&](const css::specified::Number<> &) -> ExceptionOr<void>
      {
        _value = css::specified::Number<>(value);
        return {};
      },
      [&](const css::specified::LengthPercentage<> &current) -> ExceptionOr<void>
      {
        if (auto literal = current.GetLiteral())
        {
          auto resolvedValue = context.ResolveValueFromUserUnits(value, literal->Unit, _lengthMode);
          if (resolvedValue.HasException())
          {
            return resolvedValue.ReleaseException();
          }

          _value = resolvedValue.ReleaseValue();
          return {};
        }

        _value = css::specified::Number<>(value);
        return {};
      });
  }

  ExceptionOr<void> SVGLengthValue::SetValue(const SVGLengthContext &context, float value,
                                             SVGLengthType lengthType, SVGLengthMode lengthMode) noexcept
  {
    // FIXME: Seems like a bug that we change the value of m_unit even if setValue throws an exception.
    _lengthMode = lengthMode;
    _value = CreateVariantForLengthType(value, lengthType);

    return SetValue(context, value);
  }

  ExceptionOr<void> SVGLengthValue::SetValueAsString(DOMStringView string) noexcept
  {
    if (string.empty())
    {
      return Exception {ExceptionCode::SyntaxError};
    }

    // Trim leading and trailing whitespace to match SVG parsing expectations.
    auto trimmedString = infra::StringAlgorithms::StripLeadingAndTrailingWhitespace(string);
    if (trimmedString.empty())
    {
      return Exception {ExceptionCode::SyntaxError};
    }

    // CSS::Range only clamps to boundaries, but we historically handled
    // overflow values like "-45e58" to 0 instead of FLT_MAX.
    // FIXME: Consider setting to a proper value
    auto isFloatOverflow = [](const auto &parsedValue)
    {
      if (auto literal = parsedValue.GetLiteral())
      {
        double value = literal->Value;
        return value > std::numeric_limits<float>::max() || value < -std::numeric_limits<float>::max();
      }
      return true;
    };

    auto parserContext = css::ParserContext {css::ParserMode::SVGAttribute};
    auto parserState = css::PropertyParserState {.Context = parserContext};

    css::InputStream input {trimmedString};
    css::Tokenizer tokenizer {input};
    tokenizer.PumpTokenizer();
    auto tokenRange = tokenizer.Tokens();

    if (auto number = css::MetaConsumer<css::specified::Number<>>::Consume(tokenRange, parserState))
    {
      if (!tokenRange.IsAtEnd())
      {
        return Exception {ExceptionCode::SyntaxError};
      }

      _value = isFloatOverflow(*number) ? css::specified::Number<>(0) : krys::move(*number);

      return {};
    }

    tokenRange = tokenizer.Tokens();
    if (auto length = css::MetaConsumer<css::specified::LengthPercentage<>>::Consume(tokenRange, parserState))
    {
      if (!tokenRange.IsAtEnd())
      {
        return Exception {ExceptionCode::SyntaxError};
      }

      // FIXME: Add support for calculated lengths.
      if (length->IsCalc())
      {
        return Exception {ExceptionCode::SyntaxError};
      }

      _value = krys::move(*length);

      return {};
    }

    return Exception {ExceptionCode::SyntaxError};
  }

  ExceptionOr<void> SVGLengthValue::ConvertToSpecifiedUnits(const SVGLengthContext &context,
                                                            SVGLengthType targetType) noexcept
  {
    auto valueInUserUnits = ValueForBindings(context);
    if (valueInUserUnits.HasException())
    {
      return valueInUserUnits.ReleaseException();
    }

    float userUnits = valueInUserUnits.ReleaseValue();

    if (targetType == SVGLengthType::Number)
    {
      _value = css::specified::Number<>(userUnits);
      return {};
    }

    auto convertedValue =
      context.ResolveValueFromUserUnits(userUnits, SVGLengthTypeToCSSLengthUnit(targetType), _lengthMode);

    if (convertedValue.HasException())
    {
      return convertedValue.ReleaseException();
    }

    _value = convertedValue.ReleaseValue();
    return {};
  }
}
