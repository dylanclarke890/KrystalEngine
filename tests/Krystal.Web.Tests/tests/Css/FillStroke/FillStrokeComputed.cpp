#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/FillStroke/Computed/StrokeDasharray.hpp"
#include "Krystal.Web/Css/FillStroke/Computed/StrokeDashoffset.hpp"
#include "Krystal.Web/Css/FillStroke/Computed/StrokeMiterlimit.hpp"
#include "Krystal.Web/Css/FillStroke/Computed/StrokeWidth.hpp"
#include "Krystal.Web/Css/FillStroke/Computed/SVGPaint.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Generic/ListOrNoneConversion.hpp"
#include "Krystal.Web/Css/Values/Generic/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style stroke-width converts numbers to pixels",
                   "[Style][Values][FillStroke]")
  {
    CHECK(Serialised(Convert<css::computed::StrokeWidth, PropertyId::StrokeWidth>(u8"2")) == "2px");
    CHECK(Serialised(Convert<css::computed::StrokeWidth, PropertyId::StrokeWidth>(u8"5%")) == "5%");
    CHECK(Convert<css::computed::StrokeMiterlimit, PropertyId::StrokeMiterlimit>(u8"6").Value.Value == 6.f);
  }

  TEST_CASE_METHOD(BuilderFixture, "Style stroke dashes", "[Style][Values][FillStroke]")
  {
    CHECK(Convert<css::computed::StrokeDasharray, PropertyId::StrokeDasharray>(u8"none").IsNone());
    auto dashes = Convert<css::computed::StrokeDasharray, PropertyId::StrokeDasharray>(u8"1px, 2%, 3");
    CHECK(Serialised(dashes) == "1px, 2%, 3px");

    SECTION("blending repeats the shorter list to a common length")
    {
      auto from = Convert<css::computed::StrokeDasharray, PropertyId::StrokeDasharray>(u8"0px, 10px");
      auto to = Convert<css::computed::StrokeDasharray, PropertyId::StrokeDasharray>(u8"10px, 20px, 30px");
      CHECK(Serialised(css::Blend(from, to, BlendingContext {0.5})) == "5px, 15px, 15px, 10px, 10px, 20px");

      // A multiple of the other's length is used as is.
      auto four =
        Convert<css::computed::StrokeDasharray, PropertyId::StrokeDasharray>(u8"10px, 20px, 30px, 40px");
      CHECK(Serialised(css::Blend(from, four, BlendingContext {0.5})) == "5px, 15px, 15px, 25px");
    }

    CHECK(Serialised(Convert<css::computed::StrokeDashoffset, PropertyId::StrokeDashoffset>(u8"5")) == "5px");
    CHECK(Serialised(Convert<css::computed::StrokeDashoffset, PropertyId::StrokeDashoffset>(u8"10%"))
          == "10%");
  }

  namespace
  {
    KRYS_NODISCARD css::computed::SVGPaint ConvertSVGPaint(BuilderFixture &fixture,
                                                           utf8_stringview value) noexcept
    {
      return fixture.Convert<css::computed::SVGPaint, PropertyId::Fill>(value);
    }
  }

  TEST_CASE_METHOD(BuilderFixture, "Style SVG paint", "[Style][Values][SVG]")
  {
    CHECK(ConvertSVGPaint(*this, u8"none").IsNone());

    auto red = ConvertSVGPaint(*this, u8"red");
    REQUIRE(red.IsColor());
    CHECK(Serialised(red) == "rgb(255, 0, 0)");
    CHECK_FALSE(ContainsCurrentColor(red));

    auto current = ConvertSVGPaint(*this, u8"currentcolor");
    CHECK(ContainsCurrentColor(current));
    CHECK(Style.DisallowsInheritanceFastPath());

    auto url = ConvertSVGPaint(*this, u8"url(#gradient)");
    CHECK(url.IsUrl());
    CHECK(url.HasUrl());
    CHECK_FALSE(url.HasColor());

    auto urlNone = ConvertSVGPaint(*this, u8"url(#gradient) none");
    CHECK(urlNone.IsUrlNone());

    auto urlColor = ConvertSVGPaint(*this, u8"url(#gradient) blue");
    REQUIRE(urlColor.IsUrlColor());
    CHECK(Serialised(*urlColor.TryAnyColor()) == "rgb(0, 0, 255)");

    SECTION("blending")
    {
      auto blue = ConvertSVGPaint(*this, u8"blue");
      CHECK(css::CanBlend(red, blue));
      CHECK(Serialised(css::Blend(red, blue, css::lerp::Context {Style, Style, 0.5})) == "rgb(128, 0, 128)");
      CHECK_FALSE(css::CanBlend(red, url));
      // Only colours compare for blending; everything else of the same type is equal.
      CHECK(css::EqualsForBlending(url, ConvertSVGPaint(*this, u8"url(#other)"),
                                   css::lerp::Context {Style, Style}));
      CHECK_FALSE(css::EqualsForBlending(red, url, css::lerp::Context {Style, Style}));
    }
  }
}
