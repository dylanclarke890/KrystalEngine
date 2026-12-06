#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BoxShadowProperty.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using TypedBoxShadowProperty = TypedValue<css::specified::BoxShadowProperty>;

    using TypedBoxShadowL = css::specified::Length<AllUnzoomed>;
    using TypedBoxShadowNL = css::specified::Length<NonNegativeUnzoomed>;

    KRYS_NODISCARD css::specified::BoxShadow TypedBoxShadowShadow(TypedBoxShadowL x,
                                                                  TypedBoxShadowL y) noexcept
    {
      return css::specified::BoxShadow {.Location = {x, y}};
    }

    KRYS_NODISCARD css::specified::BoxShadow TypedBoxShadowFullBoxShadow() noexcept
    {
      return css::specified::BoxShadow {.Color =
                                          css::specified::Color {css::specified::KeywordColor {ValueId::Red}},
                                        .Location = {TypedBoxShadowL {1_css_px}, TypedBoxShadowL {2_css_px}},
                                        .Blur = TypedBoxShadowNL {3_css_px},
                                        .Spread = TypedBoxShadowL {4_css_px},
                                        .Inset = keywords::Inset {}};
    }
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<BoxShadowProperty>::Create", "[CSS][Values][TypedValue]")
  {
    css::specified::BoxShadowProperty shadow {
      css::specified::BoxShadowProperty::List {TypedBoxShadowFullBoxShadow()}};
    auto value = TypedBoxShadowProperty::Create(shadow);
    CHECK(Is<TypedBoxShadowProperty>(*value));
    CHECK(value->Get() == shadow);
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<BoxShadowProperty> serialisation", "[CSS][Values][TypedValue]")
  {
    CHECK(CssText(*TypedBoxShadowProperty::Create(css::specified::BoxShadowProperty {keywords::None {}}))
          == "none");
    CHECK(CssText(*TypedBoxShadowProperty::Create(
            css::specified::BoxShadowProperty {css::specified::BoxShadowProperty::List {
              TypedBoxShadowShadow(TypedBoxShadowL {1_css_px}, TypedBoxShadowL {2_css_px}),
              TypedBoxShadowFullBoxShadow()}}))
          == "1px 2px, red 1px 2px 3px 4px inset");
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<BoxShadowProperty> equality", "[CSS][Values][TypedValue]")
  {
    auto a = TypedBoxShadowProperty::Create(css::specified::BoxShadowProperty {
      css::specified::BoxShadowProperty::List {TypedBoxShadowFullBoxShadow()}});
    CHECK(*a
          == *TypedBoxShadowProperty::Create(css::specified::BoxShadowProperty {
            css::specified::BoxShadowProperty::List {TypedBoxShadowFullBoxShadow()}}));
    CHECK_FALSE(*a
                == *TypedBoxShadowProperty::Create(
                  css::specified::BoxShadowProperty {css::specified::BoxShadowProperty::List {
                    TypedBoxShadowShadow(TypedBoxShadowL {1_css_px}, TypedBoxShadowL {2_css_px})}}));
    CHECK_FALSE(*a == *TypedBoxShadowProperty::Create(css::specified::BoxShadowProperty {keywords::None {}}));
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<BoxShadowProperty> has no children", "[CSS][Values][TypedValue]")
  {
    CHECK(Children(*TypedBoxShadowProperty::Create(css::specified::BoxShadowProperty {
                     css::specified::BoxShadowProperty::List {TypedBoxShadowFullBoxShadow()}}))
            .empty());
  }
}
