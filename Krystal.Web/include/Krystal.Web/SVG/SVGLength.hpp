#pragma once

#include "Krystal.Web/DOM/Types/ExceptionOr.hpp"
#include "Krystal.Web/SVG/Length.hpp"
#include "Krystal.Web/SVG/Properties/ValueProperty.hpp"

namespace krys::web
{
  /// @brief A length, percentage or number exposed to the DOM, detached or reflecting (part of) an attribute.
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGLength
  class SVGLength : public svg::ValueProperty<svg::Length>
  {
    using Base = svg::ValueProperty<svg::Length>;
    using Base::_value;
    using Base::Base;

  public:
    enum : uint16
    {
      SVG_LENGTHTYPE_UNKNOWN = 0,
      SVG_LENGTHTYPE_NUMBER = 1,
      SVG_LENGTHTYPE_PERCENTAGE = 2,
      SVG_LENGTHTYPE_EMS = 3,
      SVG_LENGTHTYPE_EXS = 4,
      SVG_LENGTHTYPE_PX = 5,
      SVG_LENGTHTYPE_CM = 6,
      SVG_LENGTHTYPE_MM = 7,
      SVG_LENGTHTYPE_IN = 8,
      SVG_LENGTHTYPE_PT = 9,
      SVG_LENGTHTYPE_PC = 10,
    };

    KRYS_NODISCARD static Ref<SVGLength> Create(svg::Length value = svg::Length {}) noexcept
    {
      return AdoptRef(*new SVGLength(krys::move(value)));
    }

    KRYS_NODISCARD static Ref<SVGLength> Create(svg::PropertyOwner *owner, svg::PropertyAccess access,
                                                svg::Length value = svg::Length {}) noexcept
    {
      return AdoptRef(*new SVGLength(owner, access, krys::move(value)));
    }

    KRYS_NODISCARD Ref<SVGLength> Clone() const noexcept
    {
      return Create(_value);
    }

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGLength__unitType
    KRYS_NODISCARD uint16 UnitType() const noexcept;

    /// @brief The length in user units; 0 if it can't be resolved.
    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGLength__value
    KRYS_NODISCARD float ValueForBindings() const noexcept;

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGLength__value
    ExceptionOr<void> SetValueForBindings(float value) noexcept;

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGLength__valueInSpecifiedUnits
    KRYS_NODISCARD float ValueInSpecifiedUnits() const noexcept
    {
      return _value.Factor();
    }

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGLength__valueInSpecifiedUnits
    ExceptionOr<void> SetValueInSpecifiedUnits(float valueInSpecifiedUnits) noexcept;

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGLength__valueAsString
    KRYS_NODISCARD DOMString ValueAsString() const noexcept override
    {
      return _value.ToString();
    }

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGLength__valueAsString
    ExceptionOr<void> SetValueAsString(DOMStringView value) noexcept;

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGLength__newValueSpecifiedUnits
    ExceptionOr<void> NewValueSpecifiedUnits(uint16 unitType, float valueInSpecifiedUnits) noexcept;

    /// @see https://svgwg.org/svg2-draft/types.html#__svg__SVGLength__convertToSpecifiedUnits
    ExceptionOr<void> ConvertToSpecifiedUnits(uint16 unitType) noexcept;

  private:
    /// @brief The unit @p unitType stands for: null for a number, or if it's unknown or not in the table.
    KRYS_NODISCARD static Maybe<Maybe<css::LengthPercentageUnit>> UnitForType(uint16 unitType) noexcept;
  };
}
