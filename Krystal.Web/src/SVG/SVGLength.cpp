#include "Krystal.Web/SVG/SVGLength.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"

namespace krys::web
{
  namespace
  {
    /// @brief What resolves an `SVGLength`'s value: its associated element, with its style up to date if the
    /// value depends on it.
    KRYS_NODISCARD svg::LengthContext LengthContextForSVGLength(const SVGElement *element,
                                                                const svg::Length &length) noexcept
    {
      if (element && length.IsRelative())
      {
        ShareRef(element->NodeDocument())->UpdateStyleIfNeeded();
      }
      return svg::LengthContext {element};
    }
  }

  Maybe<Maybe<css::LengthPercentageUnit>> SVGLength::UnitForType(uint16 unitType) noexcept
  {
    using Unit = css::LengthPercentageUnit;
    switch (unitType)
    {
      case SVG_LENGTHTYPE_NUMBER:     return Maybe<Unit> {};
      case SVG_LENGTHTYPE_PERCENTAGE: return Maybe<Unit> {Unit::Percentage};
      case SVG_LENGTHTYPE_EMS:        return Maybe<Unit> {Unit::Em};
      case SVG_LENGTHTYPE_EXS:        return Maybe<Unit> {Unit::Ex};
      case SVG_LENGTHTYPE_PX:         return Maybe<Unit> {Unit::Px};
      case SVG_LENGTHTYPE_CM:         return Maybe<Unit> {Unit::Cm};
      case SVG_LENGTHTYPE_MM:         return Maybe<Unit> {Unit::Mm};
      case SVG_LENGTHTYPE_IN:         return Maybe<Unit> {Unit::In};
      case SVG_LENGTHTYPE_PT:         return Maybe<Unit> {Unit::Pt};
      case SVG_LENGTHTYPE_PC:         return Maybe<Unit> {Unit::Pc};
      default:                        return null;
    }
  }

  uint16 SVGLength::UnitType() const noexcept
  {
    // 1. If the SVGLength's value is a unitless <number>, a <percentage>, or a <length> with an em, ex, px,
    //    cm, mm, in, pt or pc unit, then return the corresponding constant value from the length unit type
    //    table above.
    if (_value.IsNumber() && !_value.IsCalc())
    {
      return SVG_LENGTHTYPE_NUMBER;
    }
    for (uint16 type = SVG_LENGTHTYPE_PERCENTAGE; type <= SVG_LENGTHTYPE_PC; ++type)
    {
      if (auto unit = UnitForType(type); unit && *unit == _value.Unit())
      {
        return type;
      }
    }
    // 2. Otherwise, return SVG_LENGTHTYPE_UNKNOWN.
    return SVG_LENGTHTYPE_UNKNOWN;
  }

  float SVGLength::ValueForBindings() const noexcept
  {
    // Steps 1-5: a number is itself; anything else converts with the associated element's SVG viewport (or
    // 100) and font size (or the initial one), and is 0 if it can't be.
    auto element = ShareRefPtr(ContextElement());
    return _value.Value(LengthContextForSVGLength(element.get(), _value));
  }

  ExceptionOr<void> SVGLength::SetValueForBindings(float value) noexcept
  {
    // 1. If the SVGLength object is read only, then throw a NoModificationAllowedError.
    if (IsReadOnly())
    {
      return Exception {ExceptionCode::NoModificationAllowedError};
    }
    // 2. Let value be the value being assigned to value.
    // 3. (Skipped: the value keeps its unit, converted from user units, as Chrome and Firefox do; see
    //    DIFFERENCES.md.)
    auto element = ShareRefPtr(ContextElement());
    auto length = svg::Length::FromUserUnits(LengthContextForSVGLength(element.get(), _value),
                                             _value.Direction(), value, _value.Unit());
    if (!length)
    {
      return Exception {ExceptionCode::NotSupportedError};
    }
    _value = krys::move(*length);
    // 4. If the SVGLength reflects the base value of a reflected attribute, reflects a presentation
    //    attribute, or reflects an element of the base value of a reflected attribute, then reserialize the
    //    reflected attribute.
    CommitChange();
    return {};
  }

