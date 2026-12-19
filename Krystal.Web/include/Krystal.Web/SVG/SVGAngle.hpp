#pragma once

#include "Krystal.Web/DOM/Types/ExceptionOr.hpp"
#include "Krystal.Web/SVG/Angle.hpp"
#include "Krystal.Web/SVG/Properties/ValueProperty.hpp"

namespace krys::web
{
  /// @brief An angle or number exposed to the DOM, detached or reflecting an attribute.
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGAngle
  class SVGAngle : public svg::ValueProperty<svg::Angle>
  {
    using Base = svg::ValueProperty<svg::Angle>;
    using Base::_value;
    using Base::Base;

  public:
    enum : uint16
    {
      SVG_ANGLETYPE_UNKNOWN = 0,
      SVG_ANGLETYPE_UNSPECIFIED = 1,
      SVG_ANGLETYPE_DEG = 2,
      SVG_ANGLETYPE_RAD = 3,
      SVG_ANGLETYPE_GRAD = 4,
    };

    KRYS_NODISCARD static Ref<SVGAngle> Create(svg::Angle value = {}) noexcept
    {
      return AdoptRef(*new SVGAngle(value));
    }

    KRYS_NODISCARD static Ref<SVGAngle> Create(svg::PropertyOwner *owner, svg::PropertyAccess access,
                                               svg::Angle value = {}) noexcept
    {
      return AdoptRef(*new SVGAngle(owner, access, value));
    }

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGAngle__unitType
    KRYS_NODISCARD uint16 UnitType() const noexcept;

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGAngle__value
    KRYS_NODISCARD float ValueForBindings() const noexcept
    {
      return _value.Degrees();
    }

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGAngle__value
    ExceptionOr<void> SetValueForBindings(float value) noexcept;

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGAngle__valueInSpecifiedUnits
    KRYS_NODISCARD float ValueInSpecifiedUnits() const noexcept
    {
      return _value.Factor();
    }

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGAngle__valueInSpecifiedUnits
    ExceptionOr<void> SetValueInSpecifiedUnits(float valueInSpecifiedUnits) noexcept;

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGAngle__valueAsString
    KRYS_NODISCARD DOMString ValueAsString() const noexcept override
    {
      return _value.ToString();
    }

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGAngle__valueAsString
    ExceptionOr<void> SetValueAsString(DOMStringView value) noexcept;

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGAngle__newValueSpecifiedUnits
    ExceptionOr<void> NewValueSpecifiedUnits(uint16 unitType, float valueInSpecifiedUnits) noexcept;

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGAngle__convertToSpecifiedUnits
    ExceptionOr<void> ConvertToSpecifiedUnits(uint16 unitType) noexcept;

  private:
    /// @brief The unit @p unitType stands for: null for a number, or if it's unknown or not in the table.
    KRYS_NODISCARD static Maybe<Maybe<css::AngleUnit>> UnitForType(uint16 unitType) noexcept;
  };
}
