#include "Krystal.Web/SVG/Graphics/Filters/SVGFilterPrimitives.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/Graphics/Context/NullGraphicsContext.hpp"
#include "Krystal.Web/Graphics/Filters/FilterOutsets.hpp"
#include "Krystal.Web/SVG/Elements/SVGFilterElement.hpp"
#include "Krystal.Web/SVG/SVGFilterPrimitiveStandardAttributes.hpp"

namespace krys::web::tests
{
  using css::tests::ResolverFixture;

  namespace
  {
    /// @brief A document with an SVG holding @p filters and a rect `#target` to filter, laid out.
    struct SVGFilterFixture : ResolverFixture
    {
      explicit SVGFilterFixture(utf8_stringview filters) noexcept
          : ResolverFixture(u8"<!DOCTYPE html><svg width=200 height=100>" + utf8_string(filters)
                            + u8"<rect id=target x=10 y=10 width=40 height=20 /></svg>")
      {
        (void)Document->UpdateLayout();
      }

      KRYS_NODISCARD web::SVGFilterElement &FilterById(DOMStringView id) noexcept
      {
        return Downcast<web::SVGFilterElement>(Downcast<web::SVGElement>(ById(id)));
      }

      /// @brief The primitives of the filter `#id`, applied to the target, or none when the filter is
      /// invalid.
      KRYS_NODISCARD Maybe<FilterPrimitiveGraph> Create(DOMStringView id) noexcept
      {
        NullGraphicsContext context;
        auto &target = Downcast<web::SVGElement>(ById(u8"target"));
        return BuildFilterPrimitiveGraph(&target, FilterById(id), {10, 10, 40, 20}, context);
      }
    };

    KRYS_NODISCARD utf8_string Representation(const FilterPrimitiveGraph &graph) noexcept
    {
      TextStream ts(TextStream::LineMode::MultipleLine);
      WriteFilterPrimitiveGraph(ts, graph);
      return ts.Release();
    }
  }

  TEST_CASE("SVGFilterPrimitives: builds the filter's graph", "[SVG][Filters][SVGFilterPrimitives]")
  {
    SVGFilterFixture fixture(
      u8R"(<filter id=f><feGaussianBlur in=SourceAlpha stdDeviation=2 result=blur />)"
      u8R"(<feOffset in=blur dx=3 dy=4 result=shadow /><feBlend in=SourceGraphic in2=shadow /></filter>)");

    auto filter = fixture.Create(u8"f");
    REQUIRE(filter);

    // Each effect follows its inputs; SourceAlpha's own input, the source graphic, isn't dumped.
    auto text = Representation(*filter);
    CAPTURE(css::tests::ToNarrow(text));
    CHECK(text == u8R"([feBlend mode="normal"]
  [SourceGraphic]
  [feOffset dx="3.00" dy="4.00"]
    [feGaussianBlur stdDeviation="2.00, 2.00"]
      [SourceAlpha]
)");

    // The filter region is the default, 10% past the target's box each way.
    CHECK(filter->Primitives.size() == 3);
    CHECK(filter->Result == 2);
    CHECK(filter->FilterRegion == RectF {6, 8, 48, 24});
    CHECK(filter->Primitives[0].Inputs
          == List<FilterPrimitiveInput> {{FilterPrimitiveInput::Kind::SourceAlpha}});
  }

  TEST_CASE("SVGFilterPrimitives: a primitive's default input is the previous result",
            "[SVG][Filters][SVGFilterPrimitives]")
  {
    SVGFilterFixture fixture(u8R"(<filter id=f><feOffset dx=1 result=a /><feGaussianBlur stdDeviation=1 />)"
                             u8R"(<feBlend in=a /></filter>)");

    auto filter = fixture.Create(u8"f");
    REQUIRE(filter);

    // The blur's input is the offset's result, named or not; the blend's second input is the blur's.
    auto text = Representation(*filter);
    CAPTURE(css::tests::ToNarrow(text));
    CHECK(text == u8R"([feBlend mode="normal"]
  [feOffset dx="1.00" dy="0.00"]
    [SourceGraphic]
  [feGaussianBlur stdDeviation="1.00, 1.00"]
    [feOffset dx="1.00" dy="0.00"]
      [SourceGraphic]
)");
  }

  TEST_CASE("SVGFilterPrimitives: an unknown input is the previous result",
            "[SVG][Filters][SVGFilterPrimitives]")
  {
    SVGFilterFixture fixture(
      u8R"(<filter id=f><feOffset in=missing dx=1 /><feOffset in=missing dx=2 /></filter>)");

    auto filter = fixture.Create(u8"f");
    REQUIRE(filter);
    auto text = Representation(*filter);
    CAPTURE(css::tests::ToNarrow(text));
    CHECK(text == u8R"([feOffset dx="2.00" dy="0.00"]
  [feOffset dx="1.00" dy="0.00"]
    [SourceGraphic]
)");
  }

  TEST_CASE("SVGFilterPrimitives: a filter without primitives is invalid",
            "[SVG][Filters][SVGFilterPrimitives]")
  {
    SVGFilterFixture fixture(u8R"(<filter id=bad><feGaussianBlur stdDeviation=-1 /></filter>)"
                             u8R"(<filter id=empty></filter><filter id=other><title /></filter>)");

    CHECK(fixture.Create(u8"bad"));
    CHECK_FALSE(fixture.Create(u8"empty"));
    CHECK_FALSE(fixture.Create(u8"other"));
  }

