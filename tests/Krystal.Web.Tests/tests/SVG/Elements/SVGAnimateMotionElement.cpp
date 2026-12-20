#include "Krystal.Web/SVG/Elements/SVGAnimateMotionElement.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/SVG/AnimationTestUtils.hpp"
#include "Krystal.Web/SVG/Elements/SVGMPathElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPathElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGRectElement.hpp"

namespace krys::web::svg::tests
{
  using Catch::Approx;

  namespace
  {
    KRYS_NODISCARD AffineTransform MotionOf(const AnimationFixture &fixture, DOMStringView id) noexcept
    {
      auto *transform = fixture.ById<SVGRectElement>(id).SupplementalTransform();
      return transform ? *transform : AffineTransform();
    }
  }

  TEST_CASE("SVGAnimateMotionElement: motion paths", "[SVG][SVGAnimateMotionElement]")
  {
    AnimationFixture fixture(
      u8R"html(<svg id=s><path id=mp d="M 0 0 H 40" display=none />)html"
      u8R"html(<rect id=ft><animateMotion from="0,0" to="100,50" dur=2s /></rect>)html"
      u8R"html(<rect id=by><animateMotion by="10,20" dur=2s /></rect>)html"
      u8R"html(<rect id=path><animateMotion path="M 0 0 L 100 0" dur=2s /></rect>)html"
      u8R"html(<rect id=auto><animateMotion path="M 0 0 L 0 100" rotate=auto dur=2s /></rect>)html"
      u8R"html(<rect id=reverse><animateMotion path="M 0 0 L 0 100" rotate=auto-reverse dur=2s /></rect>)html"
      u8R"html(<rect id=mpath><animateMotion id=a path="M 0 0 L 0 100" dur=2s><mpath id=m href=#mp />)html"
      u8R"html(</animateMotion></rect>)html"
      u8R"html(<rect id=keys><animateMotion path="M 0 0 H 100" keyPoints="0;0.5;1" keyTimes="0;0.75;1" )html"
      u8R"html(calcMode=linear dur=4s /></rect>)html"
      u8R"html(</svg>)html");
    fixture.Seek(1);

    // From, to and by animate a translation.
    auto fromTo = MotionOf(fixture, u8"ft");
    CHECK(fromTo.E() == Approx(50));
    CHECK(fromTo.F() == Approx(25));
    CHECK(MotionOf(fixture, u8"by").F() == Approx(10));

    // A path is followed by distance.
    CHECK(MotionOf(fixture, u8"path").E() == Approx(50));

    // rotate=auto turns with the path's direction.
    auto turned = MotionOf(fixture, u8"auto");
    CHECK(turned.F() == Approx(50));
    CHECK(turned.B() == Approx(1));
    CHECK(MotionOf(fixture, u8"reverse").B() == Approx(-1));

    // An <mpath> child overrides the path attribute.
    auto &mpath = fixture.ById<SVGMPathElement>(u8"m");
    REQUIRE(mpath.ShapeElement());
    CHECK(MotionOf(fixture, u8"mpath").E() == Approx(20));
    CHECK(MotionOf(fixture, u8"mpath").F() == Approx(0));

    // keyPoints map the keyTimes to distances along the path.
    fixture.Seek(1.5);
    CHECK(MotionOf(fixture, u8"keys").E() == Approx(25));

    // Changes to the referenced path's data update the motion path (a rendered path's data comes from its
    // style, so it's unrendered here).
    auto &referenced = fixture.ById<SVGPathElement>(u8"mp");
    REQUIRE_FALSE(referenced.SetAttribute(u8"d", u8"M 0 0 H 80").HasException());
    fixture.Seek(1);
    CHECK(MotionOf(fixture, u8"mpath").E() == Approx(40));

    // Without the <mpath>, the path attribute is used.
    mpath.Remove();
    fixture.Seek(1);
    CHECK(MotionOf(fixture, u8"mpath").E() == Approx(0).margin(1e-4));
    CHECK(MotionOf(fixture, u8"mpath").F() == Approx(50));

    // After the interval, the supplemental transform is reset.
    fixture.Seek(5);
    CHECK(MotionOf(fixture, u8"path").IsIdentity());
  }

  TEST_CASE("SVGAnimateMotionElement: rotate takes an angle, and turns with motion between points",
            "[SVG][SVGAnimateMotionElement][svg:RotateAttribute]")
  {
    AnimationFixture fixture(
      u8R"html(<svg id=s><rect id=angle><animateMotion path="M 0 0 H 100" rotate=90 dur=2s /></rect>)html"
      u8R"html(<rect id=values><animateMotion values="0,0;0,100" rotate=auto dur=2s /></rect>)html"
      u8R"html(<rect id=invalid><animateMotion values="0,0;0,100" rotate=sideways dur=2s /></rect></svg>)html");
    fixture.Seek(1);

    // A number turns the target by that many degrees, whatever the direction.
    auto angle = MotionOf(fixture, u8"angle");
    CHECK(angle.E() == Approx(50));
    CHECK(angle.B() == Approx(1));

    // Between values, auto follows the line from one point to the next.
    auto values = MotionOf(fixture, u8"values");
    CHECK(values.F() == Approx(50));
    CHECK(values.B() == Approx(1));

    // An invalid value is the initial value, 0.
    CHECK(MotionOf(fixture, u8"invalid").B() == Approx(0).margin(1e-6));
  }

  TEST_CASE("SVGAnimateMotionElement: an mpath may reference a shape",
            "[SVG][SVGAnimateMotionElement][svg:MPathElementHrefAttribute]")
  {
    AnimationFixture fixture(
      u8R"html(<svg id=s><line id=l x2=40 display=none /><rect id=r><animateMotion dur=2s>)html"
      u8R"html(<mpath href=#l /></animateMotion></rect></svg>)html");
    fixture.Seek(1);
    CHECK(MotionOf(fixture, u8"r").E() == Approx(20));
  }
}
