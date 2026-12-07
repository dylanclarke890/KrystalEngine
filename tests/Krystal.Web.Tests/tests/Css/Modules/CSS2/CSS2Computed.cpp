#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/CSS2/Computed/ZIndex.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSpecifiedConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/SpecifiedConversion.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style z-index", "[Style][Values][CSS2]")
  {
    using css::computed::ZIndex;

    CHECK(Convert<ZIndex, PropertyId::ZIndex>(u8"auto").IsAuto());
    CHECK(Convert<ZIndex, PropertyId::ZIndex>(u8"-3").TryValue() == ZIndex::Value {-3});
    CHECK(Serialised(ZIndex {css::keywords::Auto {}}) == "auto");
    CHECK(Serialised(ZIndex {7}) == "7");
    CHECK_FALSE(CanBlend(ZIndex {css::keywords::Auto {}}, ZIndex {1}));
    CHECK(Blending<ZIndex> {}.Blend(ZIndex {0}, ZIndex {10}, BlendingContext {0.5}) == ZIndex {5});
  }
}
