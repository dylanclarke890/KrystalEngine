#include "Krystal.Web/Css/Values/BorderImageWidthValue.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"

namespace krys::web::css::tests
{
  TEST_CASE_METHOD(ValueFixture, "BorderImageWidthValue::Create", "[CSS][Values][BorderImageWidthValue]")
  {
    auto value = BorderImageWidthValue::Create(SideValues {Px(1.0), Px(2.0), Px(3.0), Px(4.0)});
    CHECK(Is<BorderImageWidthValue>(*value));
    CHECK(CssText(*value->Widths().Top) == "1px");
    CHECK(CssText(*value->Widths().Left) == "4px");
  }

  TEST_CASE_METHOD(ValueFixture, "BorderImageWidthValue serialisation",
                   "[CSS][Values][BorderImageWidthValue]")
  {
    CHECK(CssText(*BorderImageWidthValue::Create(SideValues::Uniform(Px(1.0)))) == "1px");
    CHECK(CssText(*BorderImageWidthValue::Create(SideValues {Px(1.0), Px(2.0), Px(1.0), Px(2.0)}))
          == "1px 2px");
    CHECK(CssText(*BorderImageWidthValue::Create(
            SideValues {PrimitiveValue::Create(ValueId::Auto), Px(2.0), Px(3.0), Px(4.0)}))
          == "auto 2px 3px 4px");
  }

  TEST_CASE_METHOD(ValueFixture, "BorderImageWidthValue equality", "[CSS][Values][BorderImageWidthValue]")
  {
    auto a = BorderImageWidthValue::Create(SideValues::Uniform(Px(1.0)));
    CHECK(*a == *BorderImageWidthValue::Create(SideValues::Uniform(Px(1.0))));
    CHECK_FALSE(*a == *BorderImageWidthValue::Create(SideValues::Uniform(Px(2.0))));
  }
}
