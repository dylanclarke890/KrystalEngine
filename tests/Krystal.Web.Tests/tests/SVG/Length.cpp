#include "Krystal.Web/SVG/Length.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include <cmath>

namespace krys::web::svg::tests
{
  using Catch::Approx;
  using css::tests::ResolverFixture;
  using Unit = css::LengthPercentageUnit;

  TEST_CASE("svg::Length: parsing and serialising", "[SVG][svg::Length][svg2:InterfaceSVGLength]")
  {
    Length zero;
    CHECK(zero.IsNumber());
    CHECK(zero.ToString() == u8"0");
    CHECK(zero.IsZero());

    auto check = [](DOMStringView string, Maybe<Unit> unit, DOMStringView serialised)
    {
      INFO(std::string(string.begin(), string.end()));
      auto length = Length::Parse(LengthDirection::Unspecified, string);
      REQUIRE(length);
      CHECK(length->Unit() == unit);
      CHECK(length->ToString() == serialised);
    };
    // [ <number> | <length> | <percentage> ], with CSS's syntax: whitespace around the value is fine.
    check(u8"10", null, u8"10");
    check(u8" 2.5 ", null, u8"2.5");
    check(u8"10px", Unit::Px, u8"10px");
    check(u8"50%", Unit::Percentage, u8"50%");
    check(u8"2em", Unit::Em, u8"2em");
    check(u8"3ex", Unit::Ex, u8"3ex");
    check(u8"1cm", Unit::Cm, u8"1cm");
    check(u8"4mm", Unit::Mm, u8"4mm");
    check(u8"1in", Unit::In, u8"1in");
    check(u8"12pt", Unit::Pt, u8"12pt");
    check(u8"1pc", Unit::Pc, u8"1pc");
    check(u8"2ch", Unit::Ch, u8"2ch");
    check(u8"3rem", Unit::Rem, u8"3rem");
    check(u8"1e2px", Unit::Px, u8"100px");
    // Numbers beyond a float's range are clamped to it.
    auto huge = Length::Parse(LengthDirection::Unspecified, u8"-45e58");
    REQUIRE(huge);
    CHECK(huge->Factor() == -Limits<float>::max());

    // calc() is a length too, with no unit or numeric factor.
    auto calc = Length::Parse(LengthDirection::Unspecified, u8"calc(1px + 2%)");
    REQUIRE(calc);
    CHECK(calc->IsCalc());
    CHECK_FALSE(calc->Unit());
    CHECK(calc->Factor() == 0);

    for (auto bad : {u8"", u8"   ", u8"10 px", u8"10px 2", u8"auto", u8"10deg"})
    {
      CHECK_FALSE(Length::Parse(LengthDirection::Unspecified, bad));
    }
  }

  TEST_CASE("svg::Length: kinds and factors", "[SVG][svg::Length]")
  {
    auto length = [](DOMStringView string)
    {
      return Length {LengthDirection::Unspecified, string};
    };
    CHECK_FALSE(length(u8"5").IsRelative());
    CHECK_FALSE(length(u8"5px").IsRelative());
    CHECK(length(u8"5%").IsRelative());
    CHECK(length(u8"5em").IsRelative());
    CHECK(length(u8"5rem").IsRelative());
    CHECK(length(u8"0px").IsZero());
    CHECK_FALSE(length(u8"1px").IsZero());
    CHECK(length(u8"50%").IsPercentage());

    // The object bounding box takes percentages as fractions and numbers as they are.
    CHECK(length(u8"50%").Fraction() == 0.5f);
    CHECK(length(u8"0.25").Fraction() == 0.25f);

    Length pixels {LengthDirection::Unspecified, 3, Unit::Px};
    CHECK(pixels.ToString() == u8"3px");
    pixels.SetFactor(8);
    CHECK(pixels.ToString() == u8"8px");
    Length calc = length(u8"calc(1px + 1em)");
    calc.SetFactor(4);
    CHECK(calc.ToString() == u8"4");

    CHECK(Length {LengthDirection::Horizontal, u8"1px"} == Length {LengthDirection::Horizontal, 1, Unit::Px});
    CHECK_FALSE(Length {LengthDirection::Horizontal, u8"1px"} == Length {LengthDirection::Vertical, u8"1px"});
  }

  TEST_CASE("svg::Length: attribute values", "[SVG][svg::Length]")
  {
    auto length = Length::FromAttribute(LengthDirection::Horizontal, u8"20%");
    CHECK(length.ToString() == u8"20%");
    CHECK(length.Direction() == LengthDirection::Horizontal);

    // A negative length where they're forbidden keeps its value unless there's a fallback.
    CHECK(Length::FromAttribute(LengthDirection::Horizontal, u8"-1", NegativeLengths::Forbid).ToString()
          == u8"-1");
    CHECK(Length::FromAttribute(LengthDirection::Horizontal, u8"bad").ToString() == u8"0");

    // The fallback replaces a value that failed, a negative one where they're forbidden, or a missing one.
    CHECK(
      Length::FromAttribute(LengthDirection::Horizontal, u8"-1", NegativeLengths::Forbid, u8"100%").ToString()
      == u8"100%");
    CHECK(
      Length::FromAttribute(LengthDirection::Horizontal, DOMStringView {}, NegativeLengths::Allow, u8"100%")
        .ToString()
      == u8"100%");
    CHECK(
      Length::FromAttribute(LengthDirection::Horizontal, u8"5", NegativeLengths::Allow, u8"100%").ToString()
      == u8"5");
  }