  TEST_CASE("SVGFilterPrimitives: what depends on a filter's target is left to be completed",
            "[SVG][Filters][SVGFilterPrimitives]")
  {
    // Built though none of it is rendered.
    SVGFilterFixture fixture(
      u8R"(<g style="display:none"><filter id=f><feFlood flood-color=red x=5 result=flood /><feImage)"
      u8R"( href="#target" /><feBlend in=flood color-interpolation-filters=sRGB /></filter></g>)");
    std::string completed;
    auto graph = BuildFilterPrimitiveGraph(
      fixture.FilterById(u8"f"),
      [&](const SVGFilterPrimitiveStandardAttributes &element, FilterPrimitive &primitive)
      {
        completed += css::tests::ToNarrow(element.LocalName().View()) + " ";
        CHECK_FALSE(primitive.Subregion);
        primitive.Subregion = FilterEffectGeometry(RectF(1, 2, 3, 4), {});
      });
    REQUIRE(graph);
    CHECK(completed == "feFlood feImage feBlend ");
    REQUIRE(graph->Primitives.size() == 3u);
    CHECK(graph->Primitives[2].Subregion);
    CHECK(graph->FilterRegion.IsEmpty());
    CHECK(std::get<FilterPrimitive::Flood>(graph->Primitives[0].Value).FloodColour
          == Colour {SRGBA<uint8> {255, 0, 0}});
    CHECK(graph->Primitives[0].ColourSpace == DestinationColourSpace::LinearSRGB);
    CHECK(graph->Primitives[2].ColourSpace == DestinationColourSpace::SRGB);
    CHECK_FALSE(std::get<FilterPrimitive::Image>(graph->Primitives[1].Value).Source);
  }

  TEST_CASE("SVGFilterPrimitives: primitives work in linear RGB unless they ask for sRGB",
            "[SVG][Filters][SVGFilterPrimitives]")
  {
    SVGFilterFixture fixture(
      u8R"(<filter id=f><feOffset id=linear dx=1 />)"
      u8R"(<feOffset id=srgb dx=2 style="color-interpolation-filters: sRGB" /></filter>)");

    auto filter = fixture.Create(u8"f");
    REQUIRE(filter);

    REQUIRE(filter->Primitives.size() == 2);
    CHECK(filter->Primitives[0].ColourSpace == DestinationColourSpace::LinearSRGB);
    CHECK(filter->Primitives[1].ColourSpace == DestinationColourSpace::SRGB);
  }

  TEST_CASE("SVGFilterPrimitives: a filter is the identity when all its primitives are",
            "[SVG][Filters][SVGFilterPrimitives]")
  {
    SVGFilterFixture fixture(u8R"(<filter id=identity><feOffset /><feGaussianBlur stdDeviation=0 /></filter>)"
                             u8R"(<filter id=moves><feOffset dx=1 /></filter><filter id=empty></filter>)"
                             u8R"(<filter id=flood><feFlood /></filter>)");

    CHECK(IsIdentityFilter(fixture.FilterById(u8"identity")));
    CHECK_FALSE(IsIdentityFilter(fixture.FilterById(u8"moves")));
    CHECK_FALSE(IsIdentityFilter(fixture.FilterById(u8"empty")));
    CHECK_FALSE(IsIdentityFilter(fixture.FilterById(u8"flood")));
  }

  TEST_CASE("SVGFilterPrimitives: a filter's outsets add up along its graph",
            "[SVG][Filters][SVGFilterPrimitives]")
  {
    SVGFilterFixture fixture(
      u8R"(<filter id=chain><feGaussianBlur stdDeviation=2 /><feOffset dx=5 dy=-3 /></filter>)"
      u8R"(<filter id=fork><feOffset dx=4 result=a /><feOffset in=SourceGraphic dx=-6 />)"
      u8R"(<feBlend in=a /></filter>)"
      u8R"(<filter id=units primitiveUnits=objectBoundingBox><feOffset dx=.5 /></filter>)");

    // A chain adds its primitives' outsets.
    CHECK(FilterOutsets(fixture.FilterById(u8"chain"), {10, 10, 40, 20})
          == BlurOutsets({2, 2}) + OffsetOutsets({5, -3}));

    // Inputs side by side take the larger of their outsets.
    CHECK(FilterOutsets(fixture.FilterById(u8"fork"), {10, 10, 40, 20})
          == max(OffsetOutsets({4, 0}), OffsetOutsets({-6, 0})));

    // In object bounding box units, the offset is a fraction of the target's size.
    CHECK(FilterOutsets(fixture.FilterById(u8"units"), {10, 10, 40, 20}) == OffsetOutsets({20, 0}));
    CHECK(ResolvedPrimitiveSize({.5f, .25f}, {10, 10, 40, 20}, SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX)
          == SizeF {20, 5});
    CHECK(ResolvedPrimitiveSize({.5f, .25f}, {10, 10, 40, 20}, SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE)
          == SizeF {.5f, .25f});
  }

  TEST_CASE("SVGFilterPrimitives: a reused result name refers to the latest primitive",
            "[SVG][Filters][SVGFilterPrimitives]")
  {
    // The second offset reads the first (the only `a` so far), and the blend reads the second.
    SVGFilterFixture fixture(u8R"(<filter id=f><feOffset dx=1 result=a /><feOffset in=a dx=2 result=a />)"
                             u8R"(<feBlend in=a in2=SourceGraphic /></filter>)");

    auto filter = fixture.Create(u8"f");
    REQUIRE(filter);
    auto text = Representation(*filter);
    CAPTURE(css::tests::ToNarrow(text));
    CHECK(text == u8R"([feBlend mode="normal"]
  [feOffset dx="2.00" dy="0.00"]
    [feOffset dx="1.00" dy="0.00"]
      [SourceGraphic]
  [SourceGraphic]
)");
  }
}
