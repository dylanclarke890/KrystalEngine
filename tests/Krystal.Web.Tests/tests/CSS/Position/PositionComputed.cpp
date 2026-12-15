#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Position/Computed/Inset.hpp"
#include "Krystal.Web/CSS/Position/Computed/Overlay.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;
  using namespace css::literals;

  TEST_CASE_METHOD(BuilderFixture, "Style Inset", "[Style][Values][Position]")
  {
    CHECK(Convert<css::computed::InsetEdge, PropertyId::Top>(u8"auto").IsAuto());
    CHECK(Convert<css::computed::InsetEdge, PropertyId::Top>(u8"-1em")
          == css::computed::InsetEdge {-16_css_px});
    CHECK(Serialised(css::computed::InsetBox {
            css::computed::InsetEdge {css::keywords::Auto {}}, css::computed::InsetEdge {1_css_px},
            css::computed::InsetEdge {css::keywords::Auto {}}, css::computed::InsetEdge {1_css_px}})
          == "auto 1px");
  }

  TEST_CASE("overlay: blending", "[Style][Values][Position]")
  {
    using css::computed::Overlay;
    CHECK_FALSE(css::CanBlend(computed::Overlay::None, computed::Overlay::Auto));

    // auto everywhere between the ends.
    CHECK(css::Blend(computed::Overlay::Auto, computed::Overlay::None, BlendingContext {0.9, true})
          == computed::Overlay::Auto);
    CHECK(css::Blend(computed::Overlay::None, computed::Overlay::Auto, BlendingContext {0.1, true})
          == computed::Overlay::Auto);
    CHECK(css::Blend(computed::Overlay::Auto, computed::Overlay::None, BlendingContext {1, true})
          == computed::Overlay::None);
    CHECK(css::Blend(computed::Overlay::None, computed::Overlay::None, BlendingContext {0.5, true})
          == computed::Overlay::None);
  }
}
