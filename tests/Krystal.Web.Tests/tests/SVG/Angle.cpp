#include "Krystal.Web/SVG/Angle.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include <numbers>

namespace krys::web::svg::tests
{
  using Catch::Approx;

  TEST_CASE("svg::Angle: parsing and serialising", "[SVG][svg::Angle][svg2:InterfaceSVGAngle]")
  {
    CHECK(Angle().ToString() == u8"0");

    auto check = [](DOMStringView string, Maybe<css::AngleUnit> unit, float degrees, DOMStringView serialised)
    {
      INFO(std::string(string.begin(), string.end()));
      auto angle = Angle::Parse(string);
      REQUIRE(angle);
      CHECK(angle->Unit() == unit);
      CHECK(angle->Degrees() == Approx(degrees));
      CHECK(angle->ToString() == serialised);
    };
    // [ <number> | <angle> ], with CSS's syntax: whitespace around the value is fine.
    check(u8"90deg", css::AngleUnit::Deg, 90, u8"90deg");
    check(u8"100grad", css::AngleUnit::Grad, 90, u8"100grad");
    check(u8"0.25turn", css::AngleUnit::Turn, 90, u8"0.25turn");
    check(u8"1.5rad", css::AngleUnit::Rad, static_cast<float>(1.5 * 180 / std::numbers::pi), u8"1.5rad");
    check(u8"-45", null, -45, u8"-45");
    check(u8" 45deg ", css::AngleUnit::Deg, 45, u8"45deg");

    for (auto bad : {u8"", u8"45 deg", u8"45px", u8"deg"})
    {
      CHECK_FALSE(Angle::Parse(bad));
    }
  }

  TEST_CASE("svg::Angle: degrees", "[SVG][svg::Angle]")
  {
    CHECK(Angle::FromDegrees(180, css::AngleUnit::Rad).Factor() == Approx(std::numbers::pi));
    CHECK(Angle::FromDegrees(180, css::AngleUnit::Grad).Factor() == Approx(200));
    CHECK(Angle::FromDegrees(180, css::AngleUnit::Turn).Factor() == Approx(0.5));
    CHECK(Angle::FromDegrees(180, null) == Angle {180});

    // Setting degrees keeps the unit.
    Angle angle {50, css::AngleUnit::Grad};
    angle.SetDegrees(90);
    CHECK(angle.Unit() == css::AngleUnit::Grad);
    CHECK(angle.Factor() == Approx(100));
  }
}
