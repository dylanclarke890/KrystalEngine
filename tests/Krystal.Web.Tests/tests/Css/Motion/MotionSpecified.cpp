#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web.Tests/Css/PositionTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Motion/Specified/OffsetPath.hpp"
#include "Krystal.Web/Css/Motion/Specified/OffsetPosition.hpp"
#include "Krystal.Web/Css/Motion/Specified/OffsetRotate.hpp"
#include "Krystal.Web/Css/Motion/Specified/RayFunction.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using LP = css::specified::LengthPercentage<>;

    css::specified::RayFunction MakeRay(css::specified::Angle<> angle,
                                        css::specified::RaySize size = css::specified::RaySize::ClosestSide,
                                        Maybe<keywords::Contain> contain = {},
                                        Maybe<css::specified::Position> position = {})
    {
      return css::specified::RayFunction {
        .Parameters = css::specified::Ray {
          .Angle = krys::move(angle), .Size = size, .Contain = contain, .Position = krys::move(position)}};
    }
  }

  TEST_CASE("RayFunction(Serialise)", "[CSS][Motion][RayFunction]")
  {
    // `closest-side` is the default size, so it's omitted.
    CHECK(SerialiseForTest(MakeRay(45_css_deg)) == u8"ray(45deg)");
    CHECK(SerialiseForTest(MakeRay(45_css_deg, css::specified::RaySize::FarthestCorner))
          == u8"ray(45deg farthest-corner)");
    CHECK(SerialiseForTest(MakeRay(45_css_deg, css::specified::RaySize::ClosestCorner))
          == u8"ray(45deg closest-corner)");
    CHECK(SerialiseForTest(MakeRay(45_css_deg, css::specified::RaySize::FarthestSide))
          == u8"ray(45deg farthest-side)");
    CHECK(SerialiseForTest(MakeRay(45_css_deg, css::specified::RaySize::Sides)) == u8"ray(45deg sides)");
    CHECK(SerialiseForTest(MakeRay(45_css_deg, css::specified::RaySize::ClosestSide, keywords::Contain {}))
          == u8"ray(45deg contain)");
    CHECK(SerialiseForTest(MakeRay(45_css_deg, css::specified::RaySize::ClosestSide, {},
                                   PositionAt({keywords::Left {}}, {LP {20_css_percentage}})))
          == u8"ray(45deg at left 20%)");
    CHECK(SerialiseForTest(MakeRay(1_css_turn, css::specified::RaySize::Sides, keywords::Contain {},
                                   PositionAt({keywords::Center {}}, {keywords::Center {}})))
          == u8"ray(1turn sides contain at center center)");
  }

  TEST_CASE("RayFunction(Equality)", "[CSS][Motion][RayFunction]")
  {
    CHECK(MakeRay(45_css_deg) == MakeRay(45_css_deg));
    CHECK(MakeRay(45_css_deg) != MakeRay(90_css_deg));
    CHECK(MakeRay(45_css_deg) != MakeRay(45_css_deg, css::specified::RaySize::Sides));
    CHECK(MakeRay(45_css_deg)
          != MakeRay(45_css_deg, css::specified::RaySize::ClosestSide, keywords::Contain {}));
    CHECK(MakeRay(45_css_deg)
          != MakeRay(45_css_deg, css::specified::RaySize::ClosestSide, {},
                     PositionAt({keywords::Center {}}, {keywords::Center {}})));
  }

  TEST_CASE("RayFunction(Dependencies)", "[CSS][Motion][RayFunction]")
  {
    CHECK(CollectDependencies(MakeRay(45_css_deg)).Properties.empty());
    CHECK(CollectDependencies(MakeRay(45_css_deg, css::specified::RaySize::ClosestSide, {},
                                      PositionAt({LP {1_css_em}}, {keywords::Center {}})))
            .Properties
          == List<PropertyId> {PropertyId::FontSize});
  }
}

namespace krys::web::css::tests
{
  TEST_CASE("offset-rotate: parsing", "[CSS][Properties][Consumers]")
  {
    CHECK(ParseToText<specified::OffsetRotate>(u8"auto") == "auto");
    CHECK(ParseToText<specified::OffsetRotate>(u8"45deg") == "45deg");
    CHECK(ParseToText<specified::OffsetRotate>(u8"reverse 45deg") == "reverse 45deg");
    // Either order, serialised keyword first.
    CHECK(ParseToText<specified::OffsetRotate>(u8"45deg auto") == "auto 45deg");
    CHECK(ParseToText<specified::OffsetRotate>(u8"auto reverse") == "<partial>");
    CHECK(ParseToText<specified::OffsetRotate>(u8"0") == "<null>");
  }

  TEST_CASE("offset-path: parsing", "[CSS][Properties][Consumers]")
  {
    ParserContext context {ParserMode::HTMLStandard, net::Url(u8"https://example.com/dir/")};

    CHECK(ParseToText<specified::OffsetPath>(u8"none") == "none");
    CHECK(ParseToText<specified::OffsetPath>(u8"url(#p)", context) == "url(\"#p\")");
    CHECK(ParseToText<specified::OffsetPath>(u8"border-box") == "border-box");
    CHECK(ParseToText<specified::OffsetPath>(u8"circle(5px) content-box") == "circle(5px) content-box");
    CHECK(ParseToText<specified::OffsetPath>(u8"path(\"M0 0 L10 10\")") == "path(\"M 0 0 L 10 10\")");
    // A path() has no fill rule here.
    CHECK(ParseToText<specified::OffsetPath>(u8"path(evenodd, \"M0 0 L10 10\")") == "<null>");

    // ray(): `closest-side` is the default size, so it's omitted.
    CHECK(ParseToText<specified::OffsetPath>(u8"ray(45deg)") == "ray(45deg)");
    CHECK(ParseToText<specified::OffsetPath>(u8"ray(45deg closest-side)") == "ray(45deg)");
    CHECK(ParseToText<specified::OffsetPath>(u8"ray(45deg farthest-corner)") == "ray(45deg farthest-corner)");
    CHECK(ParseToText<specified::OffsetPath>(u8"ray(contain 10deg)") == "ray(10deg contain)");

    // A box beside a ray or shape follows it; `border-box`, the default, is omitted.
    CHECK(ParseToText<specified::OffsetPath>(u8"padding-box ray(45deg)") == "ray(45deg) padding-box");
    CHECK(ParseToText<specified::OffsetPath>(u8"ray(45deg) view-box") == "ray(45deg) view-box");
    CHECK(ParseToText<specified::OffsetPath>(u8"ray(45deg) border-box") == "ray(45deg)");

    CHECK(ParseToText<specified::OffsetPath>(u8"ray(45deg closest-side closest-side)") == "<null>");
    CHECK(ParseToText<specified::OffsetPath>(u8"ray(45deg) circle()") == "<partial>");
    CHECK(ParseToText<specified::OffsetPath>(u8"border-box content-box") == "<partial>");
    CHECK(ParseToText<specified::OffsetPath>(u8"ray()") == "<null>");
  }
}
