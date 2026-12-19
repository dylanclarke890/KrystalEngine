#include "Krystal.Web/SVG/SVGAngle.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/SVG/PropertyTestUtils.hpp"
#include "Krystal.Web/DOM/Types/ExceptionOr.hpp"
#include <numbers>

namespace krys::web::svg::tests
{
  using Catch::Approx;

  TEST_CASE("SVGAngle: unitType", "[SVG][SVGAngle][svg2:__svg__SVGAngle__unitType]")
  {
    auto angle = SVGAngle::Create();
    CHECK(angle->UnitType() == SVGAngle::SVG_ANGLETYPE_UNSPECIFIED);
    auto type = [&](DOMStringView string)
    {
      REQUIRE_FALSE(angle->SetValueAsString(string).HasException());
      return angle->UnitType();
    };
    CHECK(type(u8"1") == SVGAngle::SVG_ANGLETYPE_UNSPECIFIED);
    CHECK(type(u8"1deg") == SVGAngle::SVG_ANGLETYPE_DEG);
    CHECK(type(u8"1rad") == SVGAngle::SVG_ANGLETYPE_RAD);
    CHECK(type(u8"1grad") == SVGAngle::SVG_ANGLETYPE_GRAD);
    // "For example, for an <angle> with a turn unit, SVG_ANGLETYPE_UNKNOWN would be returned."
    CHECK(type(u8"1turn") == SVGAngle::SVG_ANGLETYPE_UNKNOWN);
  }

  TEST_CASE("SVGAngle: value", "[SVG][SVGAngle][svg2:__svg__SVGAngle__value]")
  {
    auto angle = SVGAngle::Create();
    REQUIRE_FALSE(angle->SetValueAsString(u8"0.25turn").HasException());
    CHECK(angle->ValueForBindings() == Approx(90));
    // Setting the value keeps the unit, as Chrome and Firefox do (see DIFFERENCES.md).
    REQUIRE_FALSE(angle->NewValueSpecifiedUnits(SVGAngle::SVG_ANGLETYPE_GRAD, 50).HasException());
    REQUIRE_FALSE(angle->SetValueForBindings(90).HasException());
    CHECK(angle->UnitType() == SVGAngle::SVG_ANGLETYPE_GRAD);
    CHECK(angle->ValueInSpecifiedUnits() == Approx(100));
  }

  TEST_CASE(
    "SVGAngle: valueInSpecifiedUnits and valueAsString",
    "[SVG][SVGAngle][svg2:__svg__SVGAngle__valueInSpecifiedUnits][svg2:__svg__SVGAngle__valueAsString]")
  {
    auto angle = SVGAngle::Create();
    REQUIRE_FALSE(angle->SetValueAsString(u8"3rad").HasException());
    CHECK(angle->ValueInSpecifiedUnits() == 3);
    REQUIRE_FALSE(angle->SetValueInSpecifiedUnits(2).HasException());
    CHECK(angle->ValueAsString() == u8"2rad");
    CHECK(angle->SetValueAsString(u8"") == ExceptionCode::SyntaxError);
    CHECK(angle->SetValueAsString(u8"2px") == ExceptionCode::SyntaxError);
    CHECK(angle->ValueAsString() == u8"2rad");
  }

  TEST_CASE("SVGAngle: newValueSpecifiedUnits and convertToSpecifiedUnits",
            "[SVG][SVGAngle][svg2:__svg__SVGAngle__newValueSpecifiedUnits][svg2:__svg__SVGAngle__"
            "convertToSpecifiedUnits]")
  {
    auto angle = SVGAngle::Create();
    REQUIRE_FALSE(angle->NewValueSpecifiedUnits(SVGAngle::SVG_ANGLETYPE_DEG, 180).HasException());
    REQUIRE_FALSE(angle->ConvertToSpecifiedUnits(SVGAngle::SVG_ANGLETYPE_RAD).HasException());
    CHECK(angle->UnitType() == SVGAngle::SVG_ANGLETYPE_RAD);
    CHECK(angle->ValueInSpecifiedUnits() == Approx(std::numbers::pi));
    REQUIRE_FALSE(angle->ConvertToSpecifiedUnits(SVGAngle::SVG_ANGLETYPE_GRAD).HasException());
    CHECK(angle->ValueInSpecifiedUnits() == Approx(200));
    REQUIRE_FALSE(angle->ConvertToSpecifiedUnits(SVGAngle::SVG_ANGLETYPE_UNSPECIFIED).HasException());
    CHECK(angle->UnitType() == SVGAngle::SVG_ANGLETYPE_UNSPECIFIED);
    CHECK(angle->ValueInSpecifiedUnits() == Approx(180));

    // Turns, which the table doesn't have, and unknown are refused.
    constexpr uint16 turn = 5;
    auto code = ExceptionCode::NotSupportedError;
    CHECK(angle->NewValueSpecifiedUnits(turn, 1) == code);
    CHECK(angle->NewValueSpecifiedUnits(SVGAngle::SVG_ANGLETYPE_UNKNOWN, 1) == code);
    CHECK(angle->ConvertToSpecifiedUnits(turn) == code);
    CHECK(angle->ConvertToSpecifiedUnits(SVGAngle::SVG_ANGLETYPE_UNKNOWN) == code);

    // A turn converts like any other angle.
    REQUIRE_FALSE(angle->SetValueAsString(u8"0.5turn").HasException());
    REQUIRE_FALSE(angle->ConvertToSpecifiedUnits(SVGAngle::SVG_ANGLETYPE_DEG).HasException());
    CHECK(angle->ValueAsString() == u8"180deg");
  }

  TEST_CASE("SVGAngle: read-only angles", "[SVG][SVGAngle]")
  {
    RecordingPropertyOwner owner;
    auto angle = SVGAngle::Create(&owner, svg::PropertyAccess::ReadOnly);
    auto code = ExceptionCode::NoModificationAllowedError;
    CHECK(angle->SetValueForBindings(1) == code);
    CHECK(angle->SetValueInSpecifiedUnits(1) == code);
    CHECK(angle->SetValueAsString(u8"1deg") == code);
    CHECK(angle->NewValueSpecifiedUnits(SVGAngle::SVG_ANGLETYPE_DEG, 1) == code);
    CHECK(angle->ConvertToSpecifiedUnits(SVGAngle::SVG_ANGLETYPE_DEG) == code);
    CHECK(owner.Committed.empty());
  }
}