  TEST_CASE("svg::Length: user units", "[SVG][svg::Length][svg2:__svg__SVGLength__value]")
  {
    // With a viewport but no element, percentages resolve against the viewport and absolute units by their
    // ratios.
    LengthContext context(nullptr, SizeF(200, 100));
    auto length = [](LengthDirection direction, DOMStringView string)
    {
      return Length {direction, string};
    };
    CHECK(length(LengthDirection::Horizontal, u8"50%").Value(context) == 100);
    CHECK(length(LengthDirection::Vertical, u8"50%").Value(context) == 50);
    CHECK(length(LengthDirection::Unspecified, u8"50%").Value(context)
          == Approx(0.5 * std::sqrt(200.0 * 200 + 100 * 100) / std::sqrt(2.0)));
    CHECK(length(LengthDirection::Unspecified, u8"12").Value(context) == 12);
    CHECK(length(LengthDirection::Unspecified, u8"1in").Value(context) == 96);
    CHECK(length(LengthDirection::Unspecified, u8"1cm").Value(context) == Approx(96 / 2.54));
    CHECK(length(LengthDirection::Unspecified, u8"3pt").Value(context) == 4);

    // Without an element, the viewport is 100 by 100 and font sizes are the initial value's; other relative
    // units can't be resolved.
    LengthContext detached(nullptr);
    CHECK(length(LengthDirection::Horizontal, u8"50%").ToUserUnits(detached) == 50.f);
    CHECK(length(LengthDirection::Unspecified, u8"25%").ToUserUnits(detached) == 25.f);
    CHECK(length(LengthDirection::Unspecified, u8"2em").ToUserUnits(detached) == 32.f);
    CHECK_FALSE(length(LengthDirection::Unspecified, u8"2ex").ToUserUnits(detached));
    CHECK_FALSE(length(LengthDirection::Unspecified, u8"2vw").ToUserUnits(detached));
    CHECK(length(LengthDirection::Unspecified, u8"2vw").Value(detached) == 0);

    SECTION("Converting from user units")
    {
      CHECK(Length::FromUserUnits(context, LengthDirection::Horizontal, 100, Unit::Percentage)->ToString()
            == u8"50%");
      CHECK(Length::FromUserUnits(context, LengthDirection::Horizontal, 48, Unit::In)->ToString()
            == u8"0.5in");
      CHECK(Length::FromUserUnits(context, LengthDirection::Horizontal, 7, null)->ToString() == u8"7");
      CHECK_FALSE(Length::FromUserUnits(detached, LengthDirection::Horizontal, 7, Unit::Ex));

      // Setting user units keeps the unit.
      auto percentage = length(LengthDirection::Horizontal, u8"10%");
      CHECK(percentage.SetUserUnits(context, 50));
      CHECK(percentage.ToString() == u8"25%");
      auto ex = length(LengthDirection::Horizontal, u8"1ex");
      CHECK_FALSE(ex.SetUserUnits(detached, 50));
      CHECK(ex.ToString() == u8"1ex");
    }

    SECTION("Rectangles and points")
    {
      auto x = length(LengthDirection::Horizontal, u8"10%");
      auto y = length(LengthDirection::Vertical, u8"20%");
      auto width = length(LengthDirection::Horizontal, u8"50%");
      auto height = length(LengthDirection::Vertical, u8"5");
      // In the object bounding box, lengths are fractions of the box.
      CHECK(LengthContext::ResolveRectangle(nullptr, SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX,
                                            RectF(10, 10, 100, 40), x, y, width, height)
            == RectF(20, 18, 50, 200));
      CHECK(LengthContext::ResolveRectangle(nullptr, SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE,
                                            RectF(10, 10, 100, 40), x, y, width, height)
            == RectF(10, 8, 50, 5));
      CHECK(LengthContext::ResolvePoint(nullptr, SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX, x, y)
            == PointF(0.1f, 0.2f));
      CHECK(LengthContext::ResolveLength(nullptr, SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX, height)
            == 5);
    }
  }

  TEST_CASE("svg::Length: lengths of an element", "[SVG][svg::Length][svg2:__svg__SVGLength__value]")
  {
    // Font-relative lengths resolve against the style of the nearest ancestor with a renderer, percentages
    // against the nearest svg's viewport.
    ResolverFixture fixture {
      u8"<!DOCTYPE html><body style='font-size:20px'><svg width=200 height=100><rect id=r /></svg></body>"};
    (void)fixture.Document->UpdateLayout();
    auto &rect = Downcast<SVGElement>(fixture.ById(u8"r"));
    LengthContext context(&rect);
    CHECK(Length {LengthDirection::Unspecified, u8"2em"}.Value(context) == 40);
    CHECK(Length {LengthDirection::Unspecified, u8"1rem"}.Value(context) == 16);
    CHECK(Length {LengthDirection::Horizontal, u8"10%"}.Value(context) == 20);
    CHECK(Length {LengthDirection::Horizontal, u8"calc(10% + 1em)"}.Value(context) == 40);
    CHECK(Length::FromUserUnits(context, LengthDirection::Unspecified, 10, Unit::Em)->ToString()
          == u8"0.5em");
  }
}
