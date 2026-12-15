/*
 * Copyright (C) 2019 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials
 *    provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER “AS IS” AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/TypedOM/CSSUnitValue.hpp"
#include "Krystal.Core/Strings/NumberFormatting.hpp"
#include "Krystal.Web/CSS/Values/Specified/Calc/Tree.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConversion.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitInfo.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitType.hpp"

namespace krys::web
{
  css::UnitType CSSUnitValue::ParseUnit(const CSSOMString &unit) noexcept
  {
    if (unit == u8"number")
    {
      return css::UnitType::Number;
    }
    if (unit == u8"percent")
    {
      return css::UnitType::Percentage;
    }
    return css::ParseUnitType(unit);
  }

  CSSOMStringView CSSUnitValue::Unit() const noexcept
  {
    switch (_unit)
    {
      case css::UnitType::Number:
      {
        return u8"number";
      }
      case css::UnitType::Percentage:
      {
        return u8"percent";
      }
      default:
      {
        break;
      }
    }
    return UnitSerialisation();
  }

  CSSOMStringView CSSUnitValue::UnitSerialisation() const noexcept
  {
    return css::UnitTypeString(_unit);
  }

  void CSSUnitValue::Serialise(StringBuilder &builder, EnumSet<SerialisationArguments>) const noexcept
  {
    FormatCssNumber(builder, _value);
    builder.Append(UnitSerialisation());
  }

  ExceptionOr<Ref<CSSUnitValue>> CSSUnitValue::Create(double value, const CSSOMString &unit) noexcept
  {
    auto parsedUnit = ParseUnit(unit);
    if (parsedUnit == css::UnitType::Unknown)
    {
      return Exception {ExceptionCode::TypeError};
    }
    auto type = CSSNumericType::Create(parsedUnit);
    if (!type)
    {
      return Exception {ExceptionCode::TypeError};
    }
    auto unitValue = AdoptRef(*new CSSUnitValue(value, parsedUnit));
    unitValue->_type = krys::move(*type);
    return unitValue;
  }

  CSSUnitValue::CSSUnitValue(double value, css::UnitType unit) noexcept
      : CSSNumericValue(CSSNumericType::Create(unit).value_or(CSSNumericType())), _value(value), _unit(unit)
  {
  }

  RefPtr<CSSUnitValue> CSSUnitValue::ConvertTo(css::UnitType unit) const noexcept
  {
    // @see https://drafts.css-houdini.org/css-typed-om/#convert-a-cssunitvalue
    auto converted = css::ConvertUnit(_value, UnitEnum(), unit);
    if (!converted)
    {
      return nullptr;
    }

    return Create(*converted, unit);
  }

  auto CSSUnitValue::ToSumValue() const noexcept -> Maybe<SumValue>
  {
    // @see https://drafts.css-houdini.org/css-typed-om/#create-a-sum-value
    auto canonicalUnit = css::CanonicalUnitTypeForUnitType(_unit);
    if (canonicalUnit == css::UnitType::Unknown)
    {
      canonicalUnit = _unit;
    }

    auto convertedValue = _value * css::ConversionToCanonicalUnitsScaleFactor(UnitEnum()).value_or(1.0)
                          / css::ConversionToCanonicalUnitsScaleFactor(canonicalUnit).value_or(1.0);

    if (_unit == css::UnitType::Number)
    {
      return SumValue {Addend {convertedValue, {}}};
    }
    return SumValue {Addend {convertedValue, {{canonicalUnit, 1}}}};
  }

  bool CSSUnitValue::Equals(const CSSNumericValue &other) const noexcept
  {
    // @see https://drafts.css-houdini.org/css-typed-om/#equal-numeric-value
    auto *otherUnitValue = DynamicDowncast<CSSUnitValue>(other);
    if (!otherUnitValue)
    {
      return false;
    }
    return _value == otherUnitValue->_value && _unit == otherUnitValue->_unit;
  }

  Maybe<css::specified::calc::Child> CSSUnitValue::ToCalcTreeNode() const noexcept
  {
    return css::specified::calc::CreateNumeric(_value, _unit);
  }
}
