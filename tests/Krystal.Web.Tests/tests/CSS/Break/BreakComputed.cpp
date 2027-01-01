#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Break/Computed/BoxDecorationBreak.hpp"
#include "Krystal.Web/CSS/Break/Computed/BreakBetween.hpp"
#include "Krystal.Web/CSS/Break/Computed/BreakInside.hpp"
#include "Krystal.Web/CSS/Break/Computed/Orphans.hpp"
#include "Krystal.Web/CSS/Break/Computed/Widows.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style orphans and widows", "[Style][Values][Break]")
  {
    using css::computed::Orphans;
    using css::computed::Widows;

    CHECK(css::computed::InitialOrphans() == Orphans {2});
    CHECK(css::computed::InitialWidows() == Widows {2});
    CHECK(Convert<Orphans, PropertyId::Orphans>(u8"3") == Orphans {3});
    CHECK(Convert<Widows, PropertyId::Widows>(u8"4") == Widows {4});
    CHECK(css::Blend(Orphans {2}, Orphans {4}, BlendingContext {0.5}) == Orphans {3});
  }

  TEST_CASE_METHOD(BuilderFixture, "Style break keywords", "[Style][Values][Break]")
  {
    namespace computed = css::computed;

    SECTION("break-before and break-after")
    {
      CHECK(Convert<computed::BreakBetween, PropertyId::BreakBefore>(u8"page")
            == computed::BreakBetween::Page);
      CHECK(Convert<computed::BreakBetween, PropertyId::BreakAfter>(u8"left")
            == computed::BreakBetween::LeftPage);
      CHECK(Serialised(computed::BreakBetween::RectoPage) == "recto");
    }

    SECTION("break-inside")
    {
      CHECK(Convert<computed::BreakInside, PropertyId::BreakInside>(u8"avoid-column")
            == computed::BreakInside::AvoidColumn);
      CHECK(Serialised(computed::BreakInside::AvoidPage) == "avoid-page");
    }

    SECTION("box-decoration-break")
    {
      CHECK(Convert<computed::BoxDecorationBreak, PropertyId::BoxDecorationBreak>(u8"clone")
            == computed::BoxDecorationBreak::Clone);
      CHECK(Serialised(computed::BoxDecorationBreak::Slice) == "slice");
    }
  }
}
