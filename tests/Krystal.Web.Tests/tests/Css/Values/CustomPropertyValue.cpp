#include "Krystal.Web/Css/Values/CustomPropertyValue.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web.Tests/Css/VariableTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    const CSSOMStringAtom &Name()
    {
      static const CSSOMStringAtom name {u8"--x"};
      return name;
    }
  }

  TEST_CASE_METHOD(ValueFixture, "CustomPropertyValue::Create", "[CSS][Values][CustomPropertyValue]")
  {
    SECTION("CreateEmpty")
    {
      auto value = CustomPropertyValue::CreateEmpty(Name());
      CHECK(Is<CustomPropertyValue>(*value));
      CHECK(value->Name() == Name());
      CHECK(value->IsVariableData());
      CHECK_FALSE(value->IsVariableReference());
      CHECK_FALSE(value->IsGlobalKeyword());
      CHECK_FALSE(value->TryGlobalKeyword());
      CHECK(value->AsVariableData()->Tokens().empty());
    }

    SECTION("CreateUnresolved")
    {
      auto reference = MakeVariableReference(u8"var(--y)");
      auto *referencePointer = reference.get();
      auto value = CustomPropertyValue::CreateUnresolved(Name(), krys::move(reference));
      CHECK(value->IsVariableReference());
      CHECK_FALSE(value->IsVariableData());
      CHECK_FALSE(value->IsGlobalKeyword());
      CHECK_FALSE(value->TryGlobalKeyword());
      // The reference's own data, not a copy.
      CHECK(value->AsVariableData().get() == &referencePointer->Data());
    }

    SECTION("CreateSyntaxAll")
    {
      auto data = MakeVariableData(u8"1px solid");
      auto *dataPointer = data.get();
      auto value = CustomPropertyValue::CreateSyntaxAll(Name(), krys::move(data));
      CHECK(value->IsVariableData());
      CHECK_FALSE(value->IsVariableReference());
      CHECK(value->AsVariableData().get() == dataPointer);
    }

    SECTION("CreateWithGlobalKeyword")
    {
      auto value = CustomPropertyValue::CreateWithGlobalKeyword(Name(), GlobalKeyword::Inherit);
      CHECK(value->IsGlobalKeyword());
      CHECK_FALSE(value->IsVariableData());
      CHECK_FALSE(value->IsVariableReference());
      REQUIRE(value->TryGlobalKeyword());
      CHECK(*value->TryGlobalKeyword() == GlobalKeyword::Inherit);
      CHECK(value->AsVariableData()->Tokens().empty());
    }
  }

  TEST_CASE_METHOD(ValueFixture, "CustomPropertyValue serialisation", "[CSS][Values][CustomPropertyValue]")
  {
    // Only the value is serialised, not the name.
    CHECK(CssText(*CustomPropertyValue::CreateEmpty(Name())).empty());
    CHECK(CssText(*CustomPropertyValue::CreateSyntaxAll(Name(), MakeVariableData(u8"1px solid")))
          == "1px solid");
    CHECK(CssText(*CustomPropertyValue::CreateUnresolved(Name(), MakeVariableReference(u8"var(--y, red)")))
          == "var(--y, red)");

    CHECK(CssText(*CustomPropertyValue::CreateWithGlobalKeyword(Name(), GlobalKeyword::Initial))
          == "initial");
    CHECK(CssText(*CustomPropertyValue::CreateWithGlobalKeyword(Name(), GlobalKeyword::Inherit))
          == "inherit");
    CHECK(CssText(*CustomPropertyValue::CreateWithGlobalKeyword(Name(), GlobalKeyword::Unset)) == "unset");
    CHECK(CssText(*CustomPropertyValue::CreateWithGlobalKeyword(Name(), GlobalKeyword::Revert)) == "revert");
    CHECK(CssText(*CustomPropertyValue::CreateWithGlobalKeyword(Name(), GlobalKeyword::RevertLayer))
          == "revert-layer");
  }

  TEST_CASE_METHOD(ValueFixture, "CustomPropertyValue::IsCurrentColor", "[CSS][Values][CustomPropertyValue]")
  {
    CHECK(CustomPropertyValue::CreateSyntaxAll(Name(), MakeVariableData(u8"currentcolor"))->IsCurrentColor());
    CHECK(
      CustomPropertyValue::CreateSyntaxAll(Name(), MakeVariableData(u8"currentcolor "))->IsCurrentColor());
    CHECK_FALSE(CustomPropertyValue::CreateSyntaxAll(Name(), MakeVariableData(u8"red"))->IsCurrentColor());
    CHECK_FALSE(
      CustomPropertyValue::CreateSyntaxAll(Name(), MakeVariableData(u8"currentcolor red"))->IsCurrentColor());
    CHECK_FALSE(CustomPropertyValue::CreateEmpty(Name())->IsCurrentColor());
    CHECK_FALSE(
      CustomPropertyValue::CreateWithGlobalKeyword(Name(), GlobalKeyword::Inherit)->IsCurrentColor());
    CHECK_FALSE(
      CustomPropertyValue::CreateUnresolved(Name(), MakeVariableReference(u8"var(--y)"))->IsCurrentColor());
  }

  TEST_CASE_METHOD(ValueFixture, "CustomPropertyValue equality and hashing",
                   "[CSS][Values][CustomPropertyValue]")
  {
    SECTION("Data")
    {
      auto a = CustomPropertyValue::CreateSyntaxAll(Name(), MakeVariableData(u8"1px"));
      CHECK(*a == *CustomPropertyValue::CreateSyntaxAll(Name(), MakeVariableData(u8"1px")));
      CHECK_FALSE(*a == *CustomPropertyValue::CreateSyntaxAll(Name(), MakeVariableData(u8"2px")));
      CHECK_FALSE(*a == *CustomPropertyValue::CreateSyntaxAll(u8"--other", MakeVariableData(u8"1px")));
      CHECK(*CustomPropertyValue::CreateEmpty(Name()) == *CustomPropertyValue::CreateEmpty(Name()));
    }

    SECTION("References")
    {
      auto a = CustomPropertyValue::CreateUnresolved(Name(), MakeVariableReference(u8"var(--y)"));
      CHECK(*a == *CustomPropertyValue::CreateUnresolved(Name(), MakeVariableReference(u8"var(--y)")));
      CHECK_FALSE(*a == *CustomPropertyValue::CreateUnresolved(Name(), MakeVariableReference(u8"var(--z)")));
    }

    SECTION("Keywords")
    {
      auto a = CustomPropertyValue::CreateWithGlobalKeyword(Name(), GlobalKeyword::Unset);
      CHECK(*a == *CustomPropertyValue::CreateWithGlobalKeyword(Name(), GlobalKeyword::Unset));
      CHECK_FALSE(*a == *CustomPropertyValue::CreateWithGlobalKeyword(Name(), GlobalKeyword::Initial));
    }

    SECTION("Different kinds are never equal")
    {
      // Same tokens, but data vs a reference.
      auto data = CustomPropertyValue::CreateSyntaxAll(Name(), MakeVariableData(u8"var(--y)"));
      auto reference = CustomPropertyValue::CreateUnresolved(Name(), MakeVariableReference(u8"var(--y)"));
      CHECK_FALSE(*data == *reference);
      CHECK_FALSE(*CustomPropertyValue::CreateEmpty(Name())
                  == *CustomPropertyValue::CreateWithGlobalKeyword(Name(), GlobalKeyword::Initial));
    }

    // `CustomPropertyValue` has no hash of its own.
    size_t seed = 0uz;
    CHECK_FALSE(CustomPropertyValue::CreateEmpty(Name())->AddHash(seed));
  }

  TEST_CASE_METHOD(ValueFixture, "CustomPropertyValue visitation", "[CSS][Values][CustomPropertyValue]")
  {
    // Only a variable reference is a child value.
    auto reference = MakeVariableReference(u8"var(--y)");
    auto *referencePointer = reference.get();
    auto unresolved = CustomPropertyValue::CreateUnresolved(Name(), krys::move(reference));
    auto children = Children(*unresolved);
    REQUIRE(children.size() == 1uz);
    CHECK(children[0uz] == referencePointer);

    CHECK(Children(*CustomPropertyValue::CreateSyntaxAll(Name(), MakeVariableData(u8"1px"))).empty());
    CHECK(Children(*CustomPropertyValue::CreateWithGlobalKeyword(Name(), GlobalKeyword::Inherit)).empty());
  }
}
