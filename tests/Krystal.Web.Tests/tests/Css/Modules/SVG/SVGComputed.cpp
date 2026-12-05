#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGBaselineShift.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGGlyphOrientationHorizontal.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGGlyphOrientationVertical.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGPaint.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGPaintOrder.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGPathData.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGStrokeDasharray.hpp"
#include "Krystal.Web/Css/Modules/SVG/Computed/SVGStrokeDashoffset.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  namespace
  {
    KRYS_NODISCARD css::computed::SVGPaint ConvertPaint(BuilderFixture &fixture,
                                                        utf8_stringview value) noexcept
    {
      auto parsed = fixture.Parse(PropertyId::Fill, value);
      fixture.ResetState();
      return ConvertCSSValueToStyle<css::computed::SVGPaint>(*fixture.State, *parsed);
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style SVG paint", "[Style][Values][SVG]")
  {
    CHECK(ConvertPaint(*this, u8"none").IsNone());

    auto red = ConvertPaint(*this, u8"red");
    REQUIRE(red.IsColor());
    CHECK(Serialised(red) == "rgb(255, 0, 0)");
    CHECK_FALSE(ContainsCurrentColor(red));

    auto current = ConvertPaint(*this, u8"currentcolor");
    CHECK(ContainsCurrentColor(current));
    CHECK(Style.DisallowsFastPathInheritance());

    auto url = ConvertPaint(*this, u8"url(#gradient)");
    CHECK(url.IsUrl());
    CHECK(url.HasUrl());
    CHECK_FALSE(url.HasColor());

    auto urlNone = ConvertPaint(*this, u8"url(#gradient) none");
    CHECK(urlNone.IsUrlNone());

    auto urlColor = ConvertPaint(*this, u8"url(#gradient) blue");
    REQUIRE(urlColor.IsUrlColor());
    CHECK(Serialised(*urlColor.TryAnyColor()) == "rgb(0, 0, 255)");

    SECTION("blending")
    {
      auto blue = ConvertPaint(*this, u8"blue");
      CHECK(Blending<css::computed::SVGPaint> {}.CanBlend(red, blue));
      CHECK(
        Serialised(Blending<css::computed::SVGPaint> {}.Blend(red, blue, Style, Style, BlendingContext {0.5}))
        == "rgb(128, 0, 128)");
      CHECK_FALSE(Blending<css::computed::SVGPaint> {}.CanBlend(red, url));
      // Only colours compare for blending; everything else of the same type is equal.
      CHECK(
        Blending<css::computed::SVGPaint> {}.Equals(url, ConvertPaint(*this, u8"url(#other)"), Style, Style));
      CHECK_FALSE(Blending<css::computed::SVGPaint> {}.Equals(red, url, Style, Style));
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style SVG stroke dashes", "[Style][Values][SVG]")
  {
    CHECK(Convert<css::computed::SVGStrokeDasharray>(PropertyId::StrokeDasharray, u8"none").IsNone());
    auto dashes = Convert<css::computed::SVGStrokeDasharray>(PropertyId::StrokeDasharray, u8"1px, 2%, 3");
    CHECK(Serialised(dashes) == "1px, 2%, 3px");

    SECTION("blending repeats the shorter list to a common length")
    {
      auto from = Convert<css::computed::SVGStrokeDasharray>(PropertyId::StrokeDasharray, u8"0px, 10px");
      auto to = Convert<css::computed::SVGStrokeDasharray>(PropertyId::StrokeDasharray, u8"10px, 20px, 30px");
      CHECK(Serialised(Blending<css::computed::SVGStrokeDasharray> {}.Blend(from, to, BlendingContext {0.5}))
            == "5px, 15px, 15px, 10px, 10px, 20px");

      // A multiple of the other's length is used as is.
      auto four =
        Convert<css::computed::SVGStrokeDasharray>(PropertyId::StrokeDasharray, u8"10px, 20px, 30px, 40px");
      CHECK(
        Serialised(Blending<css::computed::SVGStrokeDasharray> {}.Blend(from, four, BlendingContext {0.5}))
        == "5px, 15px, 15px, 25px");
    }

    CHECK(Serialised(Convert<css::computed::SVGStrokeDashoffset>(PropertyId::StrokeDashoffset, u8"5"))
          == "5px");
    CHECK(Serialised(Convert<css::computed::SVGStrokeDashoffset>(PropertyId::StrokeDashoffset, u8"10%"))
          == "10%");
  }

  TEST_CASE_METHOD(BuilderFixture, "Style SVG text and paint order", "[Style][Values][SVG]")
  {
    CHECK(Convert<css::computed::SVGBaselineShift>(PropertyId::BaselineShift, u8"sub").IsSub());
    CHECK(Convert<css::computed::SVGBaselineShift>(PropertyId::BaselineShift, u8"super").IsSuper());
    CHECK(Serialised(Convert<css::computed::SVGBaselineShift>(PropertyId::BaselineShift, u8"10px"))
          == "10px");

    CHECK(Convert<css::computed::SVGGlyphOrientationVertical>(PropertyId::GlyphOrientationVertical, u8"auto")
          == css::computed::SVGGlyphOrientationVertical::Auto);
    CHECK(Convert<css::computed::SVGGlyphOrientationVertical>(PropertyId::GlyphOrientationVertical, u8"90deg")
          == css::computed::SVGGlyphOrientationVertical::Degrees90);
    CHECK(Convert<css::computed::SVGGlyphOrientationHorizontal>(PropertyId::GlyphOrientationHorizontal,
                                                                u8"180deg")
          == css::computed::SVGGlyphOrientationHorizontal::Degrees180);

    CHECK(Convert<css::computed::SVGPaintOrder>(PropertyId::PaintOrder, u8"normal").IsNormal());
    auto order = Convert<css::computed::SVGPaintOrder>(PropertyId::PaintOrder, u8"markers stroke");
    CHECK(Serialised(order) == "markers stroke");
    auto types = order.PaintTypes();
    CHECK(types[0] == css::computed::PaintType::Markers);
    CHECK(types[1] == css::computed::PaintType::Stroke);
    CHECK(types[2] == css::computed::PaintType::Fill);
  }

  TEST_CASE_METHOD(BuilderFixture, "Style SVG path data", "[Style][Values][SVG]")
  {
    CHECK(Convert<css::computed::SVGPathData>(PropertyId::D, u8"none").IsNone());
    auto from = Convert<css::computed::SVGPathData>(PropertyId::D, u8"path('M 0 0 L 10 10')");
    REQUIRE(from.IsPath());
    CHECK(Serialised(from) == "path(\"M 0 0 L 10 10\")");

    auto to = Convert<css::computed::SVGPathData>(PropertyId::D, u8"path('M 10 10 L 30 50')");
    CHECK(Blending<css::computed::SVGPathData> {}.CanBlend(from, to));
    CHECK(Serialised(Blending<css::computed::SVGPathData> {}.Blend(from, to, BlendingContext {0.5}))
          == "path(\"M 5 5 L 20 30\")");
    CHECK_FALSE(Blending<css::computed::SVGPathData> {}.CanBlend(
      from, Convert<css::computed::SVGPathData>(PropertyId::D, u8"none")));
  }
}
