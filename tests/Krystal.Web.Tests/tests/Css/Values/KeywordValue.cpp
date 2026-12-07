#include "Krystal.Web/Css/Values/KeywordValue.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("KeywordValue", "[CSS][Values][KeywordValue]")
  {
    SECTION("There's one value for each keyword")
    {
      for (auto keyword : {ValueId::Initial, ValueId::Inherit, ValueId::Unset, ValueId::Revert,
                           ValueId::RevertLayer, ValueId::Caption, ValueId::Icon, ValueId::Menu,
                           ValueId::MessageBox, ValueId::SmallCaption, ValueId::StatusBar})
      {
        auto value = KeywordValue::Create(keyword);
        CHECK(value->ValueId() == keyword);
        CHECK(value->IsValueId());
        CHECK(value->IsStatic());
        CHECK_FALSE(value->IsImplicitInitialValue());
        CHECK(value.get() == KeywordValue::Create(keyword).get());
        CHECK(CssText(*value) == ToNarrow(ToString(keyword)));
      }
    }

    SECTION("The implicit initial value equals `initial`")
    {
      auto implicit = KeywordValue::ImplicitInitialValue();
      CHECK(implicit->IsImplicitInitialValue());
      CHECK(*implicit == *KeywordValue::Create(ValueId::Initial));
      CHECK(CssText(*implicit) == "initial");
    }

    SECTION("Equality and hashing")
    {
      auto inherit = KeywordValue::Create(ValueId::Inherit);
      auto unset = KeywordValue::Create(ValueId::Unset);
      CHECK_FALSE(*inherit == *unset);
      size_t inheritSeed = 0uz;
      size_t unsetSeed = 0uz;
      CHECK(inherit->AddHash(inheritSeed));
      CHECK(unset->AddHash(unsetSeed));
      CHECK(inheritSeed != unsetSeed);
    }
  }
}
