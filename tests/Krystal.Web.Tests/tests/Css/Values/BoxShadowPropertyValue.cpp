#include "Krystal.Web/Css/Values/BoxShadowPropertyValue.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BoxShadowProperty.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using L = css::specified::Length<AllUnzoomed>;
    using NL = css::specified::Length<NonNegativeUnzoomed>;

    KRYS_NODISCARD css::specified::BoxShadow Shadow(L x, L y) noexcept
    {
      return css::specified::BoxShadow {.Location = {x, y}};
    }

    KRYS_NODISCARD css::specified::BoxShadow FullBoxShadow() noexcept
    {
      return css::specified::BoxShadow {.Color =
                                          css::specified::Color {css::specified::KeywordColor {ValueId::Red}},
                                        .Location = {L {1_css_px}, L {2_css_px}},
                                        .Blur = NL {3_css_px},
                                        .Spread = L {4_css_px},
                                        .Inset = keywords::Inset {}};
    }
  }

  TEST_CASE_METHOD(ValueFixture, "BoxShadowPropertyValue::Create", "[CSS][Values][BoxShadowPropertyValue]")
  {
    css::specified::BoxShadowProperty shadow {css::specified::BoxShadowProperty::List {FullBoxShadow()}};
    auto value = BoxShadowPropertyValue::Create(shadow);
    CHECK(Is<BoxShadowPropertyValue>(*value));
    CHECK(value->Shadow() == shadow);
  }

  TEST_CASE_METHOD(ValueFixture, "BoxShadowPropertyValue serialisation",
                   "[CSS][Values][BoxShadowPropertyValue]")
  {
    CHECK(CssText(*BoxShadowPropertyValue::Create(css::specified::BoxShadowProperty {keywords::None {}}))
          == "none");
    CHECK(CssText(*BoxShadowPropertyValue::Create(css::specified::BoxShadowProperty {
            css::specified::BoxShadowProperty::List {Shadow(L {1_css_px}, L {2_css_px}), FullBoxShadow()}}))
          == "1px 2px, red 1px 2px 3px 4px inset");
  }

  TEST_CASE_METHOD(ValueFixture, "BoxShadowPropertyValue equality", "[CSS][Values][BoxShadowPropertyValue]")
  {
    auto a = BoxShadowPropertyValue::Create(
      css::specified::BoxShadowProperty {css::specified::BoxShadowProperty::List {FullBoxShadow()}});
    CHECK(*a
          == *BoxShadowPropertyValue::Create(
            css::specified::BoxShadowProperty {css::specified::BoxShadowProperty::List {FullBoxShadow()}}));
    CHECK_FALSE(*a
                == *BoxShadowPropertyValue::Create(css::specified::BoxShadowProperty {
                  css::specified::BoxShadowProperty::List {Shadow(L {1_css_px}, L {2_css_px})}}));
    CHECK_FALSE(*a == *BoxShadowPropertyValue::Create(css::specified::BoxShadowProperty {keywords::None {}}));
  }

  TEST_CASE_METHOD(ValueFixture, "BoxShadowPropertyValue has no children",
                   "[CSS][Values][BoxShadowPropertyValue]")
  {
    CHECK(Children(*BoxShadowPropertyValue::Create(css::specified::BoxShadowProperty {
                     css::specified::BoxShadowProperty::List {FullBoxShadow()}}))
            .empty());
  }
}
