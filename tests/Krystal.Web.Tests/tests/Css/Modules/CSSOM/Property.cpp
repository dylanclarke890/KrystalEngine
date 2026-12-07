#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/ParsedPropertyList.hpp"
#include "Krystal.Web/Css/Values/KeywordValue.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("Property", "[CSS][Properties][Property]")
  {
    SECTION("Defaults")
    {
      Property property(PropertyId::Color, KeywordValue::Create(ValueId::Inherit));
      CHECK(property.Id() == PropertyId::Color);
      CHECK(property.Important() == IsImportant::No);
      CHECK(property.Implicit() == IsImplicit::No);
      CHECK(property.SetFromShorthand() == IsSetFromShorthand::No);
      CHECK(property.Metadata().ShorthandIndex == 0u);
      CHECK(property.ShorthandId() == PropertyId::Invalid);
      CHECK(CssText(property.Value()) == "inherit");
    }

    SECTION("Flags")
    {
      Property property(PropertyId::Color, KeywordValue::Create(ValueId::Inherit), IsImportant::Yes,
                        IsImplicit::Yes);
      CHECK(property.Important() == IsImportant::Yes);
      CHECK(property.Implicit() == IsImplicit::Yes);
      CHECK(property.SetFromShorthand() == IsSetFromShorthand::No);
    }

    SECTION("ShorthandId")
    {
      // margin-top's shorthands are `all` and `margin`.
      Property fromMargin(PropertyId::MarginTop, KeywordValue::Create(ValueId::Inherit), IsImportant::No,
                          IsImplicit::No, IsSetFromShorthand::Yes, 1u);
      CHECK(fromMargin.SetFromShorthand() == IsSetFromShorthand::Yes);
      CHECK(fromMargin.Metadata().ShorthandIndex == 1u);
      CHECK(fromMargin.ShorthandId() == PropertyId::Margin);

      Property fromAll(PropertyId::MarginTop, KeywordValue::Create(ValueId::Inherit), IsImportant::No,
                       IsImplicit::No, IsSetFromShorthand::Yes, 0u);
      CHECK(fromAll.ShorthandId() == PropertyId::All);
    }

    SECTION("Metadata constructor")
    {
      Property original(PropertyId::MarginTop, KeywordValue::Create(ValueId::Inherit), IsImportant::Yes,
                        IsImplicit::No, IsSetFromShorthand::Yes, 1u);
      Property copy(original.Metadata(), KeywordValue::Create(ValueId::Inherit));
      CHECK(copy.Metadata() == original.Metadata());
      CHECK(copy == original);
    }

    SECTION("Equality")
    {
      Property a(PropertyId::Color, KeywordValue::Create(ValueId::Inherit));
      CHECK(a == Property(PropertyId::Color, KeywordValue::Create(ValueId::Inherit)));
      CHECK_FALSE(a == Property(PropertyId::Color, KeywordValue::Create(ValueId::Unset)));
      CHECK_FALSE(a == Property(PropertyId::BackgroundColor, KeywordValue::Create(ValueId::Inherit)));
      CHECK_FALSE(a == Property(PropertyId::Color, KeywordValue::Create(ValueId::Inherit), IsImportant::Yes));
      CHECK_FALSE(a
                  == Property(PropertyId::Color, KeywordValue::Create(ValueId::Inherit), IsImportant::No,
                              IsImplicit::Yes));
    }

    SECTION("ParsedPropertyList")
    {
      ParsedPropertyList list;
      list.emplace_back(PropertyId::Color, KeywordValue::Create(ValueId::Inherit));
      REQUIRE(list.size() == 1uz);
      CHECK(list[0].Id() == PropertyId::Color);
    }
  }
}
