#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/SVG/Computed/PaintOrder.hpp"
#include "Krystal.Web/CSS/SVG/Computed/SVGPathData.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style SVG paint order", "[Style][Values][SVG]")
  {
    CHECK(Convert<css::computed::PaintOrder, PropertyId::PaintOrder>(u8"normal").IsNormal());
    auto order = Convert<css::computed::PaintOrder, PropertyId::PaintOrder>(u8"markers stroke");
    CHECK(Serialised(order) == "markers stroke");
    auto types = order.PaintTypes();
    CHECK(types[0] == css::computed::PaintType::Markers);
    CHECK(types[1] == css::computed::PaintType::Stroke);
    CHECK(types[2] == css::computed::PaintType::Fill);
  }

  TEST_CASE_METHOD(BuilderFixture, "Style SVG path data", "[Style][Values][SVG]")
  {
    CHECK(Convert<css::computed::SVGPathData, PropertyId::D>(u8"none").IsNone());
    auto from = Convert<css::computed::SVGPathData, PropertyId::D>(u8"path('M 0 0 L 10 10')");
    REQUIRE(from.IsPath());
    CHECK(Serialised(from) == "path(\"M 0 0 L 10 10\")");

    auto to = Convert<css::computed::SVGPathData, PropertyId::D>(u8"path('M 10 10 L 30 50')");
    CHECK(css::CanBlend(from, to));
    CHECK(Serialised(css::Blend(from, to, BlendingContext {0.5})) == "path(\"M 5 5 L 20 30\")");
    CHECK_FALSE(css::CanBlend(from, Convert<css::computed::SVGPathData, PropertyId::D>(u8"none")));
  }
}
