#include "Krystal.Web/Css/Modules/Variables/Specified/CustomProperty.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web.Tests/Css/VariableTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    /// @brief The custom property `--x` with @p value.
    KRYS_NODISCARD specified::CustomProperty
      SpecifiedCustomProperty(decltype(specified::CustomProperty::Value) value) noexcept
    {
      return {.Name = CSSOMStringAtom {u8"--x"}, .Value = krys::move(value)};
    }
  }

  TEST_CASE("CustomProperty(Kinds)", "[CSS][Variables][CustomProperty]")
  {
    auto empty = specified::CustomProperty::CreateEmpty(CSSOMStringAtom {u8"--x"});
    CHECK(empty.Name == u8"--x");
    REQUIRE(std::holds_alternative<Ref<VariableData>>(empty.Value));
    CHECK(std::get<Ref<VariableData>>(empty.Value)->Tokens().empty());
    CHECK_FALSE(empty.IsVariableReference());
    CHECK_FALSE(empty.TryGlobalKeyword());

    auto reference = SpecifiedCustomProperty(MakeVariableReference(u8"var(--y)"));
    CHECK(reference.IsVariableReference());
    CHECK_FALSE(reference.TryGlobalKeyword());

    auto keyword = SpecifiedCustomProperty(GlobalKeyword::Inherit);
    CHECK_FALSE(keyword.IsVariableReference());
    CHECK(keyword.TryGlobalKeyword() == GlobalKeyword::Inherit);
  }

  TEST_CASE("CustomProperty(Serialise)", "[CSS][Variables][CustomProperty]")
  {
    // Only the value is serialised, not the name.
    CHECK(SerialiseForTest(SpecifiedCustomProperty(MakeVariableData(u8""))).empty());
    CHECK(SerialiseForTest(SpecifiedCustomProperty(MakeVariableData(u8"1px solid"))) == u8"1px solid");
    CHECK(SerialiseForTest(SpecifiedCustomProperty(MakeVariableReference(u8"var(--y, red)")))
          == u8"var(--y, red)");
    CHECK(SerialiseForTest(SpecifiedCustomProperty(GlobalKeyword::Initial)) == u8"initial");
    CHECK(SerialiseForTest(SpecifiedCustomProperty(GlobalKeyword::RevertLayer)) == u8"revert-layer");
  }

  TEST_CASE("CustomProperty(IsCurrentColor)", "[CSS][Variables][CustomProperty]")
  {
    CHECK(SpecifiedCustomProperty(MakeVariableData(u8"currentcolor")).IsCurrentColor());
    CHECK(SpecifiedCustomProperty(MakeVariableData(u8"currentcolor ")).IsCurrentColor());
    CHECK_FALSE(SpecifiedCustomProperty(MakeVariableData(u8"red")).IsCurrentColor());
    CHECK_FALSE(SpecifiedCustomProperty(MakeVariableData(u8"currentcolor red")).IsCurrentColor());
    CHECK_FALSE(SpecifiedCustomProperty(MakeVariableData(u8"")).IsCurrentColor());
    CHECK_FALSE(SpecifiedCustomProperty(GlobalKeyword::Inherit).IsCurrentColor());
    CHECK_FALSE(SpecifiedCustomProperty(MakeVariableReference(u8"var(--y)")).IsCurrentColor());
  }

  TEST_CASE("CustomProperty(Equality)", "[CSS][Variables][CustomProperty]")
  {
    auto data = SpecifiedCustomProperty(MakeVariableData(u8"1px"));
    CHECK(data == SpecifiedCustomProperty(MakeVariableData(u8"1px")));
    CHECK_FALSE(data == SpecifiedCustomProperty(MakeVariableData(u8"2px")));
    auto otherName = data;
    otherName.Name = u8"--other";
    CHECK_FALSE(data == otherName);

    auto reference = SpecifiedCustomProperty(MakeVariableReference(u8"var(--y)"));
    CHECK(reference == SpecifiedCustomProperty(MakeVariableReference(u8"var(--y)")));
    CHECK_FALSE(reference == SpecifiedCustomProperty(MakeVariableReference(u8"var(--z)")));
    // The same tokens as data are another value.
    CHECK_FALSE(reference == SpecifiedCustomProperty(MakeVariableData(u8"var(--y)")));

    auto keyword = SpecifiedCustomProperty(GlobalKeyword::Unset);
    CHECK(keyword == SpecifiedCustomProperty(GlobalKeyword::Unset));
    CHECK_FALSE(keyword == SpecifiedCustomProperty(GlobalKeyword::Initial));
  }

  TEST_CASE("CustomProperty(Declaration)", "[CSS][Variables][CustomProperty]")
  {
    Property property(PropertyId::Custom, SpecifiedCustomProperty(MakeVariableData(u8"1px solid")));
    CHECK(property.CssName() == u8"--x");
    CHECK(CssText(property) == "1px solid");
    auto copy = property;
    CHECK(copy == property);
    CHECK_FALSE(copy == Property(PropertyId::Custom, SpecifiedCustomProperty(GlobalKeyword::Initial)));
  }
}
