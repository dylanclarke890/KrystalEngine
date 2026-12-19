#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"

namespace krys::web::svg
{
  class LengthContext;

  /// @brief Which size of the SVG viewport a length's percentages are of: its width, its height, or its
  /// normalised diagonal.
  /// @see https://svgwg.org/svg2-draft/coords.html#Units
  enum class LengthDirection : uint8
  {
    Horizontal,
    Vertical,
    Unspecified,
  };

  consteval LengthDirection MaxEnumValue(LengthDirection) noexcept
  {
    return LengthDirection::Unspecified;
  }

  /// @brief Whether an attribute takes negative lengths; one that doesn't uses its fallback for them.
  enum class NegativeLengths : uint8
  {
    Allow,
    Forbid,
  };

  consteval NegativeLengths MaxEnumValue(NegativeLengths) noexcept
  {
    return NegativeLengths::Forbid;
  }

  /// @brief A `<length>`, `<percentage>` or `<number>` (in user units), as length attributes and `SVGLength`
  /// hold them, with the direction its percentages resolve in.
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGLength
  class Length
  {
  private:
    using Number = css::specified::Number<>;
    using LengthPercentage = css::specified::LengthPercentage<>;

    Variant<Number, LengthPercentage> _value {Number {0}};
    LengthDirection _direction {LengthDirection::Unspecified};

  public:
    /// @brief The number 0.
    explicit Length(LengthDirection direction = LengthDirection::Unspecified) noexcept;

    /// @brief @p string's length, or the number 0 if it isn't one.
    Length(LengthDirection direction, DOMStringView string) noexcept;

    /// @brief A number of user units.
    Length(LengthDirection direction, float number) noexcept;

    /// @brief A length or percentage of @p factor in @p unit.
    Length(LengthDirection direction, float factor, css::LengthPercentageUnit unit) noexcept;

    /// @brief Parses @p string with the CSS syntax `[ <number> | <length> | <percentage> ]`.
    /// @return The length, or null if @p string isn't one.
    KRYS_NODISCARD static Maybe<Length> Parse(LengthDirection direction, DOMStringView string) noexcept;

    /// @brief A length attribute's value: @p string's length, or else @p fallback's (or 0).
    /// @param negativeLengths Whether a negative length is used, or @p fallback instead.
    KRYS_NODISCARD static Length FromAttribute(LengthDirection direction, DOMStringView string,
                                               NegativeLengths negativeLengths = NegativeLengths::Allow,
                                               Maybe<DOMStringView> fallback = null) noexcept;

    /// @brief @p userUnits converted to @p unit (or a number, if null) in @p context.
    /// @return The length, or null if the conversion isn't possible there.
    KRYS_NODISCARD static Maybe<Length> FromUserUnits(const LengthContext &context, LengthDirection direction,
                                                      float userUnits,
                                                      Maybe<css::LengthPercentageUnit> unit) noexcept;

    KRYS_NODISCARD LengthDirection Direction() const noexcept
    {
      return _direction;
    }

    KRYS_NODISCARD bool IsNumber() const noexcept
    {
      return std::holds_alternative<Number>(_value);
    }

    KRYS_NODISCARD bool IsPercentage() const noexcept;

    KRYS_NODISCARD bool IsCalc() const noexcept;

    /// @brief The unit of a scalar length or percentage; null for a number or `calc()`.
    KRYS_NODISCARD Maybe<css::LengthPercentageUnit> Unit() const noexcept;

    KRYS_NODISCARD bool IsZero() const noexcept;

    /// @brief Whether what the length resolves to depends on the element's style or SVG viewport.
    KRYS_NODISCARD bool IsRelative() const noexcept;

    /// @brief The numeric factor before the unit, or the number; 0 for `calc()`.
    KRYS_NODISCARD float Factor() const noexcept;

    /// @brief Sets the numeric factor, or the number; makes a `calc()` the number @p factor.
    void SetFactor(float factor) noexcept;

    /// @brief The length in user units in @p context; null if it can't be resolved there.
    KRYS_NODISCARD Maybe<float> ToUserUnits(const LengthContext &context) const noexcept;

    /// @brief The length in user units in @p context, or 0 if it can't be resolved there.
    KRYS_NODISCARD float Value(const LengthContext &context) const noexcept
    {
      return ToUserUnits(context).value_or(0);
    }

    /// @brief Sets the length to @p userUnits in @p context, keeping its unit (a `calc()` becomes a number).
    /// @return Whether the unit can be resolved in @p context; if not, the length is unchanged.
    bool SetUserUnits(const LengthContext &context, float userUnits) noexcept;

    /// @brief The length as a fraction of the object bounding box: percentages over 100, numbers as they are.
    // FIXME: Other units should resolve in user space first.
    KRYS_NODISCARD float Fraction() const noexcept;

    KRYS_NODISCARD DOMString ToString() const noexcept;

    KRYS_NODISCARD friend bool operator==(const Length &, const Length &) noexcept = default;
  };
}
