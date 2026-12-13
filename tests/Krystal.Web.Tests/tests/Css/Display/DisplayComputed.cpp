#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Display/Computed/Display.hpp"
#include "Krystal.Web/Css/Display/Computed/Order.hpp"
#include "Krystal.Web/Css/Display/Computed/Visibility.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/Storage/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style display values", "[Style][Values][Display]")
  {
    namespace computed = css::computed;

    SECTION("display")
    {
      CHECK(Convert<computed::Display, PropertyId::Display>(u8"inline-flex")
            == computed::Display::InlineFlex);
      CHECK(css::FromKeywordId<computed::Display>(css::ToKeywordId(computed::Display::FlowRoot))
            == computed::Display::FlowRoot);
      CHECK(Serialised(computed::Display::TableRowGroup) == "table-row-group");
    }

    SECTION("visibility")
    {
      CHECK(Convert<computed::Visibility, PropertyId::Visibility>(u8"collapse")
            == computed::Visibility::Collapse);
      CHECK(Serialised(computed::Visibility::Hidden) == "hidden");
    }

    SECTION("order")
    {
      CHECK(Convert<computed::Order, PropertyId::Order>(u8"-2").Value == -2);
    }
  }

  TEST_CASE("display: blending", "[Style][Values][Display]")
  {
    using css::computed::Display;
    CHECK_FALSE(css::CanBlend(Display::None, Display::Block));

    // Discrete, but none only holds at its end.
    CHECK(css::Blend(Display::None, Display::Block, BlendingContext {0, true}) == Display::None);
    CHECK(css::Blend(Display::None, Display::Block, BlendingContext {0.3, true}) == Display::Block);
    CHECK(css::Blend(Display::Block, Display::None, BlendingContext {0.7, true}) == Display::Block);
    CHECK(css::Blend(Display::Block, Display::None, BlendingContext {1, true}) == Display::None);
    CHECK(css::Blend(Display::Block, Display::Flex, BlendingContext {0.3, true}) == Display::Block);
    CHECK(css::Blend(Display::Block, Display::Flex, BlendingContext {0.7, true}) == Display::Flex);
  }

  TEST_CASE("visibility: blending", "[Style][Values][Display]")
  {
    using css::computed::Visibility;
    CHECK(css::CanBlend(computed::Visibility::Hidden, computed::Visibility::Visible));
    CHECK_FALSE(css::CanBlend(computed::Visibility::Hidden, computed::Visibility::Collapse));

    // Visible everywhere between the ends.
    CHECK(css::Blend(computed::Visibility::Hidden, computed::Visibility::Visible, BlendingContext {0})
          == computed::Visibility::Hidden);
    CHECK(css::Blend(computed::Visibility::Hidden, computed::Visibility::Visible, BlendingContext {0.1})
          == computed::Visibility::Visible);
    CHECK(css::Blend(computed::Visibility::Visible, computed::Visibility::Collapse, BlendingContext {0.9})
          == computed::Visibility::Visible);
    CHECK(css::Blend(computed::Visibility::Visible, computed::Visibility::Collapse, BlendingContext {1})
          == computed::Visibility::Collapse);

    // Neither is visible: a swap halfway.
    CHECK(
      css::Blend(computed::Visibility::Hidden, computed::Visibility::Collapse, BlendingContext {0.4, true})
      == computed::Visibility::Hidden);
    CHECK(
      css::Blend(computed::Visibility::Hidden, computed::Visibility::Collapse, BlendingContext {0.6, true})
      == computed::Visibility::Collapse);
  }
}
