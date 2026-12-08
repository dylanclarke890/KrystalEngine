#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::style::tests
{
  using namespace css::literals;

  TEST_CASE("ComputedStyle: generated initial values", "[Style][ComputedStyle]")
  {
    SECTION("Enumerations")
    {
      STATIC_CHECK(ComputedStyle::InitialDisplay() == css::computed::Display::Inline);
      // Keywords whose enumerator is spelled differently from the keyword.
      STATIC_CHECK(ComputedStyle::InitialDirection() == text::TextDirection::LTR);
      STATIC_CHECK(ComputedStyle::InitialFillRule() == WindRule::NonZero);
      STATIC_CHECK(ComputedStyle::InitialFlexWrap() == css::computed::FlexWrap::NoWrap);
    }

    SECTION("Values")
    {
      CHECK(ComputedStyle::InitialColor() == Colour {Colour::black});
      CHECK(ComputedStyle::InitialOpacity() == css::computed::Opacity {1});
      CHECK(ComputedStyle::InitialWidth() == css::computed::PreferredSize {css::keywords::Auto {}});
      CHECK(ComputedStyle::InitialBorderTopWidth()
            == css::computed::LineWidth {css::computed::LineWidth::Length {3.0f}});
      CHECK(ComputedStyle::InitialBorderSpacing() == css::computed::BorderSpacing {0_css_px});
      CHECK(ComputedStyle::InitialBorderImageSource().IsNone());
    }

    SECTION("Name scopes")
    {
      CHECK(ComputedStyle::InitialAnchorScope() == css::computed::NameScope {css::keywords::None {}});
      CHECK(ComputedStyle::InitialTimelineScope().Type == css::computed::NameScope::Type::None);
    }
  }
}
