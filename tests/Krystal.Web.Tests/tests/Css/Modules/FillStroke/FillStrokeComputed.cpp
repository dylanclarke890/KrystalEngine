#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/FillStroke/Computed/StrokeMiterlimit.hpp"
#include "Krystal.Web/Css/Modules/FillStroke/Computed/StrokeWidth.hpp"
#include "Krystal.Web/Css/Modules/FillStroke/Computed/SVGStrokeDasharray.hpp"
#include "Krystal.Web/Css/Modules/FillStroke/Computed/SVGStrokeDashoffset.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style stroke-width converts numbers to pixels",
                   "[Style][Values][FillStroke]")
  {
    CHECK(Serialised(Convert<css::computed::StrokeWidth>(PropertyId::StrokeWidth, u8"2")) == "2px");
    CHECK(Serialised(Convert<css::computed::StrokeWidth>(PropertyId::StrokeWidth, u8"5%")) == "5%");
    CHECK(Convert<css::computed::StrokeMiterlimit>(PropertyId::StrokeMiterlimit, u8"6").Value.Value == 6.f);
  }

  TEST_CASE_METHOD(BuilderFixture, "Style stroke dashes", "[Style][Values][FillStroke]")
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
}
