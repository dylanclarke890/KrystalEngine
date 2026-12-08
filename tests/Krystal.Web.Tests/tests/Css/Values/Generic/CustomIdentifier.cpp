#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "catch2/catch_test_macros.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("CustomIdentifier", "[CSS][Generic]")
  {
    CustomIdentifier identifier {CSSOMStringAtom(u8"foo")};
    CHECK(identifier == CustomIdentifier {CSSOMStringAtom(u8"foo")});
    CHECK(identifier == u8"foo");
    CHECK_FALSE(identifier == u8"bar");

    using Traits = MarkableTraits<CustomIdentifier>;
    CHECK(Traits::IsEmptyValue(Traits::EmptyValue()));
    CHECK_FALSE(Traits::IsEmptyValue(identifier));
  }
}
