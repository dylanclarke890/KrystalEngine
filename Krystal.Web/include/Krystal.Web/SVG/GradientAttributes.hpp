#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Paint/Gradient.hpp"
#include "Krystal.Web/SVG/Length.hpp"
#include "Krystal.Web/SVG/Properties/PropertyTraits.hpp"
#include "Krystal.Web/SVG/SVGUnitTypes.hpp"

namespace krys::web::svg
{
  /// @brief A gradient's `spreadMethod`: how it paints beyond its ends.
  /// @see https://svgwg.org/svg2-draft/pservers.html#LinearGradientElementSpreadMethodAttribute
  enum class SpreadMethod : uint8
  {
    /// @brief An invalid value, which the attribute's initial value stands in for.
    Unknown,
    /// @brief The end colours extend outwards.
    Pad,
    /// @brief The gradient repeats, reflected each time.
    Reflect,
    /// @brief The gradient repeats.
    Repeat,
  };

  consteval SpreadMethod MaxEnumValue(SpreadMethod) noexcept
  {
    return SpreadMethod::Repeat;
  }

  template <>
  struct PropertyTraits<SpreadMethod>
  {
    KRYS_NODISCARD static uint32 HighestEnumValue() noexcept
    {
      return ToUnderlying(SpreadMethod::Repeat);
    }

    KRYS_NODISCARD static DOMString ToString(SpreadMethod value) noexcept
    {
      switch (value)
      {
        case SpreadMethod::Unknown: return {};
        case SpreadMethod::Pad:     return u8"pad";
        case SpreadMethod::Reflect: return u8"reflect";
        case SpreadMethod::Repeat:  return u8"repeat";
      }
      krys_assert_msg(false, "Not reached");
      return {};
    }

    KRYS_NODISCARD static SpreadMethod FromString(SVGElement &, DOMStringView value) noexcept
    {
      if (value == u8"pad")
      {
        return SpreadMethod::Pad;
      }
      if (value == u8"reflect")
      {
        return SpreadMethod::Reflect;
      }
      if (value == u8"repeat")
      {
        return SpreadMethod::Repeat;
      }
      return SpreadMethod::Unknown;
    }
  };

  /// @brief The attributes of a gradient that its templates (the gradients its `href` references) can supply,
  /// collected from it and then them; what none specifies has its initial value.
  /// @see https://svgwg.org/svg2-draft/pservers.html#PaintServerTemplates
  class GradientAttributes
  {
  private:
    Maybe<svg::SpreadMethod> _spreadMethod;
    Maybe<SVGUnitTypes::SVGUnitType> _gradientUnits;
    Maybe<AffineTransform> _gradientTransform;
    List<GradientStop> _stops;

  public:
    KRYS_NODISCARD svg::SpreadMethod SpreadMethod() const noexcept
    {
      return _spreadMethod.value_or(svg::SpreadMethod::Pad);
    }

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType GradientUnits() const noexcept
    {
      return _gradientUnits.value_or(SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX);
    }

    KRYS_NODISCARD AffineTransform GradientTransform() const noexcept
    {
      return _gradientTransform.value_or(AffineTransform {});
    }

    /// @brief The stops of the nearest gradient that has any.
    KRYS_NODISCARD const List<GradientStop> &Stops() const noexcept
    {
      return _stops;
    }

    KRYS_NODISCARD bool HasSpreadMethod() const noexcept
    {
      return _spreadMethod.has_value();
    }

    KRYS_NODISCARD bool HasGradientUnits() const noexcept
    {
      return _gradientUnits.has_value();
    }

    KRYS_NODISCARD bool HasGradientTransform() const noexcept
    {
      return _gradientTransform.has_value();
    }

    KRYS_NODISCARD bool HasStops() const noexcept
    {
      return !_stops.empty();
    }

    void SetSpreadMethod(svg::SpreadMethod value) noexcept
    {
      _spreadMethod = value;
    }

    void SetGradientUnits(SVGUnitTypes::SVGUnitType value) noexcept
    {
      _gradientUnits = value;
    }

    void SetGradientTransform(const AffineTransform &value) noexcept
    {
      _gradientTransform = value;
    }

    void SetStops(List<GradientStop> value) noexcept
    {
      _stops = krys::move(value);
    }
  };

