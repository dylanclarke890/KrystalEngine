#include "Krystal.Web/Css/Values/TextShadowPropertyValue.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextShadowProperty.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using L = css::specified::Length<AllUnzoomed>;
    using NL = css::specified::Length<NonNegativeUnzoomed>;

    KRYS_NODISCARD css::specified::TextShadow FullTextShadow() noexcept
    {
      return css::specified::TextShadow {
        .Color = css::specified::Color {css::specified::KeywordColor {ValueId::Blue}},
        .Location = {L {1_css_px}, L {-2_css_px}},
        .Blur = NL {3_css_px}};
    }
  }

  TEST_CASE_METHOD(ValueFixture, "TextShadowPropertyValue::Create", "[CSS][Values][TextShadowPropertyValue]")
  {
    css::specified::TextShadowProperty shadow {css::specified::TextShadowProperty::List {FullTextShadow()}};
    auto value = TextShadowPropertyValue::Create(shadow);
    CHECK(Is<TextShadowPropertyValue>(*value));
    CHECK(value->Shadow() == shadow);
  }

  TEST_CASE_METHOD(ValueFixture, "TextShadowPropertyValue serialisation",
                   "[CSS][Values][TextShadowPropertyValue]")
  {
    CHECK(CssText(*TextShadowPropertyValue::Create(css::specified::TextShadowProperty {keywords::None {}}))
          == "none");
    CHECK(CssText(*TextShadowPropertyValue::Create(
            css::specified::TextShadowProperty {css::specified::TextShadowProperty::List {
              FullTextShadow(), css::specified::TextShadow {.Location = {L {0_css_px}, L {0_css_px}}}}}))
          == "blue 1px -2px 3px, 0px 0px");
  }

  TEST_CASE_METHOD(ValueFixture, "TextShadowPropertyValue equality", "[CSS][Values][TextShadowPropertyValue]")
  {
    auto a = TextShadowPropertyValue::Create(
      css::specified::TextShadowProperty {css::specified::TextShadowProperty::List {FullTextShadow()}});
    CHECK(*a
          == *TextShadowPropertyValue::Create(css::specified::TextShadowProperty {
            css::specified::TextShadowProperty::List {FullTextShadow()}}));

    auto noBlur = FullTextShadow();
    noBlur.Blur = {};
    CHECK_FALSE(*a
                == *TextShadowPropertyValue::Create(
                  css::specified::TextShadowProperty {css::specified::TextShadowProperty::List {noBlur}}));
    CHECK_FALSE(*a
                == *TextShadowPropertyValue::Create(css::specified::TextShadowProperty {keywords::None {}}));
  }

  TEST_CASE_METHOD(ValueFixture, "TextShadowPropertyValue has no children",
                   "[CSS][Values][TextShadowPropertyValue]")
  {
    CHECK(Children(*TextShadowPropertyValue::Create(css::specified::TextShadowProperty {
                     css::specified::TextShadowProperty::List {FullTextShadow()}}))
            .empty());
  }
}
