#include "Krystal.Web/Css/Values/Units/UnitConversion.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"
#include <numbers>

namespace krys::web::css::tests
{
  TEST_CASE("CanonicalUnitTypeForCategory", "[CSS][Units]")
  {
    CHECK(CanonicalUnitTypeForCategory(Category::Integer) == UnitType::Number);
    CHECK(CanonicalUnitTypeForCategory(Category::Number) == UnitType::Number);
    CHECK(CanonicalUnitTypeForCategory(Category::Percentage) == UnitType::Percentage);
    CHECK(CanonicalUnitTypeForCategory(Category::Length) == UnitType::px);
    CHECK(CanonicalUnitTypeForCategory(Category::Angle) == UnitType::deg);
    CHECK(CanonicalUnitTypeForCategory(Category::Time) == UnitType::s);
    CHECK(CanonicalUnitTypeForCategory(Category::Frequency) == UnitType::hz);
    CHECK(CanonicalUnitTypeForCategory(Category::Resolution) == UnitType::dppx);
    CHECK(CanonicalUnitTypeForCategory(Category::Flex) == UnitType::fr);
    CHECK(CanonicalUnitTypeForCategory(Category::LengthPercentage) == UnitType::Unknown);
    CHECK(CanonicalUnitTypeForCategory(Category::AnglePercentage) == UnitType::Unknown);
  }

  TEST_CASE("CanonicalUnitTypeForUnitType", "[CSS][Units]")
  {
    CHECK(CanonicalUnitTypeForUnitType(UnitType::cm) == UnitType::px);
    CHECK(CanonicalUnitTypeForUnitType(UnitType::px) == UnitType::px);
    CHECK(CanonicalUnitTypeForUnitType(UnitType::turn) == UnitType::deg);
    CHECK(CanonicalUnitTypeForUnitType(UnitType::ms) == UnitType::s);
    CHECK(CanonicalUnitTypeForUnitType(UnitType::khz) == UnitType::hz);
    CHECK(CanonicalUnitTypeForUnitType(UnitType::dpi) == UnitType::dppx);
    CHECK(CanonicalUnitTypeForUnitType(UnitType::Integer) == UnitType::Number);
    CHECK(CanonicalUnitTypeForUnitType(UnitType::em) == UnitType::Unknown);
    CHECK(CanonicalUnitTypeForUnitType(UnitType::vw) == UnitType::Unknown);
    CHECK(CanonicalUnitTypeForUnitType(UnitType::cqw) == UnitType::Unknown);
    CHECK(CanonicalUnitTypeForUnitType(UnitType::Unknown) == UnitType::Unknown);
  }

  TEST_CASE("ConversionToCanonicalUnitsScaleFactor", "[CSS][Units]")
  {
    CHECK(ConversionToCanonicalUnitsScaleFactor(UnitType::px) == 1.0);
    CHECK(ConversionToCanonicalUnitsScaleFactor(UnitType::in) == 96.0);
    CHECK(*ConversionToCanonicalUnitsScaleFactor(UnitType::cm) == Catch::Approx(96.0 / 2.54));
    CHECK(*ConversionToCanonicalUnitsScaleFactor(UnitType::mm) == Catch::Approx(96.0 / 25.4));
    CHECK(*ConversionToCanonicalUnitsScaleFactor(UnitType::Q) == Catch::Approx(96.0 / 101.6));
    CHECK(*ConversionToCanonicalUnitsScaleFactor(UnitType::pt) == Catch::Approx(96.0 / 72.0));
    CHECK(*ConversionToCanonicalUnitsScaleFactor(UnitType::pc) == Catch::Approx(16.0));
    CHECK(ConversionToCanonicalUnitsScaleFactor(UnitType::turn) == 360.0);
    CHECK(*ConversionToCanonicalUnitsScaleFactor(UnitType::grad) == Catch::Approx(0.9));
    CHECK(*ConversionToCanonicalUnitsScaleFactor(UnitType::rad) == Catch::Approx(57.29577951));
    CHECK(*ConversionToCanonicalUnitsScaleFactor(UnitType::ms) == Catch::Approx(0.001));
    CHECK(ConversionToCanonicalUnitsScaleFactor(UnitType::khz) == 1000.0);
    CHECK(*ConversionToCanonicalUnitsScaleFactor(UnitType::dpi) == Catch::Approx(1.0 / 96.0));
    CHECK(*ConversionToCanonicalUnitsScaleFactor(UnitType::dpcm) == Catch::Approx(2.54 / 96.0));
    // Units without a fixed factor have none.
    CHECK_FALSE(ConversionToCanonicalUnitsScaleFactor(UnitType::em));
    CHECK_FALSE(ConversionToCanonicalUnitsScaleFactor(UnitType::cqw));
    CHECK_FALSE(ConversionToCanonicalUnitsScaleFactor(UnitType::Number));
    CHECK_FALSE(ConversionToCanonicalUnitsScaleFactor(UnitType::fr));
    CHECK_FALSE(ConversionToCanonicalUnitsScaleFactor(UnitType::Unknown));
  }

