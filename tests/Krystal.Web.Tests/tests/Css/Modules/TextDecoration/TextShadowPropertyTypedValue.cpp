#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextShadowProperty.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using TypedTextShadowProperty = TypedValue<css::specified::TextShadowProperty>;

    using TypedTextShadowL = css::specified::Length<AllUnzoomed>;
    using TypedTextShadowNL = css::specified::Length<NonNegativeUnzoomed>;

    KRYS_NODISCARD css::specified::TextShadow TypedTextShadowFullTextShadow() noexcept
    {
      return css::specified::TextShadow {
        .Color = css::specified::Color {css::specified::KeywordColor {ValueId::Blue}},
        .Location = {TypedTextShadowL {1_css_px}, TypedTextShadowL {-2_css_px}},
        .Blur = TypedTextShadowNL {3_css_px}};
    }
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<TextShadowProperty>::Create", "[CSS][Values][TypedValue]")
  {
    css::specified::TextShadowProperty shadow {
      css::specified::TextShadowProperty::List {TypedTextShadowFullTextShadow()}};
    auto value = TypedTextShadowProperty::Create(shadow);
    CHECK(Is<TypedTextShadowProperty>(*value));
    CHECK(value->Get() == shadow);
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<TextShadowProperty> serialisation", "[CSS][Values][TypedValue]")
  {
    CHECK(CssText(*TypedTextShadowProperty::Create(css::specified::TextShadowProperty {keywords::None {}}))
          == "none");
    CHECK(CssText(*TypedTextShadowProperty::Create(
            css::specified::TextShadowProperty {css::specified::TextShadowProperty::List {
              TypedTextShadowFullTextShadow(),
              css::specified::TextShadow {
                .Location = {TypedTextShadowL {0_css_px}, TypedTextShadowL {0_css_px}}}}}))
          == "blue 1px -2px 3px, 0px 0px");
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<TextShadowProperty> equality", "[CSS][Values][TypedValue]")
  {
    auto a = TypedTextShadowProperty::Create(css::specified::TextShadowProperty {
      css::specified::TextShadowProperty::List {TypedTextShadowFullTextShadow()}});
    CHECK(*a
          == *TypedTextShadowProperty::Create(css::specified::TextShadowProperty {
            css::specified::TextShadowProperty::List {TypedTextShadowFullTextShadow()}}));

    auto noBlur = TypedTextShadowFullTextShadow();
    noBlur.Blur = {};
    CHECK_FALSE(*a
                == *TypedTextShadowProperty::Create(
                  css::specified::TextShadowProperty {css::specified::TextShadowProperty::List {noBlur}}));
    CHECK_FALSE(*a
                == *TypedTextShadowProperty::Create(css::specified::TextShadowProperty {keywords::None {}}));
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<TextShadowProperty> has no children",
                   "[CSS][Values][TypedValue]")
  {
    CHECK(Children(*TypedTextShadowProperty::Create(css::specified::TextShadowProperty {
                     css::specified::TextShadowProperty::List {TypedTextShadowFullTextShadow()}}))
            .empty());
  }
}
