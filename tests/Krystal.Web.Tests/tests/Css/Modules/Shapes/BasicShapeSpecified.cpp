#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/PositionTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using LP = css::specified::LengthPercentage<>;
    using NLP = css::specified::LengthPercentage<NonNegative>;

    css::specified::BorderRadius Radii(NLP all)
    {
      return css::specified::BorderRadius {.Horizontal = {all, all, all, all},
                                           .Vertical = {all, all, all, all}};
    }
  }

  TEST_CASE("CircleFunction(Serialise)", "[CSS][Shapes][CircleFunction]")
  {
    // `closest-side` is the default radius, so it's omitted.
    CHECK(SerialiseForTest(css::specified::CircleFunction {
            css::specified::Circle {.Radius = css::specified::Circle::Extent {keywords::ClosestSide {}}}})
          == u8"circle()");
    CHECK(SerialiseForTest(css::specified::CircleFunction {
            css::specified::Circle {.Radius = css::specified::Circle::Extent {keywords::FarthestCorner {}}}})
          == u8"circle(farthest-corner)");
    CHECK(
      SerialiseForTest(css::specified::CircleFunction {css::specified::Circle {.Radius = NLP {10_css_px}}})
      == u8"circle(10px)");
    CHECK(SerialiseForTest(
            css::specified::CircleFunction {css::specified::Circle {.Radius = NLP {50_css_percentage}}})
          == u8"circle(50%)");

    // The position is always written when present, even at its default.
    CHECK(
      SerialiseForTest(css::specified::CircleFunction {css::specified::Circle {
        .Radius = css::specified::Circle::Extent {keywords::ClosestSide {}}, .Position = CentrePosition()}})
      == u8"circle(at center center)");
    CHECK(
      SerialiseForTest(css::specified::CircleFunction {css::specified::Circle {
        .Radius = NLP {10_css_px}, .Position = PositionAt({keywords::Left {}}, {LP {20_css_percentage}})}})
      == u8"circle(10px at left 20%)");
  }

  TEST_CASE("EllipseFunction(Serialise)", "[CSS][Shapes][EllipseFunction]")
  {
    css::specified::Ellipse::RadialSize closestSide =
      css::specified::Ellipse::Extent {keywords::ClosestSide {}};

    CHECK(SerialiseForTest(
            css::specified::EllipseFunction {css::specified::Ellipse {.Radii = {closestSide, closestSide}}})
          == u8"ellipse()");
    // Both radii are written if either isn't the default.
    CHECK(SerialiseForTest(css::specified::EllipseFunction {
            css::specified::Ellipse {.Radii = {NLP {10_css_px}, closestSide}}})
          == u8"ellipse(10px closest-side)");
    CHECK(SerialiseForTest(css::specified::EllipseFunction {css::specified::Ellipse {
            .Radii = {closestSide, css::specified::Ellipse::Extent {keywords::FarthestSide {}}}}})
          == u8"ellipse(closest-side farthest-side)");
    CHECK(SerialiseForTest(css::specified::EllipseFunction {css::specified::Ellipse {
            .Radii = {NLP {10_css_px}, NLP {20_css_px}}, .Position = CentrePosition()}})
          == u8"ellipse(10px 20px at center center)");
    CHECK(SerialiseForTest(css::specified::EllipseFunction {
            css::specified::Ellipse {.Radii = {closestSide, closestSide}, .Position = CentrePosition()}})
          == u8"ellipse(at center center)");
  }

  TEST_CASE("InsetFunction(Serialise)", "[CSS][Shapes][InsetFunction]")
  {
    CHECK(SerialiseForTest(css::specified::InsetFunction {css::specified::Inset {
            .Insets = {LP {10_css_px}}, .Radii = css::specified::BorderRadius::DefaultValue()}})
          == u8"inset(10px)");
    CHECK(SerialiseForTest(css::specified::InsetFunction {
            css::specified::Inset {.Insets = {LP {1_css_px}, LP {2_css_px}, LP {3_css_px}, LP {2_css_px}},
                                   .Radii = css::specified::BorderRadius::DefaultValue()}})
          == u8"inset(1px 2px 3px)");
    CHECK(SerialiseForTest(css::specified::InsetFunction {
            css::specified::Inset {.Insets = {LP {10_css_px}}, .Radii = Radii(NLP {5_css_px})}})
          == u8"inset(10px round 5px)");
  }

  TEST_CASE("PolygonFunction(Serialise)", "[CSS][Shapes][PolygonFunction]")
  {
    css::specified::Polygon::VerticesType vertices {{LP {0_css_px}, LP {0_css_px}},
                                                    {LP {100_css_percentage}, LP {0_css_px}},
                                                    {LP {50_css_percentage}, LP {10_css_px}}};

    CHECK(SerialiseForTest(css::specified::PolygonFunction {css::specified::Polygon {.Vertices = vertices}})
          == u8"polygon(0px 0px, 100% 0px, 50% 10px)");
    // `nonzero` is the default, so it's omitted.
    CHECK(SerialiseForTest(css::specified::PolygonFunction {css::specified::Polygon {
            .FillRule = css::specified::FillRule {keywords::Nonzero {}}, .Vertices = vertices}})
          == u8"polygon(0px 0px, 100% 0px, 50% 10px)");
    CHECK(SerialiseForTest(css::specified::PolygonFunction {css::specified::Polygon {
            .FillRule = css::specified::FillRule {keywords::Evenodd {}}, .Vertices = vertices}})
          == u8"polygon(evenodd, 0px 0px, 100% 0px, 50% 10px)");
  }

  TEST_CASE("RectFunction(Serialise)", "[CSS][Shapes][RectFunction]")
  {
    SpaceSeparatedRectEdges<css::specified::RectShape::Edge> edges {
      css::specified::RectShape::Edge {LP {10_css_px}}, css::specified::RectShape::Edge {keywords::Auto {}},
      css::specified::RectShape::Edge {LP {20_css_percentage}},
      css::specified::RectShape::Edge {keywords::Auto {}}};

    CHECK(SerialiseForTest(css::specified::RectFunction {css::specified::RectShape {
            .Edges = edges, .Radii = css::specified::BorderRadius::DefaultValue()}})
          == u8"rect(10px auto 20% auto)");
    // All four edges are always written.
    CHECK(SerialiseForTest(css::specified::RectFunction {
            css::specified::RectShape {.Edges = {css::specified::RectShape::Edge {LP {1_css_px}}},
                                       .Radii = css::specified::BorderRadius::DefaultValue()}})
          == u8"rect(1px 1px 1px 1px)");
    CHECK(SerialiseForTest(css::specified::RectFunction {
            css::specified::RectShape {.Edges = edges, .Radii = Radii(NLP {5_css_px})}})
          == u8"rect(10px auto 20% auto round 5px)");
  }

  TEST_CASE("XywhFunction(Serialise)", "[CSS][Shapes][XywhFunction]")
  {
    CHECK(SerialiseForTest(css::specified::XywhFunction {
            css::specified::Xywh {.Location = {LP {10_css_px}, LP {20_css_px}},
                                  .Size = {NLP {30_css_px}, NLP {40_css_percentage}},
                                  .Radii = css::specified::BorderRadius::DefaultValue()}})
          == u8"xywh(10px 20px 30px 40%)");
    // The size is always written in full.
    CHECK(SerialiseForTest(css::specified::XywhFunction {
            css::specified::Xywh {.Location = {LP {0_css_px}, LP {0_css_px}},
                                  .Size = {NLP {5_css_px}, NLP {5_css_px}},
                                  .Radii = css::specified::BorderRadius::DefaultValue()}})
          == u8"xywh(0px 0px 5px 5px)");
    CHECK(SerialiseForTest(css::specified::XywhFunction {css::specified::Xywh {
            .Location = {LP {10_css_px}, LP {20_css_px}},
            .Size = {NLP {30_css_px}, NLP {40_css_px}},
            .Radii =
              css::specified::BorderRadius {
                .Horizontal = {NLP {1_css_px}, NLP {1_css_px}, NLP {1_css_px}, NLP {1_css_px}},
                .Vertical = {NLP {2_css_px}, NLP {2_css_px}, NLP {2_css_px}, NLP {2_css_px}}}}})
          == u8"xywh(10px 20px 30px 40px round 1px / 2px)");
  }

  TEST_CASE("BasicShape(Serialise)", "[CSS][Shapes][BasicShape]")
  {
    CHECK(SerialiseForTest(css::specified::BasicShape {
            css::specified::CircleFunction {css::specified::Circle {.Radius = NLP {1_css_px}}}})
          == u8"circle(1px)");
    CHECK(SerialiseForTest(css::specified::BasicShape {css::specified::InsetFunction {css::specified::Inset {
            .Insets = {LP {1_css_px}}, .Radii = css::specified::BorderRadius::DefaultValue()}}})
          == u8"inset(1px)");
    CHECK(SerialiseForTest(css::specified::BasicShape {
            css::specified::PathFunction {css::specified::Path {.Data = {SVGPathByteStream(u8"M 0 0")}}}})
          == u8"path(\"M 0 0\")");
  }

  TEST_CASE("BasicShape(Equality)", "[CSS][Shapes][BasicShape]")
  {
    css::specified::BasicShape circle = css::specified::CircleFunction {
      css::specified::Circle {.Radius = NLP {1_css_px}, .Position = CentrePosition()}};

    CHECK(circle
          == css::specified::BasicShape {css::specified::CircleFunction {
            css::specified::Circle {.Radius = NLP {1_css_px}, .Position = CentrePosition()}}});
    CHECK(circle
          != css::specified::BasicShape {
            css::specified::CircleFunction {css::specified::Circle {.Radius = NLP {1_css_px}}}});
    CHECK(circle
          != css::specified::BasicShape {css::specified::CircleFunction {
            css::specified::Circle {.Radius = NLP {2_css_px}, .Position = CentrePosition()}}});
    CHECK(circle
          != css::specified::BasicShape {css::specified::EllipseFunction {css::specified::Ellipse {
            .Radii = {NLP {1_css_px}, NLP {1_css_px}}, .Position = CentrePosition()}}});

    // `inset(10px)` and `inset(10px round 0px)` are the same value.
    CHECK(css::specified::Inset {.Insets = {LP {10_css_px}},
                                 .Radii = css::specified::BorderRadius::DefaultValue()}
          == css::specified::Inset {.Insets = {LP {10_css_px}}, .Radii = Radii(NLP {0_css_px})});
    CHECK(css::specified::Inset {.Insets = {LP {10_css_px}},
                                 .Radii = css::specified::BorderRadius::DefaultValue()}
          != css::specified::Inset {.Insets = {LP {10_css_px}}, .Radii = Radii(NLP {1_css_px})});
  }

  TEST_CASE("BasicShape(Dependencies and visitation)", "[CSS][Shapes][BasicShape]")
  {
    CHECK(CollectComputedStyleDependencies(css::specified::BasicShape {css::specified::CircleFunction {
                                             css::specified::Circle {.Radius = NLP {1_css_px}}}})
            .Properties.empty());
    CHECK(CollectComputedStyleDependencies(css::specified::BasicShape {css::specified::CircleFunction {
                                             css::specified::Circle {.Radius = NLP {1_css_em}}}})
            .Properties
          == List<PropertyId> {PropertyId::FontSize});
    CHECK(CollectComputedStyleDependencies(css::specified::BasicShape {css::specified::XywhFunction {
                                             css::specified::Xywh {.Location = {LP {1_css_px}, LP {1_css_px}},
                                                                   .Size = {NLP {1_css_px}, NLP {1_css_px}},
                                                                   .Radii = Radii(NLP {1_css_em})}}})
            .Properties
          == List<PropertyId> {PropertyId::FontSize});

    size_t visited = 0;
    Func<IterationStatus(Value &)> visitor = [&](Value &)
    {
      ++visited;
      return IterationStatus::Continue;
    };
    CHECK(
      VisitValueChildren(visitor, css::specified::BasicShape {css::specified::PolygonFunction {
                                    css::specified::Polygon {.Vertices = {{LP {0_css_px}, LP {0_css_px}}}}}})
      == IterationStatus::Continue);
    CHECK(visited == 0);
  }
}
