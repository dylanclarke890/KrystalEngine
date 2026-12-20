#include "Krystal.Web/SVG/SVGStringList.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/SVG/PropertyTestUtils.hpp"

namespace krys::web::svg::tests
{
  TEST_CASE("SVGStringList: parsing, resetting and the list interface", "[SVG][SVGStringList]")
  {
    RecordingPropertyOwner owner;
    auto list = SVGStringList::Create(&owner);

    // A set of space-separated tokens, split on ASCII whitespace.
    list->Reset(u8" a b\t c d ");
    REQUIRE(list->NumberOfItems() == 4);
    CHECK(list->Items()[2] == u8"c");
    CHECK(list->ValueAsString() == u8"a b c d");

    // An empty list keeps an empty string, so a present but empty attribute differs from an absent one.
    list->Reset(u8"x y");
    CHECK(list->ValueAsString() == u8"x y");
    list->Reset(u8"   ");
    REQUIRE(list->NumberOfItems() == 1);
    CHECK(list->Items()[0].empty());

    auto appended = list->AppendItem(u8"z");
    REQUIRE_FALSE(appended.HasException());
    CHECK(appended.Value() == u8"z");
    REQUIRE(owner.Committed.size() == 1);
    CHECK(owner.Committed[0] == list.get());

    auto inserted = list->InsertItemBefore(u8"w", 0);
    REQUIRE_FALSE(inserted.HasException());
    CHECK(list->ValueAsString() == u8"w  z");

    REQUIRE_FALSE(list->SetItem(1, u8"v").HasException());
    CHECK(list->ValueAsString() == u8"w v z");

    auto removed = list->RemoveItem(0);
    REQUIRE_FALSE(removed.HasException());
    CHECK(removed.Value() == u8"w");
    CHECK(list->ValueAsString() == u8"v z");
    CHECK(owner.Committed.size() == 4);
  }

  TEST_CASE("SVGStringList: comma-separated tokens", "[SVG][SVGStringList]")
  {
    RecordingPropertyOwner owner;
    auto list = SVGStringList::Create(&owner, SVGStringList::Separator::Comma);

    // Tokens are split on commas, with the whitespace around them stripped; spaces within one are kept.
    list->Reset(u8" en-GB , fr,de x");
    REQUIRE(list->NumberOfItems() == 3);
    CHECK(list->Items()[0] == u8"en-GB");
    CHECK(list->Items()[2] == u8"de x");
    CHECK(list->ValueAsString() == u8"en-GB, fr, de x");
  }
}
