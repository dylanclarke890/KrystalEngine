#include "Krystal.Web/Css/Values/Specified/Calc/SymbolTable.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("SymbolTable", "[CSS][Calc][SymbolTable]")
  {
    SymbolTable empty;
    CHECK_FALSE(empty.Contains(KeywordId::R));
    CHECK_FALSE(empty.Get(KeywordId::R));

    SymbolTable table {
      {KeywordId::R, UnitType::Number, 255.0},
      {KeywordId::Alpha, UnitType::Percentage, 50.0},
    };
    CHECK(table.Contains(KeywordId::R));
    CHECK_FALSE(table.Contains(KeywordId::G));

    auto alpha = table.Get(KeywordId::Alpha);
    REQUIRE(alpha);
    CHECK(alpha->Unit == UnitType::Percentage);
    CHECK(alpha->Value == 50.0);
  }

  TEST_CASE("AllowedSymbols", "[CSS][Calc][SymbolTable]")
  {
    AllowedSymbols empty;
    CHECK_FALSE(empty.Contains(KeywordId::R));

    AllowedSymbols allowed {{
      {KeywordId::R, UnitType::Number},
      {KeywordId::G, UnitType::Number},
      {KeywordId::B, UnitType::Number},
      {KeywordId::Alpha, UnitType::Percentage},
    }};
    CHECK(allowed.Contains(KeywordId::B));
    CHECK_FALSE(allowed.Contains(KeywordId::Pi));
    CHECK(allowed.Get(KeywordId::Alpha) == UnitType::Percentage);
    CHECK_FALSE(allowed.Get(KeywordId::Infinity));

    AllowedSymbols copy = allowed;
    CHECK(copy.Get(KeywordId::R) == UnitType::Number);
  }
}
