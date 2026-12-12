#include "Krystal.Web/Css/Values/Keywords/KeywordLookup.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("PropertyIdFromName", "[CSS][KeywordLookup]")
  {
    CHECK(PropertyIdFromName(u8"color") == PropertyId::Color);
    CHECK(PropertyIdFromName(u8"margin-top") == PropertyId::MarginTop);
    CHECK(PropertyIdFromName(u8"not-a-property") == PropertyId::Invalid);
  }

  TEST_CASE("PropertyIdFromName(case-insensitive)", "[CSS][KeywordLookup]")
  {
    CHECK(PropertyIdFromName(u8"COLOR") == PropertyId::Color);
    CHECK(PropertyIdFromName(u8"Margin-Top") == PropertyId::MarginTop);
  }

  TEST_CASE("PropertyIdFromName(invalid input)", "[CSS][KeywordLookup]")
  {
    CHECK(PropertyIdFromName(u8"") == PropertyId::Invalid);
    CHECK(PropertyIdFromName(CSSOMString(MaxPropertyNameLength + 1uz, u8'a')) == PropertyId::Invalid);
    CHECK(PropertyIdFromName(u8"colör") == PropertyId::Invalid);
    CHECK(PropertyIdFromName(CSSOMStringView(u8"col\0or", 6uz)) == PropertyId::Invalid);
  }

  TEST_CASE("KeywordIdFromName", "[CSS][KeywordLookup]")
  {
    CHECK(KeywordIdFromName(u8"red") == KeywordId::Red);
    CHECK(KeywordIdFromName(u8"auto") == KeywordId::Auto);
    CHECK(KeywordIdFromName(u8"-webkit-link") == KeywordId::WebkitLink);
    CHECK(KeywordIdFromName(u8"-webkit-auto") == KeywordId::Invalid);
    CHECK(KeywordIdFromName(u8"not-a-keyword") == KeywordId::Invalid);
  }

  TEST_CASE("KeywordIdFromName(case-insensitive)", "[CSS][KeywordLookup]")
  {
    CHECK(KeywordIdFromName(u8"RED") == KeywordId::Red);
    CHECK(KeywordIdFromName(u8"Auto") == KeywordId::Auto);
    CHECK(KeywordIdFromName(u8"-WEBKIT-LINK") == KeywordId::WebkitLink);
  }

  TEST_CASE("KeywordIdFromName(invalid input)", "[CSS][KeywordLookup]")
  {
    CHECK(KeywordIdFromName(u8"") == KeywordId::Invalid);
    CHECK(KeywordIdFromName(CSSOMString(MaxValueKeywordLength + 1uz, u8'a')) == KeywordId::Invalid);
    CHECK(KeywordIdFromName(u8"réd") == KeywordId::Invalid);
    CHECK(KeywordIdFromName(CSSOMStringView(u8"re\0d", 4uz)) == KeywordId::Invalid);
  }

  TEST_CASE("IsCustomPropertyName", "[CSS][KeywordLookup]")
  {
    CHECK(IsCustomPropertyName(u8"--x"));
    CHECK(IsCustomPropertyName(u8"---"));
    CHECK_FALSE(IsCustomPropertyName(u8"--"));
    CHECK_FALSE(IsCustomPropertyName(u8"-x-"));
    CHECK_FALSE(IsCustomPropertyName(u8"x--"));
    CHECK_FALSE(IsCustomPropertyName(u8""));
  }

  TEST_CASE("ToString(PropertyId) round trips", "[CSS][KeywordLookup]")
  {
    // Regression: the generated name table had no commas between entries, so every name after the first was
    // empty.
    for (auto id : AllProperties())
    {
      auto name = ToString(id);
      INFO(static_cast<uint32>(id));
      REQUIRE_FALSE(name.empty());
      CHECK(FindProperty(name) == id);
    }

    CHECK(ToString(PropertyId::BackgroundColor) == u8"background-color");
    CHECK(ToString(PropertyId::Invalid).empty());
  }

  TEST_CASE("PropertyId and KeywordId hashes", "[CSS][KeywordLookup]")
  {
    CHECK(CombineFastHashes(PropertyId::Color) == CombineFastHashes(PropertyId::Color));
    CHECK(CombineFastHashes(PropertyId::Color) != CombineFastHashes(PropertyId::MarginTop));

    CHECK(CombineFastHashes(KeywordId::Auto) == CombineFastHashes(KeywordId::Auto));
    CHECK(CombineFastHashes(KeywordId::Auto) != CombineFastHashes(KeywordId::None));
  }
}
