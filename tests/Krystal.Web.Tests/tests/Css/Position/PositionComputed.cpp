#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Position/Computed/Inset.hpp"
#include "Krystal.Web/Css/Position/Computed/Overlay.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentageConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::style::tests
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
    CHECK_FALSE(css::CanBlend(Overlay::None, Overlay::Auto));

    // auto everywhere between the ends.
    CHECK(css::Blend(Overlay::Auto, Overlay::None, BlendingContext {0.9, true}) == Overlay::Auto);
    CHECK(css::Blend(Overlay::None, Overlay::Auto, BlendingContext {0.1, true}) == Overlay::Auto);
    CHECK(css::Blend(Overlay::Auto, Overlay::None, BlendingContext {1, true}) == Overlay::None);
    CHECK(css::Blend(Overlay::None, Overlay::None, BlendingContext {0.5, true}) == Overlay::None);
  }
}
