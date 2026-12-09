#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Values/Generic/DashedIdentifier.hpp"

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

  TEST_CASE("DashedIdentifier", "[CSS][Generic]")
  {
    CHECK(ParseToText<DashedIdentifier>(u8"--foo") == "--foo");
    CHECK(ParseToText<DashedIdentifier>(u8"--Foo bar") == "<partial>");

    CHECK(ParseToText<DashedIdentifier>(u8"foo") == "<null>");
    CHECK(ParseToText<DashedIdentifier>(u8"-foo") == "<null>");
    CHECK(ParseToText<DashedIdentifier>(u8"\"--foo\"") == "<null>");
  }
}