  ExceptionOr<void> SVGLength::SetValueInSpecifiedUnits(float valueInSpecifiedUnits) noexcept
  {
    // 1. If the SVGLength object is read only, then throw a NoModificationAllowedError.
    if (IsReadOnly())
    {
      return Exception {ExceptionCode::NoModificationAllowedError};
    }
    // 2-5. Update the number or the numeric factor; anything else becomes the number.
    _value.SetFactor(valueInSpecifiedUnits);
    // 6. Reserialize the reflected attribute.
    CommitChange();
    return {};
  }

  ExceptionOr<void> SVGLength::SetValueAsString(DOMStringView value) noexcept
  {
    // 1. If the SVGLength object is read only, then throw a NoModificationAllowedError.
    if (IsReadOnly())
    {
      return Exception {ExceptionCode::NoModificationAllowedError};
    }
    // 2. Let value be the value being assigned to valueAsString.
    // 3. Parse value using the CSS syntax [ <number> | <length> | <percentage> ].
    auto length = svg::Length::Parse(_value.Direction(), value);
    // 4. If parsing failed, then throw a SyntaxError.
    if (!length)
    {
      return Exception {ExceptionCode::SyntaxError};
    }
    // 5. Otherwise, parsing succeeded. Set SVGLength's value to the parsed value.
    _value = krys::move(*length);
    // 6. Reserialize the reflected attribute.
    CommitChange();
    return {};
  }

  ExceptionOr<void> SVGLength::NewValueSpecifiedUnits(uint16 unitType, float valueInSpecifiedUnits) noexcept
  {
    // 1. If the SVGLength object is read only, then throw a NoModificationAllowedError.
    if (IsReadOnly())
    {
      return Exception {ExceptionCode::NoModificationAllowedError};
    }
    // 2. If unitType is SVG_LENGTHTYPE_UNKNOWN or is a value that does not appear in the length unit type
    //    table above, then throw a NotSupportedError.
    auto unit = UnitForType(unitType);
    if (!unit)
    {
      return Exception {ExceptionCode::NotSupportedError};
    }
    // 3. Set SVGLength's value depending on the value of unitType.
    _value = *unit ? svg::Length {_value.Direction(), valueInSpecifiedUnits, **unit}
                   : svg::Length {_value.Direction(), valueInSpecifiedUnits};
    // 4. Reserialize the reflected attribute.
    CommitChange();
    return {};
  }

  ExceptionOr<void> SVGLength::ConvertToSpecifiedUnits(uint16 unitType) noexcept
  {
    // 1. If the SVGLength object is read only, then throw a NoModificationAllowedError.
    if (IsReadOnly())
    {
      return Exception {ExceptionCode::NoModificationAllowedError};
    }
    // 2. If unitType is SVG_LENGTHTYPE_UNKNOWN or is a value that does not appear in the length unit type
    //    table above, then throw a NotSupportedError.
    auto unit = UnitForType(unitType);
    if (!unit)
    {
      return Exception {ExceptionCode::NotSupportedError};
    }
    // 3. Let absolute be the value that would be returned from the value member.
    auto element = ShareRefPtr(ContextElement());
    auto context = LengthContextForSVGLength(element.get(), _value);
    auto absolute = _value.ToUserUnits(context);
    // 4-6. Set the SVGLength's value to absolute converted to unitType, with the SVG viewport (or 100) as the
    //      percentage basis and the font size (or the initial one) as the font-size basis.
    auto converted = absolute ? svg::Length::FromUserUnits(context, _value.Direction(), *absolute, *unit)
                              : Maybe<svg::Length> {};
    if (!converted)
    {
      return Exception {ExceptionCode::NotSupportedError};
    }
    _value = krys::move(*converted);
    // 7. Reserialize the reflected attribute.
    CommitChange();
    return {};
  }
}
