#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Scrollbars/Computed/ScrollbarColor.hpp"
#include "Krystal.Web/Css/Modules/Scrollbars/Computed/ScrollbarWidth.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueIdMappings.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/SpecifiedConversion.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style scrollbar-width and scrollbar-color", "[Style][Values][Scrollbars]")
  {
    CHECK(Convert<css::computed::ScrollbarWidth, PropertyId::ScrollbarWidth>(u8"thin")
          == css::computed::ScrollbarWidth::Thin);
    CHECK(Serialised(css::computed::ScrollbarWidth::None) == "none");

    CHECK(Convert<css::computed::ScrollbarColor, PropertyId::ScrollbarColor>(u8"auto").IsAuto());
    auto colors = Convert<css::computed::ScrollbarColor, PropertyId::ScrollbarColor>(u8"red blue");
    REQUIRE(colors.IsParts());
    CHECK(colors.TryValue().value().Thumb == css::computed::Color {Colour::red});
    CHECK(colors.TryValue().value().Track == css::computed::Color {Colour::blue});
    CHECK(Serialised(colors) == "rgb(255, 0, 0) rgb(0, 0, 255)");
    CHECK_FALSE(IsInvalid());
  }
}
