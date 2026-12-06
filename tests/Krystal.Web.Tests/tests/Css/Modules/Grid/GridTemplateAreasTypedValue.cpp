#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridTemplateAreas.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using TypedGridTemplateAreas = TypedValue<css::specified::GridTemplateAreas>;

    KRYS_NODISCARD css::specified::GridNamedAreaMap
      TypedAreasMapFromRows(std::initializer_list<css::specified::GridNamedAreaMapRow> rows)
    {
      css::specified::GridNamedAreaMap map;
      for (const auto &row : rows)
      {
        REQUIRE(AddRow(map, row));
      }
      return map;
    }

    KRYS_NODISCARD Ref<TypedGridTemplateAreas>
      TypedAreas(std::initializer_list<css::specified::GridNamedAreaMapRow> rows)
    {
      return TypedGridTemplateAreas::Create(css::specified::GridTemplateAreas {TypedAreasMapFromRows(rows)});
    }
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<GridTemplateAreas>::Create", "[CSS][Values][TypedValue]")
  {
    auto map = TypedAreasMapFromRows({{u8"head", u8"head"}, {u8"nav", u8"main"}});
    auto value = TypedGridTemplateAreas::Create(css::specified::GridTemplateAreas {map});
    CHECK(Is<TypedGridTemplateAreas>(*value));
    CHECK(value->Get() == css::specified::GridTemplateAreas {map});
    CHECK(value->Get().Map.RowCount == 2);
    CHECK(value->Get().Map.ColumnCount == 2);
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<GridTemplateAreas> serialisation", "[CSS][Values][TypedValue]")
  {
    CHECK(CssText(*TypedAreas({{u8"head", u8"head"}, {u8"nav", u8"."}})) == "\"head head\" \"nav .\"");
    CHECK(CssText(*TypedAreas({{u8"a"}})) == "\"a\"");
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<GridTemplateAreas>::StringForRow", "[CSS][Values][TypedValue]")
  {
    auto value = TypedAreas({{u8"a", u8"a", u8"b"}, {u8"a", u8"a", u8"."}, {u8"c", u8"c", u8"c"}});
    CHECK(ToNarrow(value->Get().StringForRow(0uz)) == "a a b");
    // Unnamed cells are written as `.`.
    CHECK(ToNarrow(value->Get().StringForRow(1uz)) == "a a .");
    CHECK(ToNarrow(value->Get().StringForRow(2uz)) == "c c c");
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<GridTemplateAreas> equality", "[CSS][Values][TypedValue]")
  {
    auto a = TypedAreas({{u8"a", u8"b"}});
    CHECK(*a == *TypedAreas({{u8"a", u8"b"}}));
    CHECK_FALSE(*a == *TypedAreas({{u8"b", u8"a"}}));
    CHECK_FALSE(*a == *TypedAreas({{u8"a", u8"b"}, {u8"a", u8"b"}}));
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<GridTemplateAreas> has no children", "[CSS][Values][TypedValue]")
  {
    CHECK(Children(*TypedAreas({{u8"a", u8"b"}})).empty());
  }
}
