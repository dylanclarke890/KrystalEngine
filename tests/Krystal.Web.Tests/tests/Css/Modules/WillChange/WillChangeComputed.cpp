#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/WillChange/Computed/WillChange.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/SpecifiedConversion.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style will-change", "[Style][Values][WillChange]")
  {
    CHECK(Convert<css::computed::WillChange, PropertyId::WillChange>(u8"auto").IsAuto());

    auto scroll = Convert<css::computed::WillChange, PropertyId::WillChange>(u8"scroll-position");
    CHECK(scroll.ContainsScrollPosition());
    CHECK_FALSE(scroll.CanCreateStackingContext());

    auto properties =
      Convert<css::computed::WillChange, PropertyId::WillChange>(u8"transform, opacity, contents");
    CHECK(properties.ContainsProperty(PropertyId::Transform));
    CHECK(properties.ContainsProperty(PropertyId::Opacity));
    CHECK(properties.ContainsContents());
    CHECK(properties.CanCreateStackingContext());
    CHECK(properties.CanTriggerCompositing());
    CHECK(properties.CanTriggerCompositingOnInline());
    CHECK(properties.CreatesContainingBlockForOutOfFlowPositioned(false));
    CHECK(Serialised(properties) == "transform, opacity, contents");

    CHECK(properties
          == Convert<css::computed::WillChange, PropertyId::WillChange>(u8"transform, opacity, contents"));
    CHECK_FALSE(properties == scroll);
  }
}
