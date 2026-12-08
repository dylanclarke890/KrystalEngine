#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/NumericCategory.hpp"
#include "Krystal.Web/Css/Values/Units/UnitInfo.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"

namespace krys::web::css
{
  /// @brief The unit that the units of @p category convert to: `UnitType::Number` for integers and numbers,
  /// and `UnitType::Unknown` for the mixed categories.
  KRYS_NODISCARD constexpr UnitType CanonicalUnitTypeForCategory(Category category) noexcept
  {
    switch (category)
    {
      case Category::Integer:
      case Category::Number:           return UnitType::Number;
      case Category::Percentage:       return UnitType::Percentage;
      case Category::Length:           return UnitType::px;
      case Category::Angle:            return UnitType::deg;
      case Category::Time:             return UnitType::s;
      case Category::Frequency:        return UnitType::hz;
      case Category::Resolution:       return UnitType::dppx;
      case Category::Flex:             return UnitType::fr;
      case Category::LengthPercentage:
      case Category::AnglePercentage:  return UnitType::Unknown;
    }
    krys_unreachable();
  }

  /// @brief The unit @p unit converts to; `UnitType::Unknown` for relative lengths, which only resolve with a
  /// context, and for `UnitType::Unknown`.
  KRYS_NODISCARD constexpr UnitType CanonicalUnitTypeForUnitType(UnitType unit) noexcept
  {
    auto info = UnitInfoFor(unit);
    if (!info.Quantity || (info.Quantity == Category::Length && info.Basis != LengthBasis::Absolute))
    {
      return UnitType::Unknown;
    }
    return CanonicalUnitTypeForCategory(*info.Quantity);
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
