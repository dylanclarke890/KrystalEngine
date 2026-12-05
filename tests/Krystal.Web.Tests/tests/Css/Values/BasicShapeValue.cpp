#include "Krystal.Web/Css/Values/BasicShapeValue.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/PositionTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using LP = css::specified::LengthPercentage<>;
    using NLP = css::specified::LengthPercentage<NonNegative>;
  }

  TEST_CASE_METHOD(ValueFixture, "BasicShapeValue::Create", "[CSS][Values][BasicShapeValue]")
  {
    css::specified::BasicShape shape =
      css::specified::CircleFunction {css::specified::Circle {.Radius = NLP {1_css_px}}};
    auto value = BasicShapeValue::Create(shape);
    CHECK(Is<BasicShapeValue>(*value));
    CHECK(value->GetShape() == shape);
  }

  TEST_CASE_METHOD(ValueFixture, "BasicShapeValue serialisation", "[CSS][Values][BasicShapeValue]")
  {
    CHECK(CssText(*BasicShapeValue::Create(css::specified::BasicShape {
            css::specified::CircleFunction {css::specified::Circle {.Radius = NLP {1_css_px}}}}))
          == "circle(1px)");
    CHECK(CssText(*BasicShapeValue::Create(css::specified::BasicShape {css::specified::CircleFunction {
            css::specified::Circle {.Radius = css::specified::Circle::Extent {keywords::ClosestSide {}},
                                    .Position = CentrePosition()}}}))
          == "circle(at center center)");
    CHECK(CssText(*BasicShapeValue::Create(
            css::specified::BasicShape {css::specified::InsetFunction {css::specified::Inset {
              .Insets = {LP {1_css_px}}, .Radii = css::specified::BorderRadius::DefaultValue()}}}))
          == "inset(1px)");
    CHECK(CssText(*BasicShapeValue::Create(css::specified::BasicShape {
            css::specified::PathFunction {css::specified::Path {.Data = {SVGPathByteStream(u8"M 0 0")}}}}))
          == "path(\"M 0 0\")");
  }

  TEST_CASE_METHOD(ValueFixture, "BasicShapeValue equality and hashing", "[CSS][Values][BasicShapeValue]")
  {
    auto a = BasicShapeValue::Create(css::specified::BasicShape {
      css::specified::CircleFunction {css::specified::Circle {.Radius = NLP {1_css_px}}}});
    auto b = BasicShapeValue::Create(css::specified::BasicShape {
      css::specified::CircleFunction {css::specified::Circle {.Radius = NLP {1_css_px}}}});
    auto c = BasicShapeValue::Create(css::specified::BasicShape {
      css::specified::CircleFunction {css::specified::Circle {.Radius = NLP {2_css_px}}}});
    auto ellipse = BasicShapeValue::Create(css::specified::BasicShape {
      css::specified::EllipseFunction {css::specified::Ellipse {.Radii = {NLP {1_css_px}, NLP {1_css_px}}}}});

    CHECK(*a == *b);
    CHECK_FALSE(*a == *c);
    CHECK_FALSE(*a == *ellipse);

    // `BasicShapeValue` has no hash of its own.
    size_t seed = 0uz;
    CHECK_FALSE(a->AddHash(seed));
  }

  TEST_CASE_METHOD(ValueFixture, "BasicShapeValue visitation", "[CSS][Values][BasicShapeValue]")
  {
    auto value = BasicShapeValue::Create(css::specified::BasicShape {css::specified::CircleFunction {
      css::specified::Circle {.Radius = NLP {1_css_px}, .Position = CentrePosition()}}});
    CHECK(Children(*value).empty());
    CHECK_FALSE(value->MayDependOnBaseUrl());
  }
}
