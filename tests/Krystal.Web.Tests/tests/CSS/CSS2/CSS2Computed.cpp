#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/ZIndex.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style z-index", "[Style][Values][CSS2]")
  {
    using css::computed::ZIndex;

    CHECK(Convert<ZIndex, PropertyId::ZIndex>(u8"auto").IsAuto());
    CHECK(Convert<ZIndex, PropertyId::ZIndex>(u8"-3").TryValue() == ZIndex::Value {-3});
    CHECK(Convert<ZIndex, PropertyId::ZIndex>(u8"2147483647").TryValue() == ZIndex::Value {2'147'483'647});
    CHECK(Convert<ZIndex, PropertyId::ZIndex>(u8"99999999999").TryValue() == ZIndex::Value {2'147'483'647});
    CHECK(Serialised(ZIndex {css::keywords::Auto {}}) == "auto");
    CHECK(Serialised(ZIndex {7}) == "7");
    CHECK_FALSE(css::CanBlend(ZIndex {css::keywords::Auto {}}, ZIndex {1}));
    CHECK(css::Blend(ZIndex {0}, ZIndex {10}, BlendingContext {0.5}) == ZIndex {5});
  }
}
