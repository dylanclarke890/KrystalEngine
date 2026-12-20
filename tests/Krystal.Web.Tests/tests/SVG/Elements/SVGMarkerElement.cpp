#include "Krystal.Web/SVG/Elements/SVGMarkerElement.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/SVG/SVGTestUtils.hpp"
#include "Krystal.Web/SVG/Elements/SVGClipPathElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGMaskElement.hpp"
#include "Krystal.Web/SVG/SVGAngle.hpp"

namespace krys::web::svg::tests
{
  using css::tests::ResolverFixture;

  TEST_CASE("SVGMarkerElement: attributes", "[SVG][SVGMarkerElement]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><svg><marker id=defaults /><marker id=k refX=1 refY=2 markerWidth=5 markerHeight=6 markerUnits=userSpaceOnUse orient=45deg />)html"
      u8R"html(<marker id=auto orient=auto /><marker id=reverse orient=auto-start-reverse /><marker id=invalid markerUnits=bogus orient=bogus /></svg>)html"};

    auto &defaults = ById<SVGMarkerElement>(*fixture.Document, u8"defaults");
    CHECK(defaults.RefX().ToString() == u8"0");
    CHECK(defaults.MarkerWidth().ToString() == u8"3");
    CHECK(defaults.MarkerHeight().ToString() == u8"3");
    CHECK(defaults.MarkerUnits() == svg::MarkerUnits::StrokeWidth);
    CHECK(defaults.OrientType() == svg::MarkerOrient::Angle);
    CHECK(defaults.OrientAngle().Degrees() == 0);

    auto &k = ById<SVGMarkerElement>(*fixture.Document, u8"k");
    CHECK(k.RefX().ToString() == u8"1");
    CHECK(k.RefY().ToString() == u8"2");
    CHECK(k.MarkerWidth().ToString() == u8"5");
    CHECK(k.MarkerHeight().ToString() == u8"6");
    CHECK(k.MarkerUnits() == svg::MarkerUnits::UserSpaceOnUse);
    CHECK(k.OrientType() == svg::MarkerOrient::Angle);
    CHECK(k.OrientAngle().Degrees() == 45);

