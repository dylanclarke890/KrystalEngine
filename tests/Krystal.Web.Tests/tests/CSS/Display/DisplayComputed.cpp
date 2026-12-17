#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Display/Computed/Display.hpp"
#include "Krystal.Web/CSS/Display/Computed/Order.hpp"
#include "Krystal.Web/CSS/Display/Computed/Visibility.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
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

  TEST_CASE("display: blockifying and inlinifying", "[Style][Values][Display]")
  {
    using css::computed::Display;
    STATIC_CHECK(Blockify(Display::Inline) == Display::Block);
    STATIC_CHECK(Blockify(Display::InlineGridLanes) == Display::GridLanes);
    STATIC_CHECK(Blockify(Display::Ruby) == Display::RubyBlock);
    STATIC_CHECK(Blockify(Display::RubyAnnotation) == Display::Block);
    STATIC_CHECK(Blockify(Display::TableCell) == Display::Block);
    STATIC_CHECK(Blockify(Display::ListItem) == Display::ListItem);
    STATIC_CHECK(Blockify(Display::FlowRoot) == Display::FlowRoot);
    STATIC_CHECK(Blockify(Display::None) == Display::None);

    STATIC_CHECK(Inlinify(Display::Block) == Display::InlineBlock);
    STATIC_CHECK(Inlinify(Display::FlowRoot) == Display::InlineBlock);
    STATIC_CHECK(Inlinify(Display::TableCell) == Display::TableCell);
    STATIC_CHECK(Inlinify(Display::Table) == Display::InlineTable);
    STATIC_CHECK(Inlinify(Display::RubyBlock) == Display::Ruby);
    STATIC_CHECK(Inlinify(Display::RubyBase) == Display::RubyBase);
    STATIC_CHECK(Inlinify(Display::InlineFlex) == Display::InlineFlex);
    STATIC_CHECK(Inlinify(Display::Contents) == Display::Contents);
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
