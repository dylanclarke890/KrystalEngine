#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::svg::tests
{
  TEST_CASE("svg::ParseNumber: the path data grammar's numbers", "[SVG][svg::ParseNumber][svg2:PathDataBNF]")
  {
    auto parse = [](DOMStringView string, DOMStringView rest = u8"")
    {
      auto result = ParseNumber(string, SuffixSkippingPolicy::DontSkip);
      CHECK(string == rest);
      return result;
    };
    CHECK(parse(u8"12") == 12.f);
    CHECK(parse(u8"-1.5") == -1.5f);
    CHECK(parse(u8"+.5") == 0.5f);
    CHECK(parse(u8"2e3") == 2000.f);
    CHECK(parse(u8"2E-1") == 0.2f);
    // As much as the grammar allows: "M 100-200" is 100 then -200, "0.6.5" is 0.6 then .5.
    CHECK(parse(u8"100-200", u8"-200") == 100.f);
    CHECK(parse(u8"0.6.5", u8".5") == 0.6f);
    // A "." or an exponent without digits after it isn't part of the number.
    CHECK(parse(u8"1.", u8".") == 1.f);
    CHECK(parse(u8"2em", u8"em") == 2.f);
    CHECK(parse(u8"2e+", u8"e+") == 2.f);
    CHECK(parse(u8"1e", u8"e") == 1.f);
    CHECK(parse(u8"1e-50") == 0.f);
    // No number, or one beyond a float's range, fails and consumes nothing.
    CHECK_FALSE(parse(u8".", u8"."));
    CHECK_FALSE(parse(u8"-x", u8"-x"));
    CHECK_FALSE(parse(u8"1e39", u8"1e39"));
    DOMStringView large = u8"1e39";
    CHECK(ParseNumberDouble(large) == 1e39);
  }

  TEST_CASE("svg::SkipCommaWhitespace: comma_wsp", "[SVG][svg::SkipCommaWhitespace][svg2:PathDataBNF]")
  {
    DOMStringView buffer = u8" ,\t1";
    CHECK(SkipCommaWhitespace(buffer));
    CHECK(buffer == u8"1");
    buffer = u8", 2";
    CHECK(SkipCommaWhitespace(buffer));
    CHECK(buffer == u8"2");
    // One comma at most.
    buffer = u8",,3";
    CHECK(SkipCommaWhitespace(buffer));
    CHECK(buffer == u8",3");
    buffer = u8"4";
    CHECK_FALSE(SkipCommaWhitespace(buffer));
    CHECK(buffer == u8"4");

    // Numbers skip the comma_wsp after them.
    buffer = u8"1, 2 3";
    CHECK(ParseNumber(buffer) == 1.f);
    CHECK(ParseNumber(buffer) == 2.f);
    CHECK(ParseNumber(buffer) == 3.f);
    CHECK(buffer.empty());
    buffer = u8"10 , 20";
    CHECK(ParseNumber(buffer) == 10.f);
    CHECK(buffer == u8"20");
    buffer = u8"10 20";
    CHECK(ParseNumber(buffer, SuffixSkippingPolicy::DontSkip) == 10.f);
    CHECK(buffer == u8" 20");
  }

  TEST_CASE("svg::ParseNumber: lists and pairs", "[SVG][svg::ParseNumber]")
  {
    CHECK(ParseNumberFromString(u8"1.5") == 1.5f);
    CHECK_FALSE(ParseNumberFromString(u8"1.5px"));
    CHECK(ParseNumberFromString(u8"10 ") == 10.f);
    CHECK_FALSE(ParseNumberFromString(u8"10 ", SuffixSkippingPolicy::DontSkip));
    CHECK(ParseNumberOptionalNumber(u8"4") == std::pair(4.f, 4.f));
    CHECK(ParseNumberOptionalNumber(u8"4, 5") == std::pair(4.f, 5.f));
    CHECK_FALSE(ParseNumberOptionalNumber(u8"4 5 6"));
    CHECK_FALSE(ParseNumberOptionalNumber(u8""));
    CHECK(ParsePoint(u8" 1,2") == PointF(1, 2));
    CHECK_FALSE(ParsePoint(u8"1"));
    CHECK_FALSE(ParsePoint(u8"   "));
    DOMStringView points = u8"1,2 3 4";
    CHECK(ParsePointF(points) == PointF(1, 2));
    CHECK(ParsePointF(points) == PointF(3, 4));
    CHECK_FALSE(ParsePointF(points));
    CHECK(ParseRect(u8"1,2,3,4") == RectF(1, 2, 3, 4));
    CHECK(ParseRect(u8"0 0 100 50") == RectF(0, 0, 100, 50));
    CHECK_FALSE(ParseRect(u8"0 0 100"));

    DOMStringView flags = u8"10 1";
    CHECK(ParseArcFlag(flags) == true);
    CHECK(ParseArcFlag(flags) == false);
    CHECK(ParseArcFlag(flags) == true);
    CHECK_FALSE(ParseArcFlag(flags));
    DOMStringView badFlag = u8"2";
    CHECK_FALSE(ParseArcFlag(badFlag));
  }

  TEST_CASE("svg::ToDouble: whole numbers after whitespace", "[SVG][svg::ToDouble]")
  {
    CHECK(ToDouble(u8" +2.5") == 2.5);
    CHECK_FALSE(ToDouble(u8"2.5s"));
    CHECK(ToFloatOrZero(u8"  -3") == -3.f);
    CHECK(ToFloatOrZero(u8"x") == 0);
  }
}
