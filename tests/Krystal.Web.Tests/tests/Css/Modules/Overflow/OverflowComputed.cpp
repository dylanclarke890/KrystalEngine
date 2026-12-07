#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Computed/BlockEllipsis.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Computed/MaximumLines.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Computed/ScrollbarGutter.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Computed/ScrollBehavior.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSpecifiedConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueIdMappings.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/SpecifiedConversion.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style block-ellipsis and max-lines", "[Style][Values][Overflow]")
  {
    CHECK(Convert<css::computed::BlockEllipsis, PropertyId::BlockEllipsis>(u8"none").IsNone());
    CHECK(Convert<css::computed::BlockEllipsis, PropertyId::BlockEllipsis>(u8"auto").IsAuto());
    auto string = Convert<css::computed::BlockEllipsis, PropertyId::BlockEllipsis>(u8"\"...\"");
    CHECK(string.IsString());
    CHECK(Serialised(string) == "\"...\"");
    CHECK(Convert<css::computed::MaximumLines, PropertyId::MaxLines>(u8"none").IsNone());
    CHECK(Convert<css::computed::MaximumLines, PropertyId::MaxLines>(u8"3")
          == css::computed::MaximumLines {css::computed::MaximumLines::Value {3}});
  }

  TEST_CASE_METHOD(BuilderFixture, "Style scroll-behavior and scrollbar-gutter", "[Style][Values][Overflow]")
  {
    CHECK(Convert<css::computed::ScrollBehavior, PropertyId::ScrollBehavior>(u8"smooth")
          == css::computed::ScrollBehavior::Smooth);

    CHECK(Convert<css::computed::ScrollbarGutter, PropertyId::ScrollbarGutter>(u8"auto").IsAuto());
    CHECK(Convert<css::computed::ScrollbarGutter, PropertyId::ScrollbarGutter>(u8"stable").IsStable());
    auto bothEdges =
      Convert<css::computed::ScrollbarGutter, PropertyId::ScrollbarGutter>(u8"stable both-edges");
    CHECK(bothEdges.IsStableBothEdges());
    CHECK(Serialised(bothEdges) == "stable both-edges");
  }
}
