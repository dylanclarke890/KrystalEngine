#include "Krystal.Web/SVG/Properties/PropertyTraits.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/MarkerTypes.hpp"
#include "Krystal.Web/SVG/SVGUnitTypes.hpp"

namespace krys::web::svg::tests
{
  using css::tests::ResolverFixture;

  TEST_CASE("PropertyTraits: primitives", "[SVG][PropertyTraits]")
  {
    auto document = ResolverFixture::Parse(u8"<svg id=s></svg>");
    auto &element = Downcast<SVGElement>(*document->GetElementById(u8"s"));

    CHECK(svg::PropertyTraits<bool>::FromString(element, u8"true"));
    CHECK_FALSE(svg::PropertyTraits<bool>::FromString(element, u8"TRUE"));
    CHECK(svg::PropertyTraits<bool>::ToString(false) == u8"false");

    CHECK(svg::PropertyTraits<int32>::FromString(element, u8" 12 ") == 12);
    CHECK(svg::PropertyTraits<int32>::FromString(element, u8"-3") == -3);
    CHECK(svg::PropertyTraits<int32>::FromString(element, u8"1.5") == 0);
    CHECK(svg::PropertyTraits<int32>::ToString(-7) == u8"-7");
    CHECK(svg::PropertyTraits<std::pair<int32, int32>>::FromString(element, u8"2.6 3.4") == std::pair(3, 3));
    CHECK(svg::PropertyTraits<std::pair<int32, int32>>::FromString(element, u8"x") == std::pair(0, 0));

    CHECK(svg::PropertyTraits<float>::FromString(element, u8"1.5") == 1.5f);
    CHECK(svg::PropertyTraits<float>::FromString(element, u8"abc") == 0);
    CHECK(svg::PropertyTraits<float>::ToString(0.25f) == u8"0.25");
    // A single number is used for both.
    CHECK(svg::PropertyTraits<std::pair<float, float>>::FromString(element, u8"4") == std::pair(4.f, 4.f));
    CHECK(svg::PropertyTraits<std::pair<float, float>>::FromString(element, u8"4, 5") == std::pair(4.f, 5.f));

    CHECK(svg::PropertyTraits<PointF>::FromString(element, u8"1,2") == PointF(1, 2));
    CHECK(svg::PropertyTraits<PointF>::ToString(PointF(1.5f, -2)) == u8"1.5 -2");
    CHECK(svg::PropertyTraits<RectF>::FromString(element, u8"0 0 100 50") == RectF(0, 0, 100, 50));
    CHECK(svg::PropertyTraits<RectF>::FromString(element, u8"0 0 100") == RectF());
    CHECK(svg::PropertyTraits<RectF>::ToString(RectF(1, 2, 3, 4)) == u8"1 2 3 4");
    CHECK(svg::PropertyTraits<DOMString>::FromString(element, u8" a ") == u8" a ");
  }

  TEST_CASE("PropertyTraits: colours", "[SVG][PropertyTraits]")
  {
    auto document = ResolverFixture::Parse(u8"<svg id=s></svg>");
    auto &element = Downcast<SVGElement>(*document->GetElementById(u8"s"));

    CHECK(svg::PropertyTraits<Colour>::FromString(element, u8"red") == Colour::red);
    CHECK(svg::PropertyTraits<Colour>::FromString(element, u8"  #00ff00\n") == Colour::green);
    CHECK(svg::PropertyTraits<Colour>::FromString(element, u8"color-mix(in srgb, red, blue)").IsValid());
    CHECK_FALSE(svg::PropertyTraits<Colour>::FromString(element, u8"nonsense").IsValid());
    // The current colour comes from the element's renderer, which it hasn't got.
    CHECK_FALSE(svg::PropertyTraits<Colour>::FromString(element, u8"currentcolor").IsValid());
    CHECK(svg::PropertyTraits<Colour>::ToString(Colour::red) == u8"#ff0000");
  }

  TEST_CASE("PropertyTraits: enumerations", "[SVG][PropertyTraits]")
  {
    auto document = ResolverFixture::Parse(u8"<svg id=s></svg>");
    auto &element = Downcast<SVGElement>(*document->GetElementById(u8"s"));

    using Units = svg::PropertyTraits<SVGUnitTypes::SVGUnitType>;
    CHECK(Units::FromString(element, u8"objectBoundingBox") == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX);
    CHECK(Units::FromString(element, u8"userspaceonuse") == SVGUnitTypes::SVG_UNIT_TYPE_UNKNOWN);
    CHECK(Units::ToString(SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE) == u8"userSpaceOnUse");
    CHECK(Units::HighestEnumValue() == 2);

    using MarkerUnits = svg::PropertyTraits<svg::MarkerUnits>;
    CHECK(MarkerUnits::FromString(element, u8"strokeWidth") == svg::MarkerUnits::StrokeWidth);
    CHECK(MarkerUnits::ToString(svg::MarkerUnits::UserSpaceOnUse) == u8"userSpaceOnUse");

    using Orient = svg::PropertyTraits<std::pair<svg::Angle, svg::MarkerOrient>>;
    CHECK(Orient::FromString(element, u8"auto").second == svg::MarkerOrient::Auto);
    CHECK(Orient::FromString(element, u8"auto-start-reverse").second == svg::MarkerOrient::AutoStartReverse);
    auto angle = Orient::FromString(element, u8"45deg");
    CHECK(angle.second == svg::MarkerOrient::Angle);
    CHECK(angle.first.Degrees() == 45);
    CHECK(Orient::FromString(element, u8"sideways").second == svg::MarkerOrient::Unknown);
    CHECK(svg::PropertyTraits<svg::MarkerOrient>::ToString(svg::MarkerOrient::AutoStartReverse)
          == u8"auto-start-reverse");
  }
}
