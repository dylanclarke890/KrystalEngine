#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Values/Units/AngleUnit.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"

namespace krys::web::svg
{
  /// @brief An `<angle>` or a `<number>` of degrees, as angle attributes and `SVGAngle` hold them.
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGAngle
  class Angle
  {
  private:
    float _factor {0};
    Maybe<css::AngleUnit> _unit;

  public:
    /// @brief The number 0.
    Angle() noexcept = default;

    /// @brief A number of degrees.
    explicit Angle(float degrees) noexcept : _factor(degrees)
    {
    }

    /// @brief An angle of @p factor in @p unit.
    Angle(float factor, css::AngleUnit unit) noexcept : _factor(factor), _unit(unit)
    {
    }

    /// @brief Parses @p string with the CSS syntax `[ <number> | <angle> ]`.
    /// @return The angle, or null if @p string isn't one.
    // FIXME: calc().
    KRYS_NODISCARD static Maybe<Angle> Parse(DOMStringView string) noexcept;

    /// @brief @p degrees converted to @p unit (or a number, if null).
    KRYS_NODISCARD static Angle FromDegrees(float degrees, Maybe<css::AngleUnit> unit) noexcept;

    /// @brief The angle's unit; null for a number.
    KRYS_NODISCARD Maybe<css::AngleUnit> Unit() const noexcept
    {
      return _unit;
    }

    /// @brief The numeric factor before the unit, or the number.
    KRYS_NODISCARD float Factor() const noexcept
    {
      return _factor;
    }

    void SetFactor(float factor) noexcept
    {
      _factor = factor;
    }

    /// @brief The angle in degrees.
    KRYS_NODISCARD float Degrees() const noexcept;

    /// @brief Sets the angle to @p degrees, keeping its unit.
    void SetDegrees(float degrees) noexcept
    {
      *this = FromDegrees(degrees, _unit);
    }

    KRYS_NODISCARD DOMString ToString() const noexcept;

    KRYS_NODISCARD friend bool operator==(const Angle &, const Angle &) noexcept = default;
  };
}
