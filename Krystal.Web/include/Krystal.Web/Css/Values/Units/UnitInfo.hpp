#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/Css/Values/Units/NumericKind.hpp"
#include "Krystal.Web/Css/Values/Units/UnitRatios.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"

namespace krys::web::css
{
  /// @brief What a length is relative to.
  enum class LengthBasis : uint8
  {
    /// @brief Nothing: an absolute length.
    Absolute,
    Font,
    RootFont,
    Viewport,
    Container,
  };

  consteval LengthBasis MaxEnumValue(LengthBasis) noexcept
  {
    return LengthBasis::Container;
  }

  /// @brief What's known about a unit.
  struct UnitInfo
  {
    /// @brief The unit as it's written and serialised, in lowercase; empty for `Unknown`, numbers and
    /// integers. `QuirkyEm` serialises as `em`, but is written `__qem`.
    utf8_stringview Name;
    /// @brief The quantity the unit measures; null for `Unknown`.
    Maybe<NumericKind> Quantity;
    /// @brief For a length, what it's relative to.
    LengthBasis Basis {LengthBasis::Absolute};
    /// @brief The fixed factor from the unit to its quantity's canonical unit; null when there isn't one,
    /// such as for relative lengths.
    Maybe<double> ScaleToCanonical;
  };

  /// @brief The facts about @p unit: the one place they're stated.
  KRYS_NODISCARD constexpr UnitInfo UnitInfoFor(UnitType unit) noexcept
  {
    using enum UnitType;
    constexpr auto Length = NumericKind::Length;
    switch (unit)
    {
      case Number:     return {u8"", NumericKind::Number};
      case Integer:    return {u8"", NumericKind::Integer};
      case Percentage: return {u8"%", NumericKind::Percentage};

      case px:         return {u8"px", Length, LengthBasis::Absolute, 1.0};
      case cm:         return {u8"cm", Length, LengthBasis::Absolute, pxPerCm};
      case mm:         return {u8"mm", Length, LengthBasis::Absolute, pxPerMm};
      case Q:          return {u8"q", Length, LengthBasis::Absolute, pxPerQ};
      case in:         return {u8"in", Length, LengthBasis::Absolute, pxPerInch};
      case pt:         return {u8"pt", Length, LengthBasis::Absolute, pxPerPt};
      case pc:         return {u8"pc", Length, LengthBasis::Absolute, pxPerPc};

      case em:         return {u8"em", Length, LengthBasis::Font};
      case ex:         return {u8"ex", Length, LengthBasis::Font};
      case cap:        return {u8"cap", Length, LengthBasis::Font};
      case ch:         return {u8"ch", Length, LengthBasis::Font};
      case ic:         return {u8"ic", Length, LengthBasis::Font};
      case lh:         return {u8"lh", Length, LengthBasis::Font};
      case QuirkyEm:   return {u8"em", Length, LengthBasis::Font};

      case rem:        return {u8"rem", Length, LengthBasis::RootFont};
      case rex:        return {u8"rex", Length, LengthBasis::RootFont};
      case rcap:       return {u8"rcap", Length, LengthBasis::RootFont};
      case rch:        return {u8"rch", Length, LengthBasis::RootFont};
      case ric:        return {u8"ric", Length, LengthBasis::RootFont};
      case rlh:        return {u8"rlh", Length, LengthBasis::RootFont};

      case vw:         return {u8"vw", Length, LengthBasis::Viewport};
      case vh:         return {u8"vh", Length, LengthBasis::Viewport};
      case vi:         return {u8"vi", Length, LengthBasis::Viewport};
      case vb:         return {u8"vb", Length, LengthBasis::Viewport};
      case vmin:       return {u8"vmin", Length, LengthBasis::Viewport};
      case vmax:       return {u8"vmax", Length, LengthBasis::Viewport};
      case svw:        return {u8"svw", Length, LengthBasis::Viewport};
      case svh:        return {u8"svh", Length, LengthBasis::Viewport};
      case svi:        return {u8"svi", Length, LengthBasis::Viewport};
      case svb:        return {u8"svb", Length, LengthBasis::Viewport};
      case svmin:      return {u8"svmin", Length, LengthBasis::Viewport};
      case svmax:      return {u8"svmax", Length, LengthBasis::Viewport};
      case lvw:        return {u8"lvw", Length, LengthBasis::Viewport};
      case lvh:        return {u8"lvh", Length, LengthBasis::Viewport};
      case lvi:        return {u8"lvi", Length, LengthBasis::Viewport};
      case lvb:        return {u8"lvb", Length, LengthBasis::Viewport};
      case lvmin:      return {u8"lvmin", Length, LengthBasis::Viewport};
      case lvmax:      return {u8"lvmax", Length, LengthBasis::Viewport};
      case dvw:        return {u8"dvw", Length, LengthBasis::Viewport};
      case dvh:        return {u8"dvh", Length, LengthBasis::Viewport};
      case dvi:        return {u8"dvi", Length, LengthBasis::Viewport};
      case dvb:        return {u8"dvb", Length, LengthBasis::Viewport};
      case dvmin:      return {u8"dvmin", Length, LengthBasis::Viewport};
      case dvmax:      return {u8"dvmax", Length, LengthBasis::Viewport};

      case cqw:        return {u8"cqw", Length, LengthBasis::Container};
      case cqh:        return {u8"cqh", Length, LengthBasis::Container};
      case cqi:        return {u8"cqi", Length, LengthBasis::Container};
      case cqb:        return {u8"cqb", Length, LengthBasis::Container};
      case cqmin:      return {u8"cqmin", Length, LengthBasis::Container};
      case cqmax:      return {u8"cqmax", Length, LengthBasis::Container};

      // @see https://drafts.csswg.org/css-values-4/#angles
      case deg:        return {u8"deg", NumericKind::Angle, {}, 1.0};
      case rad:        return {u8"rad", NumericKind::Angle, {}, degreesPerRadianDouble};
      case grad:       return {u8"grad", NumericKind::Angle, {}, degreesPerGradientDouble};
      case turn:       return {u8"turn", NumericKind::Angle, {}, degreesPerTurnDouble};

      case s:          return {u8"s", NumericKind::Time, {}, 1.0};
      case ms:         return {u8"ms", NumericKind::Time, {}, secsPerMs};

      case hz:         return {u8"hz", NumericKind::Frequency, {}, 1.0};
      case khz:        return {u8"khz", NumericKind::Frequency, {}, hertzPerKilohertz};

      case dppx:       return {u8"dppx", NumericKind::Resolution, {}, 1.0};
      case x:          return {u8"x", NumericKind::Resolution, {}, dppxPerX};
      case dpi:        return {u8"dpi", NumericKind::Resolution, {}, dppxPerDpi};
      case dpcm:       return {u8"dpcm", NumericKind::Resolution, {}, dppxPerDpcm};

      // @see https://drafts.csswg.org/css-grid/#fr-unit
      case fr:         return {u8"fr", NumericKind::Flex};

      case Unknown:    return {};
    }
    krys_unreachable();
  }

