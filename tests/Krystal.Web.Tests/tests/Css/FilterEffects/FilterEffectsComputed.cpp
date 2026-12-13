#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/Css/Values/Computed/Storage/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Css/Values/Generic/ListOrNoneConversion.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Filters/FilterFunctions.hpp"

namespace krys::web::css::tests
{
  using Catch::Approx;
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style Filter", "[Style][Values][FilterEffects]")
  {
    CHECK(Convert<css::computed::Filter, PropertyId::Filter>(u8"none").IsNone());
    CHECK(Serialised(Convert<css::computed::Filter, PropertyId::Filter>(u8"none")) == "none");

    auto filter = Convert<css::computed::Filter, PropertyId::Filter>(
      u8"blur(4px) grayscale(50%) drop-shadow(1px 2px 3px black)");
    CHECK(Serialised(filter) == "blur(4px) grayscale(0.5) drop-shadow(rgb(0, 0, 0) 1px 2px 3px)");
    CHECK(filter.HasFilterThatMovesPixels());
    CHECK_FALSE(filter.HasReferenceFilter());

    auto functions = ToFilterFunctions(filter, Style);
    REQUIRE(functions);
    REQUIRE(functions->size() == 3);
    CHECK((*functions)[0] == krys::FilterFunction::Blur(4));
    CHECK((*functions)[1]
          == krys::FilterFunction::ColourFunction(krys::FilterFunction::Kind::Grayscale, 0.5));
    CHECK((*functions)[2] == krys::FilterFunction::DropShadow({1, 2}, 3, Colour::black));
    CHECK(filter.Outsets(1.0f) == Outsets(*functions));
    // The lengths are used at the zoom.
    CHECK(ZoomedFilterFunction(krys::FilterFunction::Blur(4), 2.0f) == krys::FilterFunction::Blur(8));
    CHECK(ZoomedFilterFunction(krys::FilterFunction::DropShadow({1, 2}, 3, Colour::black), 2.0f)
          == krys::FilterFunction::DropShadow({2, 4}, 6, Colour::black));
    CHECK(ZoomedFilterFunction(
            krys::FilterFunction::ColourFunction(krys::FilterFunction::Kind::Grayscale, 0.5), 2.0f)
          == krys::FilterFunction::ColourFunction(krys::FilterFunction::Kind::Grayscale, 0.5));

    SECTION("functions")
    {
      CHECK(Serialised(
              Convert<css::computed::Filter, PropertyId::Filter>(u8"brightness(2) contrast(150%) invert()"))
            == "brightness(2) contrast(1.5) invert(1)");
      CHECK(
        Serialised(Convert<css::computed::Filter, PropertyId::Filter>(u8"hue-rotate(1turn) opacity(0.25)"))
        == "hue-rotate(360deg) opacity(0.25)");
      CHECK(Serialised(Convert<css::computed::Filter, PropertyId::Filter>(u8"saturate(3) sepia(1)"))
            == "saturate(3) sepia(1)");
    }

    SECTION("reference")
    {
      auto reference = Convert<css::computed::Filter, PropertyId::Filter>(u8"url(#a)");
      CHECK(reference.IsReferenceFilter());
      CHECK(reference.HasReferenceFilter());
      CHECK_FALSE(css::CanBlend(reference, filter, BlendingContext {}));
    }

    SECTION("blending")
    {
      auto from = Convert<css::computed::Filter, PropertyId::Filter>(u8"blur(0px)");
      auto to = Convert<css::computed::Filter, PropertyId::Filter>(u8"blur(10px) brightness(3)");
      CHECK(css::CanBlend(from, to, BlendingContext {}));
      CHECK(Serialised(css::Blend(from, to, css::lerp::Context {Style, Style, 0.5}))
            == "blur(5px) brightness(2)");
      CHECK(Serialised(css::Blend(css::computed::Filter {css::keywords::None {}}, to,
                                  css::lerp::Context {Style, Style, 0.5}))
            == "blur(5px) brightness(2)");

      // Shadows blend their colours, resolved against each end's current colour.
      auto shadowFrom =
        Convert<css::computed::Filter, PropertyId::Filter>(u8"drop-shadow(0 0 0 currentcolor)");
      auto shadowTo = Convert<css::computed::Filter, PropertyId::Filter>(u8"drop-shadow(4px 2px 2px blue)");
      auto white = ComputedStyle::Create();
      white.SetColor(Colour {Colour::white});
      CHECK(Serialised(css::Blend(shadowFrom, shadowTo, css::lerp::Context {white, Style, 0.5}))
            == "drop-shadow(rgb(128, 128, 255) 2px 1px 1px)");
    }

    SECTION("backdrop-filter")
    {
      CHECK(Serialised(Convert<css::computed::Filter, PropertyId::BackdropFilter>(u8"blur(2px)"))
            == "blur(2px)");
    }
  }
}
