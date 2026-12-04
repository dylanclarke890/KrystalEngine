#include "Krystal.Web/Css/Values/FontFeatureValue.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"

namespace krys::web::css::tests
{
  TEST_CASE_METHOD(ValueFixture, "FontFeatureValue::Create", "[CSS][Values][FontFeatureValue]")
  {
    auto value = FontFeatureValue::Create(text::ToFontTag("liga"), PrimitiveValue::CreateInteger(0.0));
    CHECK(Is<FontFeatureValue>(*value));
    CHECK(value->Tag() == text::FontTag {'l', 'i', 'g', 'a'});
    CHECK(CssText(value->GetValue()) == "0");
  }

  TEST_CASE_METHOD(ValueFixture, "FontFeatureValue serialisation", "[CSS][Values][FontFeatureValue]")
  {
    SECTION("A value of 1 is implied, so it's omitted")
    {
      CHECK(CssText(*FontFeatureValue::Create(text::ToFontTag("liga"), PrimitiveValue::CreateInteger(1.0)))
            == "\"liga\"");
    }

    SECTION("Other values are written")
    {
      CHECK(CssText(*FontFeatureValue::Create(text::ToFontTag("liga"), PrimitiveValue::CreateInteger(0.0)))
            == "\"liga\" 0");
      CHECK(CssText(*FontFeatureValue::Create(text::ToFontTag("swsh"), PrimitiveValue::CreateInteger(2.0)))
            == "\"swsh\" 2");
    }
  }

  TEST_CASE_METHOD(ValueFixture, "FontFeatureValue equality", "[CSS][Values][FontFeatureValue]")
  {
    auto a = FontFeatureValue::Create(text::ToFontTag("liga"), PrimitiveValue::CreateInteger(0.0));
    auto b = FontFeatureValue::Create(text::ToFontTag("liga"), PrimitiveValue::CreateInteger(0.0));
    auto otherTag = FontFeatureValue::Create(text::ToFontTag("kern"), PrimitiveValue::CreateInteger(0.0));
    auto otherValue = FontFeatureValue::Create(text::ToFontTag("liga"), PrimitiveValue::CreateInteger(1.0));

    CHECK(*a == *b);
    CHECK_FALSE(*a == *otherTag);
    CHECK_FALSE(*a == *otherValue);
  }

  TEST_CASE_METHOD(ValueFixture, "FontFeatureValue visits its value", "[CSS][Values][FontFeatureValue]")
  {
    auto value = FontFeatureValue::Create(text::ToFontTag("liga"), PrimitiveValue::CreateInteger(0.0));
    auto children = Children(*value);
    REQUIRE(children.size() == 1uz);
    CHECK(children[0uz] == &value->GetValue());
  }
}