  TEST_CASE("ConversionToCanonicalUnitRequiresConversionData", "[CSS][Units]")
  {
    // Relative lengths, which have no fixed ratio to px.
    for (auto unit : {UnitType::em, UnitType::rem, UnitType::lh, UnitType::ch, UnitType::vw, UnitType::svh,
                      UnitType::lvmin, UnitType::dvmax, UnitType::cqw, UnitType::cqmax, UnitType::QuirkyEm})
    {
      INFO(static_cast<int>(unit));
      CHECK(ConversionToCanonicalUnitRequiresConversionData(unit));
    }

    for (auto unit :
         {UnitType::Number, UnitType::Integer, UnitType::Percentage, UnitType::px, UnitType::cm, UnitType::mm,
          UnitType::Q, UnitType::in, UnitType::pt, UnitType::pc, UnitType::deg, UnitType::turn, UnitType::s,
          UnitType::ms, UnitType::hz, UnitType::dppx, UnitType::dpi, UnitType::fr, UnitType::Unknown})
    {
      INFO(static_cast<int>(unit));
      CHECK_FALSE(ConversionToCanonicalUnitRequiresConversionData(unit));
    }
  }

  TEST_CASE("ConvertUnit", "[CSS][Units]")
  {
    constexpr double pi = std::numbers::pi;

    CHECK(ConvertUnit(90.0, UnitType::deg, UnitType::deg) == 90.0);
    CHECK(*ConvertUnit(pi, UnitType::rad, UnitType::deg) == Catch::Approx(180.0));
    CHECK(*ConvertUnit(200.0, UnitType::grad, UnitType::deg) == Catch::Approx(180.0));
    CHECK(*ConvertUnit(0.5, UnitType::turn, UnitType::deg) == Catch::Approx(180.0));
    CHECK(*ConvertUnit(180.0, UnitType::deg, UnitType::rad) == Catch::Approx(pi));
    CHECK(*ConvertUnit(1.0, UnitType::turn, UnitType::rad) == Catch::Approx(2.0 * pi));
    CHECK(*ConvertUnit(90.0, UnitType::deg, UnitType::grad) == Catch::Approx(100.0));
    CHECK(*ConvertUnit(100.0, UnitType::grad, UnitType::turn) == Catch::Approx(0.25));

    CHECK(*ConvertUnit(250.0, UnitType::ms, UnitType::s) == Catch::Approx(0.25));
    CHECK(*ConvertUnit(1.5, UnitType::s, UnitType::ms) == Catch::Approx(1500.0));
    CHECK(*ConvertUnit(2.0, UnitType::khz, UnitType::hz) == Catch::Approx(2000.0));
    CHECK(*ConvertUnit(500.0, UnitType::hz, UnitType::khz) == Catch::Approx(0.5));

    CHECK(*ConvertUnit(2.0, UnitType::x, UnitType::dppx) == Catch::Approx(2.0));
    CHECK(*ConvertUnit(192.0, UnitType::dpi, UnitType::dppx) == Catch::Approx(2.0));
    CHECK(*ConvertUnit(1.0, UnitType::dpcm, UnitType::dpi) == Catch::Approx(2.54));
    CHECK(*ConvertUnit(1.0, UnitType::in, UnitType::cm) == Catch::Approx(2.54));

    // Different quantities, and units without a fixed factor, don't convert.
    CHECK_FALSE(ConvertUnit(1.0, UnitType::deg, UnitType::s));
    CHECK_FALSE(ConvertUnit(1.0, UnitType::em, UnitType::px));
    CHECK_FALSE(ConvertUnit(1.0, UnitType::Number, UnitType::Percentage));
  }
}
