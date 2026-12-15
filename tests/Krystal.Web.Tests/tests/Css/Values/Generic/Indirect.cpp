#include "Krystal.Web/Css/Values/Generic/Indirect.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("Indirect: copies, compares and serialises as what it holds", "[CSS][Values][Indirect]")
  {
    using Pair = SpaceSeparated<Array<CustomIdentifier, 2>>;
    Indirect<Pair> a {Pair {CustomIdentifier {u8"a"}, CustomIdentifier {u8"b"}}};

    auto copy = a;
    CHECK(copy == a);
    CHECK(&*copy != &*a);
    CHECK(ToNarrow(Serialise(copy)) == "a b");

    Indirect<Pair> other {Pair {CustomIdentifier {u8"a"}, CustomIdentifier {u8"c"}}};
    CHECK_FALSE(other == a);
    other = a;
    CHECK(other == a);

    auto moved = krys::move(copy);
    CHECK(moved == a);
  }
}
