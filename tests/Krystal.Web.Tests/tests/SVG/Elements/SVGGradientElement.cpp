#include "Krystal.Web/SVG/Elements/SVGGradientElement.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/SVG/SVGTestUtils.hpp"
#include "Krystal.Web/SVG/Elements/SVGLinearGradientElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPatternElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGRadialGradientElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGStopElement.hpp"
#include "Krystal.Web/SVG/GradientAttributes.hpp"

namespace krys::web::svg::tests
{
  using css::tests::ResolverFixture;

  TEST_CASE("SVGGradientElement: attributes", "[SVG][SVGGradientElement]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><svg>)html"
      u8R"html(<linearGradient id=defaults />)html"
      u8R"html(<linearGradient id=l gradientUnits=userSpaceOnUse spreadMethod=reflect gradientTransform="translate(1 2)" x1=1 y1=2 x2=3 y2=4 />)html"
      u8R"html(<linearGradient id=invalid gradientUnits=bogus spreadMethod=bogus x2=junk />)html"
      u8R"html(<radialGradient id=r cx=1 cy=2 r=3 fx=4 fy=5 fr=-1 /><radialGradient id=negative r=-1 />)html"
      u8R"html(</svg>)html"};

    // The initial values: bounding box units, padding, no transform, a line from (0%, 0%) to (100%, 0%).
    auto &defaults = ById<SVGLinearGradientElement>(*fixture.Document, u8"defaults");
    CHECK(defaults.GradientUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX);
    CHECK(defaults.SpreadMethod() == SpreadMethod::Pad);
    CHECK(defaults.GradientTransform().Concatenate().IsIdentity());
    CHECK(defaults.X1().ToString() == u8"0%");
    CHECK(defaults.X2().ToString() == u8"100%");

    auto &l = ById<SVGLinearGradientElement>(*fixture.Document, u8"l");
    CHECK(l.GradientUnits() == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE);
    CHECK(l.SpreadMethod() == SpreadMethod::Reflect);
    CHECK(l.GradientTransform().Concatenate() == AffineTransform::CreateTranslation({1, 2}));
    CHECK(l.Y2().ToString() == u8"4");
    CHECK(l.SpreadMethodAnimated().BaseVal() == SVGGradientElement::SVG_SPREADMETHOD_REFLECT);

    // Invalid enumerations keep their initial values; an invalid length its fallback.
    auto &invalid = ById<SVGLinearGradientElement>(*fixture.Document, u8"invalid");
    CHECK(invalid.GradientUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX);
    CHECK(invalid.SpreadMethod() == SpreadMethod::Pad);
    CHECK(invalid.X2().ToString() == u8"100%");

    // The focal radius can't be negative.
    auto &r = ById<SVGRadialGradientElement>(*fixture.Document, u8"r");
    CHECK(r.Cx().ToString() == u8"1");
    CHECK(r.Fy().ToString() == u8"5");
    CHECK(r.Fr().ToString() == u8"0%");
    CHECK(ById<SVGRadialGradientElement>(*fixture.Document, u8"negative").R().ToString() == u8"50%");