  /// @brief The unit a dimension token's unit names, ignoring ASCII case.
  /// @return `UnitType::Unknown` if it names none.
  KRYS_NODISCARD constexpr UnitType ParseUnitType(utf8_stringview name) noexcept
  {
    auto equalsIgnoringCase = [&](utf8_stringview lowercase)
    {
      if (lowercase.size() != name.size())
      {
        return false;
      }
      for (size_t i = 0; i < name.size(); ++i)
      {
        if (text::ToASCIILower(name[i]) != lowercase[i])
        {
          return false;
        }
      }
      return true;
    };

    if (equalsIgnoringCase(u8"__qem"))
    {
      return UnitType::QuirkyEm;
    }
    for (auto i = 0uz; i <= ToUnderlying(MaxEnumValue(UnitType {})); ++i)
    {
      auto unit = static_cast<UnitType>(i);
      auto info = UnitInfoFor(unit);
      // `%` is a token of its own, not a dimension's unit.
      if (!info.Name.empty() && unit != UnitType::Percentage && unit != UnitType::QuirkyEm
          && equalsIgnoringCase(info.Name))
      {
        return unit;
      }
    }
    return UnitType::Unknown;
  }

  /// @brief @p unit as it's serialised after a number: empty for `Unknown`, numbers and integers.
  KRYS_NODISCARD constexpr utf8_stringview UnitTypeString(UnitType unit) noexcept
  {
    return UnitInfoFor(unit).Name;
  }

  KRYS_NODISCARD constexpr bool IsLength(UnitType unit) noexcept
  {
    return UnitInfoFor(unit).Quantity == NumericKind::Length;
  }

  /// @brief Whether @p unit is a length relative to a font, the root's included.
  /// @see https://drafts.csswg.org/css-values-4/#font-relative-lengths
  KRYS_NODISCARD constexpr bool IsFontRelativeLength(UnitType unit) noexcept
  {
    auto basis = UnitInfoFor(unit).Basis;
    return IsLength(unit) && (basis == LengthBasis::Font || basis == LengthBasis::RootFont);
  }

  KRYS_NODISCARD constexpr bool IsRootFontRelativeLength(UnitType unit) noexcept
  {
    return IsLength(unit) && UnitInfoFor(unit).Basis == LengthBasis::RootFont;
  }

  /// @brief Whether @p unit is an absolute length, which no font affects.
  /// @see https://drafts.csswg.org/css-values-4/#absolute-lengths
  KRYS_NODISCARD constexpr bool IsFontIndependentLength(UnitType unit) noexcept
  {
    return IsLength(unit) && UnitInfoFor(unit).Basis == LengthBasis::Absolute;
  }

  /// @brief The quantity @p unit measures; null for `UnitType::Unknown`.
  KRYS_NODISCARD constexpr Maybe<NumericKind> NumericKindForUnitType(UnitType unit) noexcept
  {
    return UnitInfoFor(unit).Quantity;
  }
}
