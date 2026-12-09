#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Units/NumericKind.hpp"
#include "Krystal.Web/Css/Values/Units/UnitInfo.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"

namespace krys::web::css
{
  /// @brief The unit that the units of @p kind convert to: `UnitType::Number` for integers and numbers,
  /// and `UnitType::Unknown` for the mixed kinds.
  KRYS_NODISCARD constexpr UnitType CanonicalUnitTypeForKind(NumericKind kind) noexcept
  {
    switch (kind)
    {
      case NumericKind::Integer:
      case NumericKind::Number:           return UnitType::Number;
      case NumericKind::Percentage:       return UnitType::Percentage;
      case NumericKind::Length:           return UnitType::px;
      case NumericKind::Angle:            return UnitType::deg;
      case NumericKind::Time:             return UnitType::s;
      case NumericKind::Frequency:        return UnitType::hz;
      case NumericKind::Resolution:       return UnitType::dppx;
      case NumericKind::Flex:             return UnitType::fr;
      case NumericKind::LengthPercentage:
      case NumericKind::AnglePercentage:  return UnitType::Unknown;
    }
    krys_unreachable();
  }

  /// @brief The unit @p unit converts to; `UnitType::Unknown` for relative lengths, which only resolve with a
  /// context, and for `UnitType::Unknown`.
  KRYS_NODISCARD constexpr UnitType CanonicalUnitTypeForUnitType(UnitType unit) noexcept
  {
    auto info = UnitInfoFor(unit);
    if (!info.Quantity || (info.Quantity == NumericKind::Length && info.Basis != LengthBasis::Absolute))
    {
      return UnitType::Unknown;
    }
    return CanonicalUnitTypeForKind(*info.Quantity);
  }

  /// @brief The fixed factor from @p unit to its canonical unit, if it has one.
  KRYS_NODISCARD constexpr Maybe<double> ConversionToCanonicalUnitsScaleFactor(UnitType unit) noexcept
  {
    return UnitInfoFor(unit).ScaleToCanonical;
  }

  /// @brief Whether converting @p unit to its canonical unit needs a `ToLengthConversionData`: for the
  /// lengths without a fixed factor to `px`, which are relative.
  KRYS_NODISCARD constexpr bool ConversionToCanonicalUnitRequiresConversionData(UnitType unit) noexcept
  {
    return IsLength(unit) && !UnitInfoFor(unit).ScaleToCanonical;
  }

  /// @brief @p value in @p from converted to @p to, through their canonical unit.
  /// @return Null unless both units measure the same quantity and have fixed factors.
  KRYS_NODISCARD constexpr Maybe<double> ConvertUnit(double value, UnitType from, UnitType to) noexcept
  {
    if (from == to)
    {
      return value;
    }
    auto fromInfo = UnitInfoFor(from);
    auto toInfo = UnitInfoFor(to);
    if (!fromInfo.Quantity || fromInfo.Quantity != toInfo.Quantity || !fromInfo.ScaleToCanonical
        || !toInfo.ScaleToCanonical)
    {
      return null;
    }
    return value * (*fromInfo.ScaleToCanonical / *toInfo.ScaleToCanonical);
  }
}