    // An invalid or removed enumeration goes back to its initial value rather than keeping the last valid
    // one.
    REQUIRE_FALSE(l.SetAttribute(u8"spreadMethod", u8"bogus").HasException());
    CHECK(l.SpreadMethod() == SpreadMethod::Pad);
    l.RemoveAttribute(u8"gradientUnits");
    CHECK(l.GradientUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX);
  }

  TEST_CASE("SVGGradientElement: stops", "[SVG][SVGGradientElement][svg:StopNotes]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><svg><linearGradient id=g>)html"
      u8R"html(<stop id=a offset=0.5 stop-color=red stop-opacity=0.5 />)html"
      u8R"html(<stop id=b offset="25%" style="stop-color: currentcolor; color: blue" />)html"
      u8R"html(<stop id=c offset=junk />)html"
      u8R"html(<stop id=d offset=" 1.5" />)html"
      u8R"html(<stop id=e offset=" 1e-1 " /><stop id=f offset="50 %" />)html"
      u8R"html(<g><stop offset=0.9 /></g>)html"
      u8R"html(</linearGradient></svg>)html"};
    (void)fixture.Document->UpdateLayout();

    // Offsets are numbers or percentages; anything else is 0.
    CHECK(ById<SVGStopElement>(*fixture.Document, u8"a").Offset() == 0.5f);
    CHECK(ById<SVGStopElement>(*fixture.Document, u8"b").Offset() == 0.25f);
    CHECK(ById<SVGStopElement>(*fixture.Document, u8"c").Offset() == 0);
    CHECK(ById<SVGStopElement>(*fixture.Document, u8"d").Offset() == 1.5f);
    CHECK(ById<SVGStopElement>(*fixture.Document, u8"e").Offset() == 0.1f);
    CHECK(ById<SVGStopElement>(*fixture.Document, u8"f").Offset() == 0);

    // The stop's colour includes its opacity, and resolves currentcolor.
    CHECK(ById<SVGStopElement>(*fixture.Document, u8"a").StopColorIncludingOpacity()
          == Colour(Colour::red).ColourWithAlphaMultipliedBy(0.5f));
    CHECK(ById<SVGStopElement>(*fixture.Document, u8"b").StopColorIncludingOpacity() == Colour(Colour::blue));

    // The gradient's stops are its child stops, their offsets clamped to increase and to at most 1.
    auto stops = ById<SVGLinearGradientElement>(*fixture.Document, u8"g").BuildStops();
    REQUIRE(stops.size() == 6);
    CHECK(stops[0].Offset == 0.5f);
    CHECK(stops[1].Offset == 0.5f);
    CHECK(stops[2].Offset == 0.5f);
    CHECK(stops[3].Offset == 1);
    CHECK(stops[4].Offset == 1);
    CHECK(stops[5].Offset == 1);
  }

  TEST_CASE("SVGGradientElement: collected attributes", "[SVG][SVGGradientElement][svg:PaintServerTemplates]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><svg><defs>)html"
      u8R"html(<radialGradient id=base cx=0.1 r=0.2 spreadMethod=repeat><stop stop-color=red /></radialGradient>)html"
      u8R"html(<linearGradient id=linear href="#base" x1=0.3 />)html"
      u8R"html(<radialGradient id=radial href="#linear" cy=0.4><stop stop-color=blue /><stop stop-color=lime /></radialGradient>)html"
      u8R"html(</defs></svg>)html"};
    (void)fixture.Document->UpdateLayout();

    // A gradient takes what it doesn't have from the gradients it references, but only the attributes of
    // its own kind: the linear one's x1 doesn't reach the radial one, and only the common ones cross. Its
    // own stops win over those it references, and the focal point defaults to the centre.
    RadialGradientAttributes radial;
    CHECK(ById<SVGRadialGradientElement>(*fixture.Document, u8"radial").CollectGradientAttributes(radial));
    CHECK(radial.SpreadMethod() == SpreadMethod::Repeat);
    CHECK(radial.Cx().ToString() == u8"0.1");
    CHECK(radial.Cy().ToString() == u8"0.4");
    CHECK(radial.R().ToString() == u8"0.2");
    CHECK(radial.Fx().ToString() == u8"0.1");
    CHECK(radial.Stops().size() == 2);

    LinearGradientAttributes linear;
    CHECK(ById<SVGLinearGradientElement>(*fixture.Document, u8"linear").CollectGradientAttributes(linear));
    CHECK(linear.X1().ToString() == u8"0.3");
    CHECK(linear.SpreadMethod() == SpreadMethod::Repeat);
    CHECK(linear.Stops().size() == 1);
  }

  TEST_CASE("SVGPatternElement: attributes", "[SVG][SVGPatternElement]")
  {
    ResolverFixture fixture {
      u8R"html(<!DOCTYPE html><svg>)html"
      u8R"html(<pattern id=defaults />)html"
      u8R"html(<pattern id=p x=1 y=2 width=3 height=4 patternUnits=userSpaceOnUse patternContentUnits=objectBoundingBox patternTransform="scale(2)" viewBox="0 0 10 10" />)html"
      u8R"html(</svg>)html"};

    auto &defaults = ById<SVGPatternElement>(*fixture.Document, u8"defaults");
    CHECK(defaults.PatternUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX);
    CHECK(defaults.PatternContentUnits() == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE);

    auto &p = ById<SVGPatternElement>(*fixture.Document, u8"p");
    CHECK(p.X().ToString() == u8"1");
    CHECK(p.Height().ToString() == u8"4");
    CHECK(p.PatternUnits() == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE);
    CHECK(p.PatternContentUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX);
    CHECK(p.LocalCoordinateSpaceTransform(TransformScope::NearestViewport)
          == AffineTransform::CreateScale({2, 2}));
    CHECK(p.ViewBox() == RectF(0, 0, 10, 10));

    // An invalid or removed unit is the initial value.
    REQUIRE_FALSE(p.SetAttribute(u8"patternContentUnits", u8"bogus").HasException());
    CHECK(p.PatternContentUnits() == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE);
    p.RemoveAttribute(u8"patternUnits");
    CHECK(p.PatternUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX);
  }
}
