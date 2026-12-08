#include "Krystal.Web/Css/Values/Units/UnitTraits.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Values/Units/AnglePercentageUnit.hpp"
#include "Krystal.Web/Css/Values/Units/AngleUnit.hpp"
#include "Krystal.Web/Css/Values/Units/FlexUnit.hpp"
#include "Krystal.Web/Css/Values/Units/FrequencyUnit.hpp"
#include "Krystal.Web/Css/Values/Units/IntegerUnit.hpp"
#include "Krystal.Web/Css/Values/Units/LengthPercentageUnit.hpp"
#include "Krystal.Web/Css/Values/Units/LengthUnit.hpp"
#include "Krystal.Web/Css/Values/Units/NumberUnit.hpp"
#include "Krystal.Web/Css/Values/Units/PercentageUnit.hpp"
#include "Krystal.Web/Css/Values/Units/ResolutionUnit.hpp"
#include "Krystal.Web/Css/Values/Units/TimeUnit.hpp"
#include "Krystal.Web/Css/Values/Units/UnitConversion.hpp"
#include "Krystal.Web/Css/Values/Units/UnitInfo.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("PrimitiveUnits(concepts)", "[CSS][Primitives][Units]")
  {
    STATIC_CHECK(UnitEnum<IntegerUnit>);
    STATIC_CHECK(UnitEnum<LengthUnit>);
    // Regression: the traits used lowercase names, so AnglePercentageUnit wasn't a UnitEnum.
    STATIC_CHECK(UnitEnum<AnglePercentageUnit>);
    STATIC_CHECK(UnitEnum<LengthPercentageUnit>);

    STATIC_CHECK(SingleValueUnitEnum<NumberUnit>);
    STATIC_CHECK(SingleValueUnitEnum<FlexUnit>);
    STATIC_CHECK_FALSE(SingleValueUnitEnum<LengthUnit>);

    STATIC_CHECK(CompositeUnitEnum<AnglePercentageUnit>);
    STATIC_CHECK_FALSE(CompositeUnitEnum<AngleUnit>);

    STATIC_CHECK(NestedUnitEnumOf<AngleUnit, AnglePercentageUnit>);
    STATIC_CHECK(NestedUnitEnumOf<PercentageUnit, LengthPercentageUnit>);
    STATIC_CHECK_FALSE(NestedUnitEnumOf<AngleUnit, LengthPercentageUnit>);
  }

  TEST_CASE("PrimitiveUnits(traits)", "[CSS][Primitives][Units]")
  {
    STATIC_CHECK(UnitTraits<IntegerUnit>::Category == Category::Integer);
    STATIC_CHECK(UnitTraits<LengthUnit>::Category == Category::Length);
    STATIC_CHECK(UnitTraits<LengthPercentageUnit>::Category == Category::LengthPercentage);
    STATIC_CHECK(UnitTraits<AnglePercentageUnit>::Category == Category::AnglePercentage);

    STATIC_CHECK(UnitTraits<LengthUnit>::Count == 50);
    STATIC_CHECK(UnitTraits<LengthPercentageUnit>::Count == 51);
    STATIC_CHECK(UnitTraits<AnglePercentageUnit>::Count == 5);

    STATIC_CHECK(UnitTraits<LengthUnit>::Canonical == LengthUnit::Px);
    STATIC_CHECK(UnitTraits<AngleUnit>::Canonical == AngleUnit::Deg);
    STATIC_CHECK(UnitTraits<ResolutionUnit>::Canonical == ResolutionUnit::Dppx);

    STATIC_CHECK(UnitTraits<ResolutionUnit>::IsValidRangeForCategory(NonNegative));
    STATIC_CHECK_FALSE(UnitTraits<ResolutionUnit>::IsValidRangeForCategory(All));
  }

  TEST_CASE("PrimitiveUnits(UnitType round trips)", "[CSS][Primitives][Units]")
  {
    // Every UnitType that maps to a unit maps back to itself.
    for (size_t i = 0uz; i < (ToUnderlying(MaxEnumValue(UnitType {})) + 1uz); ++i)
    {
      auto unitType = static_cast<UnitType>(i);
      INFO(i);

      if (auto unit = ToUnit<LengthUnit>(unitType))
      {
        CHECK(ToUnitType(*unit) == unitType);
        CHECK(ToUnit<LengthPercentageUnit>(unitType).has_value());
      }
      if (auto unit = ToUnit<LengthPercentageUnit>(unitType))
      {
        CHECK(ToUnitType(*unit) == unitType);
      }
      if (auto unit = ToUnit<AngleUnit>(unitType))
      {
        CHECK(ToUnitType(*unit) == unitType);
      }
      if (auto unit = ToUnit<AnglePercentageUnit>(unitType))
      {
        CHECK(ToUnitType(*unit) == unitType);
      }
      if (auto unit = ToUnit<TimeUnit>(unitType))
      {
        CHECK(ToUnitType(*unit) == unitType);
      }
      if (auto unit = ToUnit<FrequencyUnit>(unitType))
      {
        CHECK(ToUnitType(*unit) == unitType);
      }
      if (auto unit = ToUnit<ResolutionUnit>(unitType))
      {
        CHECK(ToUnitType(*unit) == unitType);
      }
    }

    CHECK(ToUnit<LengthUnit>(UnitType::QuirkyEm) == LengthUnit::QuirkyEm);
    CHECK(ToUnit<LengthUnit>(UnitType::Percentage) == null);
    CHECK(ToUnit<LengthPercentageUnit>(UnitType::Percentage) == LengthPercentageUnit::Percentage);
    CHECK(ToUnit<AngleUnit>(UnitType::px) == null);
    CHECK(ToUnit<IntegerUnit>(UnitType::Integer) == IntegerUnit::Integer);
    CHECK(ToUnit<NumberUnit>(UnitType::Integer) == null);
  }

  TEST_CASE("PrimitiveUnits(length predicates)", "[CSS][Primitives][Units]")
  {
    // The predicates are Units.hpp's, through the unit's UnitType.
    STATIC_CHECK(IsFontRelativeLength(ToUnitType(LengthUnit::Em)));
    // Regression: QuirkyEm was missing from LengthUnit.
    STATIC_CHECK(IsFontRelativeLength(ToUnitType(LengthUnit::QuirkyEm)));
    STATIC_CHECK(IsFontRelativeLength(ToUnitType(LengthUnit::Rem)));
    STATIC_CHECK(IsRootFontRelativeLength(ToUnitType(LengthUnit::Rem)));
    STATIC_CHECK_FALSE(IsRootFontRelativeLength(ToUnitType(LengthUnit::Em)));

    STATIC_CHECK_FALSE(ConversionToCanonicalUnitRequiresConversionData(LengthUnit::Px));
    // Absolute lengths have a fixed ratio to px.
    STATIC_CHECK_FALSE(ConversionToCanonicalUnitRequiresConversionData(LengthUnit::In));
    STATIC_CHECK(ConversionToCanonicalUnitRequiresConversionData(LengthUnit::Em));
    STATIC_CHECK(ConversionToCanonicalUnitRequiresConversionData(LengthUnit::QuirkyEm));
    STATIC_CHECK_FALSE(ConversionToCanonicalUnitRequiresConversionData(LengthPercentageUnit::Percentage));
    STATIC_CHECK(ConversionToCanonicalUnitRequiresConversionData(LengthPercentageUnit::Vh));
    STATIC_CHECK_FALSE(ConversionToCanonicalUnitRequiresConversionData(AngleUnit::Turn));
  }

  TEST_CASE("PrimitiveUnits(casts)", "[CSS][Primitives][Units]")
  {
    STATIC_CHECK(UnitUpcast<AnglePercentageUnit>(AngleUnit::Grad) == AnglePercentageUnit::Grad);
    STATIC_CHECK(UnitUpcast<AnglePercentageUnit>(PercentageUnit::Percentage)
                 == AnglePercentageUnit::Percentage);

    // Composite units mirror their nested units' values, so every length keeps its UnitType.
    for (size_t i = 0uz; i < UnitTraits<LengthUnit>::Count; ++i)
    {
      INFO(i);
      auto unit = static_cast<LengthUnit>(i);
      auto upcast = UnitUpcast<LengthPercentageUnit>(unit);
      CHECK(ToUnitType(upcast) == ToUnitType(unit));
    }

    auto describe = [](LengthPercentageUnit unit)
    {
      return SwitchOnUnitType(unit, [](LengthUnit) { return 1; }, [](PercentageUnit) { return 2; });
    };
    CHECK(describe(LengthPercentageUnit::Px) == 1);
    CHECK(describe(LengthPercentageUnit::Percentage) == 2);
  }

  TEST_CASE("PrimitiveUnits(conversions)", "[CSS][Primitives][Units]")
  {
    CHECK(ConvertUnit<AngleUnit::Deg>(1.0, AngleUnit::Turn) == Catch::Approx(360.0));
    CHECK(ConvertUnit<AngleUnit::Turn>(180.0, AngleUnit::Deg) == Catch::Approx(0.5));
    CHECK(ConvertUnit<AngleUnit::Rad>(200.0, AngleUnit::Grad) == Catch::Approx(3.14159265358979));
    CHECK(ConvertUnit<AngleUnit::Grad>(90.0, AngleUnit::Deg) == Catch::Approx(100.0));
    CHECK(ConvertUnit<AngleUnit::Deg>(1.0, AngleUnit::Deg) == 1.0);
    CHECK(ConvertUnit<LengthUnit::Px>(1.0f, LengthUnit::In) == Catch::Approx(96.0f));

    CHECK(ConvertUnit<TimeUnit::Ms>(2.0, TimeUnit::S) == Catch::Approx(2000.0));
    CHECK(ConvertUnit<TimeUnit::S>(250.0, TimeUnit::Ms) == Catch::Approx(0.25));

    CHECK(ConvertUnit<FrequencyUnit::Hz>(1.5, FrequencyUnit::Khz) == Catch::Approx(1500.0));
    CHECK(ConvertUnit<FrequencyUnit::Khz>(500.0, FrequencyUnit::Hz) == Catch::Approx(0.5));

    CHECK(ConvertUnit<ResolutionUnit::Dpi>(1.0, ResolutionUnit::Dppx) == Catch::Approx(96.0));
    CHECK(ConvertUnit<ResolutionUnit::Dppx>(2.0, ResolutionUnit::X) == Catch::Approx(2.0));
    CHECK(ConvertUnit<ResolutionUnit::Dpcm>(96.0, ResolutionUnit::Dpi) == Catch::Approx(96.0 / 2.54));
  }

  TEST_CASE("PrimitiveUnits(unit strings)", "[CSS][Primitives][Units]")
  {
    CHECK(UnitString(IntegerUnit::Integer).empty());
    CHECK(UnitString(PercentageUnit::Percentage) == u8"%");
    CHECK(UnitString(LengthUnit::Px) == u8"px");
    CHECK(UnitString(LengthUnit::Q) == u8"q");
    CHECK(UnitString(LengthUnit::QuirkyEm) == u8"em");
    CHECK(UnitString(AngleUnit::Turn) == u8"turn");
    CHECK(UnitString(TimeUnit::Ms) == u8"ms");
    CHECK(UnitString(FrequencyUnit::Khz) == u8"khz");
    CHECK(UnitString(ResolutionUnit::X) == u8"x");
    CHECK(UnitString(FlexUnit::Fr) == u8"fr");
  }
}
