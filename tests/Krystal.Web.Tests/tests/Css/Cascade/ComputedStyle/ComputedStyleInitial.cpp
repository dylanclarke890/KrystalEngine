#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::tests
{
  using namespace css::literals;

  TEST_CASE("ComputedStyle: generated initial values", "[Style][ComputedStyle]")
  {
    SECTION("Enumerations")
    {
      STATIC_CHECK(css::computed::InitialDisplay() == css::computed::Display::Inline);
      // Keywords whose enumerator is spelled differently from the keyword.
      STATIC_CHECK(css::computed::InitialDirection() == text::TextDirection::LTR);
      STATIC_CHECK(css::computed::InitialFillRule() == WindRule::NonZero);
      STATIC_CHECK(css::computed::InitialFlexWrap() == css::computed::FlexWrap::NoWrap);
    }

    SECTION("Values")
    {
      CHECK(css::computed::InitialColor() == Colour {Colour::black});
      CHECK(css::computed::InitialOpacity() == css::computed::Opacity {1});
      CHECK(css::computed::InitialWidth() == css::computed::PreferredSize {css::keywords::Auto {}});
      CHECK(css::computed::InitialBorderTopWidth()
            == css::computed::LineWidth {css::computed::LineWidth::Length {3.0f}});
      CHECK(css::computed::InitialBorderSpacing() == css::computed::BorderSpacing {0_css_px});
      CHECK(css::computed::InitialBorderImageSource().IsNone());
    }

    SECTION("Name scopes")
    {
      CHECK(css::computed::InitialAnchorScope() == css::computed::NameScope {css::keywords::None {}});
      CHECK(css::computed::InitialTimelineScope().Type == css::computed::NameScope::Type::None);
    }
  }
}