    CHECK(ById<SVGMarkerElement>(*fixture.Document, u8"auto").OrientType() == svg::MarkerOrient::Auto);
    CHECK(ById<SVGMarkerElement>(*fixture.Document, u8"reverse").OrientType()
          == svg::MarkerOrient::AutoStartReverse);
    auto &invalid = ById<SVGMarkerElement>(*fixture.Document, u8"invalid");
    CHECK(invalid.MarkerUnits() == svg::MarkerUnits::StrokeWidth);
    CHECK(invalid.OrientAngle().Degrees() == 0);
  }

  TEST_CASE("SVGMarkerElement: orient", "[SVG][SVGMarkerElement][svg:__svg__SVGMarkerElement__orient]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><svg><marker id=k /></svg>)html"};
    auto &k = ById<SVGMarkerElement>(*fixture.Document, u8"k");
    CHECK(k.Orient() == u8"");

    k.Orient(u8"auto");
    CHECK(k.Orient() == u8"auto");
    CHECK(k.OrientType() == svg::MarkerOrient::Auto);
    CHECK(k.OrientTypeAnimated().BaseVal() == SVGMarkerElement::SVG_MARKER_ORIENT_AUTO);

    k.Orient(u8"auto-start-reverse");
    CHECK(k.OrientType() == svg::MarkerOrient::AutoStartReverse);

    // The setters set the attribute: to auto, or to the angle serialised.
    k.SetOrientToAngle(*SVGAngle::Create(svg::Angle {30}));
    CHECK(k.Orient() == u8"30");
    CHECK(k.OrientType() == svg::MarkerOrient::Angle);
    CHECK(k.OrientAngle().Degrees() == 30);
    k.SetOrientToAuto();
    CHECK(k.GetAttribute(u8"orient") == u8"auto");
    CHECK(k.OrientType() == svg::MarkerOrient::Auto);

    // An invalid or removed value is the initial value, an angle of 0.
    k.Orient(u8"sideways");
    CHECK(k.OrientType() == svg::MarkerOrient::Angle);
    CHECK(k.OrientAngle().Degrees() == 0);
    k.SetOrientToAuto();
    k.RemoveAttribute(u8"orient");
    CHECK(k.OrientType() == svg::MarkerOrient::Angle);
  }

  TEST_CASE("SVGMarkerElement: refX, refY and the marker's size",
            "[SVG][SVGMarkerElement][svg:MarkerElementRefXAttribute]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><svg><marker id=k refX=right refY=center markerWidth=-1 markerUnits=userSpaceOnUse /></svg>)html"};
    auto &k = ById<SVGMarkerElement>(*fixture.Document, u8"k");

    // The keywords are percentages; a negative size is an error, as if absent.
    CHECK(k.RefX().ToString() == u8"100%");
    CHECK(k.RefY().ToString() == u8"50%");
    REQUIRE_FALSE(k.SetAttribute(u8"refY", u8"bottom").HasException());
    CHECK(k.RefY().ToString() == u8"100%");
    CHECK(k.MarkerWidth().ToString() == u8"3");

    // An invalid or removed markerUnits is the initial value, strokeWidth.
    CHECK(k.MarkerUnits() == svg::MarkerUnits::UserSpaceOnUse);
    k.RemoveAttribute(u8"markerUnits");
    CHECK(k.MarkerUnits() == svg::MarkerUnits::StrokeWidth);
  }

  TEST_CASE("SVGMarkerElement: the view box transform", "[SVG][SVGMarkerElement]")
  {
    ResolverFixture fixture {u8R"html(<!DOCTYPE html><svg><marker id=k viewBox="0 0 2 4" /></svg>)html"};
    auto &k = ById<SVGMarkerElement>(*fixture.Document, u8"k");

    // The view box is fitted into the marker's viewport, keeping its aspect ratio and centred.
    CHECK(k.ViewBoxToViewTransform(4, 4) == AffineTransform(1, 0, 0, 1, 1, 0));
  }

  TEST_CASE("SVGClipPathElement and SVGMaskElement: attributes", "[SVG][SVGClipPathElement][SVGMaskElement]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><svg><clipPath id=c /><clipPath id=bbox clipPathUnits=objectBoundingBox />)html"
      u8R"html(<mask id=defaults /><mask id=m x=1 y=2 width=3 height=4 maskUnits=userSpaceOnUse maskContentUnits=objectBoundingBox /></svg>)html"};

    CHECK(ById<SVGClipPathElement>(*fixture.Document, u8"c").ClipPathUnits()
          == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE);
    CHECK(ById<SVGClipPathElement>(*fixture.Document, u8"bbox").ClipPathUnits()
          == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX);

    auto &defaults = ById<SVGMaskElement>(*fixture.Document, u8"defaults");
    CHECK(defaults.X().ToString() == u8"-10%");
    CHECK(defaults.Y().ToString() == u8"-10%");
    CHECK(defaults.Width().ToString() == u8"120%");
    CHECK(defaults.Height().ToString() == u8"120%");
    CHECK(defaults.MaskUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX);
    CHECK(defaults.MaskContentUnits() == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE);

    auto &m = ById<SVGMaskElement>(*fixture.Document, u8"m");
    CHECK(m.X().ToString() == u8"1");
    CHECK(m.Height().ToString() == u8"4");
    CHECK(m.MaskUnits() == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE);
    CHECK(m.MaskContentUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX);

    // An invalid or removed unit is the initial value; a mask's negative size is kept, and masks nothing in.
    REQUIRE_FALSE(m.SetAttribute(u8"maskUnits", u8"bogus").HasException());
    CHECK(m.MaskUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX);
    auto &c = ById<SVGClipPathElement>(*fixture.Document, u8"bbox");
    c.RemoveAttribute(u8"clipPathUnits");
    CHECK(c.ClipPathUnits() == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE);
    REQUIRE_FALSE(m.SetAttribute(u8"width", u8"-5").HasException());
    CHECK(m.Width().ToString() == u8"-5");
  }
}
