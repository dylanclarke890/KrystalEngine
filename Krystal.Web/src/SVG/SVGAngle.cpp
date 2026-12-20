#include "Krystal.Web/SVG/SVGAngle.hpp"

namespace krys::web
{
  Maybe<Maybe<css::AngleUnit>> SVGAngle::UnitForType(uint16 unitType) noexcept
  {
    switch (unitType)
    {
      case SVG_ANGLETYPE_UNSPECIFIED: return Maybe<css::AngleUnit> {};
      case SVG_ANGLETYPE_DEG:         return Maybe<css::AngleUnit> {css::AngleUnit::Deg};
      case SVG_ANGLETYPE_RAD:         return Maybe<css::AngleUnit> {css::AngleUnit::Rad};
      case SVG_ANGLETYPE_GRAD:        return Maybe<css::AngleUnit> {css::AngleUnit::Grad};
      default:                        return null;
    }
  }

  uint16 SVGAngle::UnitType() const noexcept
  {
    // 1. If the SVGAngle's value is a unitless <number> or a <length> with a deg, rad or grad unit, then
    //    return the corresponding constant value from the angle unit type table above.
    for (uint16 type = SVG_ANGLETYPE_UNSPECIFIED; type <= SVG_ANGLETYPE_GRAD; ++type)
    {
      if (*UnitForType(type) == _value.Unit())
      {
        return type;
      }
    }
    // 2. Otherwise, return SVG_ANGLETYPE_UNKNOWN.
    return SVG_ANGLETYPE_UNKNOWN;
  }

  ExceptionOr<void> SVGAngle::SetValueForBindings(float value) noexcept
  {
    // 1. If the SVGAngle object is read only, then throw a NoModificationAllowedError.
    if (IsReadOnly())
    {
      return Exception {ExceptionCode::NoModificationAllowedError};
    }
    // 2. Let value be the value being assigned to value.
    // 3. (Skipped: the value keeps its unit, converted from degrees, as Chrome and Firefox do; see
    //    DIFFERENCES.md.)
    _value.SetDegrees(value);
    // 4. If the SVGAngle reflects the base value of a reflected attribute, then reserialize the reflected
    //    attribute.
    CommitChange();
    return {};
  }

  ExceptionOr<void> SVGAngle::SetValueInSpecifiedUnits(float valueInSpecifiedUnits) noexcept
  {
    // 1. If the SVGAngle object is read only, then throw a NoModificationAllowedError.
    if (IsReadOnly())
    {
      return Exception {ExceptionCode::NoModificationAllowedError};
    }
    // 2-4. Update the number, or the numeric factor of the angle.
    _value.SetFactor(valueInSpecifiedUnits);
    // 5. Reserialize the reflected attribute.
    CommitChange();
    return {};
  }

  ExceptionOr<void> SVGAngle::SetValueAsString(DOMStringView value) noexcept
  {
    // 1. If the SVGAngle object is read only, then throw a NoModificationAllowedError.
    if (IsReadOnly())
    {
      return Exception {ExceptionCode::NoModificationAllowedError};
    }
    // 2. Let value be the value being assigned to valueAsString.
    // 3. Parse value using the CSS syntax [ <number> | <angle> ].
    auto angle = svg::Angle::Parse(value);
    // 4. If parsing failed, then throw a SyntaxError.
    if (!angle)
    {
      return Exception {ExceptionCode::SyntaxError};
    }
    // 5. Otherwise, parsing succeeded. Set SVGAngle's value to the parsed value.
    _value = *angle;
    // 6. Reserialize the reflected attribute.
    CommitChange();
    return {};
  }

  ExceptionOr<void> SVGAngle::NewValueSpecifiedUnits(uint16 unitType, float valueInSpecifiedUnits) noexcept
  {
    // 1. If the SVGAngle object is read only, then throw a NoModificationAllowedError.
    if (IsReadOnly())
    {
      return Exception {ExceptionCode::NoModificationAllowedError};
    }
    // 2. If unitType is SVG_ANGLETYPE_UNKNOWN or is a value that does not appear in the angle unit type table
    //    above, then throw a NotSupportedError.
    auto unit = UnitForType(unitType);
    if (!unit)
    {
      return Exception {ExceptionCode::NotSupportedError};
    }
    // 3. Set SVGAngle's value depending on the value of unitType.
    _value = *unit ? svg::Angle {valueInSpecifiedUnits, **unit} : svg::Angle {valueInSpecifiedUnits};
    // 4. Reserialize the reflected attribute.
    CommitChange();
    return {};
  }

  ExceptionOr<void> SVGAngle::ConvertToSpecifiedUnits(uint16 unitType) noexcept
  {
    // 1. If the SVGAngle object is read only, then throw a NoModificationAllowedError.
    if (IsReadOnly())
    {
      return Exception {ExceptionCode::NoModificationAllowedError};
    }
    // 2. If unitType is SVG_ANGLETYPE_UNKNOWN or is a value that does not appear in the angle unit type table
    //    above, then throw a NotSupportedError.
    auto unit = UnitForType(unitType);
    if (!unit)
    {
      return Exception {ExceptionCode::NotSupportedError};
    }
    // 3. Let degrees be the value that would be returned from the value member.
    auto degrees = _value.Degrees();
    // 4-5. Set the SVGAngle's value to degrees as a number, or converted to unitType's unit.
    _value = svg::Angle::FromDegrees(degrees, *unit);
    // 6. Reserialize the reflected attribute.
    CommitChange();
    return {};
  }
}