  /// @brief A `<linearGradient>`'s attributes, with those of the linear gradients among its templates.
  class LinearGradientAttributes : public GradientAttributes
  {
  private:
    Maybe<Length> _x1;
    Maybe<Length> _y1;
    Maybe<Length> _x2;
    Maybe<Length> _y2;

  public:
    KRYS_NODISCARD Length X1() const noexcept
    {
      return _x1.value_or(Length(LengthDirection::Horizontal, u8"0%"));
    }

    KRYS_NODISCARD Length Y1() const noexcept
    {
      return _y1.value_or(Length(LengthDirection::Vertical, u8"0%"));
    }

    KRYS_NODISCARD Length X2() const noexcept
    {
      return _x2.value_or(Length(LengthDirection::Horizontal, u8"100%"));
    }

    KRYS_NODISCARD Length Y2() const noexcept
    {
      return _y2.value_or(Length(LengthDirection::Vertical, u8"0%"));
    }

    KRYS_NODISCARD bool HasX1() const noexcept
    {
      return _x1.has_value();
    }

    KRYS_NODISCARD bool HasY1() const noexcept
    {
      return _y1.has_value();
    }

    KRYS_NODISCARD bool HasX2() const noexcept
    {
      return _x2.has_value();
    }

    KRYS_NODISCARD bool HasY2() const noexcept
    {
      return _y2.has_value();
    }

    void SetX1(const Length &value) noexcept
    {
      _x1 = value;
    }

    void SetY1(const Length &value) noexcept
    {
      _y1 = value;
    }

    void SetX2(const Length &value) noexcept
    {
      _x2 = value;
    }

    void SetY2(const Length &value) noexcept
    {
      _y2 = value;
    }
  };

  /// @brief A `<radialGradient>`'s attributes, with those of the radial gradients among its templates.
  class RadialGradientAttributes : public GradientAttributes
  {
  private:
    Maybe<Length> _cx;
    Maybe<Length> _cy;
    Maybe<Length> _r;
    Maybe<Length> _fx;
    Maybe<Length> _fy;
    Maybe<Length> _fr;

  public:
    KRYS_NODISCARD Length Cx() const noexcept
    {
      return _cx.value_or(Length(LengthDirection::Horizontal, u8"50%"));
    }

    KRYS_NODISCARD Length Cy() const noexcept
    {
      return _cy.value_or(Length(LengthDirection::Vertical, u8"50%"));
    }

    KRYS_NODISCARD Length R() const noexcept
    {
      return _r.value_or(Length(LengthDirection::Unspecified, u8"50%"));
    }

    /// @brief fx, or cx when no gradient specifies it, whether or not one specifies cx.
    KRYS_NODISCARD Length Fx() const noexcept
    {
      return _fx.value_or(Cx());
    }

    /// @brief fy, or cy when no gradient specifies it, whether or not one specifies cy.
    KRYS_NODISCARD Length Fy() const noexcept
    {
      return _fy.value_or(Cy());
    }

    KRYS_NODISCARD Length Fr() const noexcept
    {
      return _fr.value_or(Length(LengthDirection::Unspecified, u8"0%"));
    }

    KRYS_NODISCARD bool HasCx() const noexcept
    {
      return _cx.has_value();
    }

    KRYS_NODISCARD bool HasCy() const noexcept
    {
      return _cy.has_value();
    }

    KRYS_NODISCARD bool HasR() const noexcept
    {
      return _r.has_value();
    }

    KRYS_NODISCARD bool HasFx() const noexcept
    {
      return _fx.has_value();
    }

    KRYS_NODISCARD bool HasFy() const noexcept
    {
      return _fy.has_value();
    }

    KRYS_NODISCARD bool HasFr() const noexcept
    {
      return _fr.has_value();
    }

    void SetCx(const Length &value) noexcept
    {
      _cx = value;
    }

    void SetCy(const Length &value) noexcept
    {
      _cy = value;
    }

    void SetR(const Length &value) noexcept
    {
      _r = value;
    }

    void SetFx(const Length &value) noexcept
    {
      _fx = value;
    }

    void SetFy(const Length &value) noexcept
    {
      _fy = value;
    }

    void SetFr(const Length &value) noexcept
    {
      _fr = value;
    }
  };
}
