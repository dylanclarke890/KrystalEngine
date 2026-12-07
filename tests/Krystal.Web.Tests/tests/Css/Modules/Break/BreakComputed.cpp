#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Break/Computed/BoxDecorationBreak.hpp"
#include "Krystal.Web/Css/Modules/Break/Computed/BreakBetween.hpp"
#include "Krystal.Web/Css/Modules/Break/Computed/BreakInside.hpp"
#include "Krystal.Web/Css/Modules/Break/Computed/Orphans.hpp"
#include "Krystal.Web/Css/Modules/Break/Computed/Widows.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSpecifiedConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSpecifiedConversion.hpp"
#include "Krystal.Web/Style/Values/SpecifiedConversion.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style orphans and widows", "[Style][Values][Break]")
  {
    using css::computed::Orphans;
    using css::computed::Widows;

    CHECK(Convert<Orphans, PropertyId::Orphans>(u8"3").TryInteger() == Orphans::Integer {3});
    CHECK(Convert<Widows, PropertyId::Widows>(u8"4").IsInteger());
    CHECK(Blending<Orphans>::Blend(Orphans {Orphans::Integer {2}}, Orphans {Orphans::Integer {4}},
                                   BlendingContext {0.5})
          == Orphans {Orphans::Integer {3}});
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
