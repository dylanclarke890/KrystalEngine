#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifierExcluding.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/DashedIdentifier.hpp"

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

  TEST_CASE("CustomIdentifier: parsing", "[CSS][Generic]")
  {
    CHECK(ParseToText<CustomIdentifier>(u8"Foo") == "Foo");
    CHECK(ParseToText<CustomIdentifier>(u8"Foo bar") == "<partial>");

    // CSS-wide keywords and `default` aren't valid custom identifiers.
    CHECK(ParseToText<CustomIdentifier>(u8"inherit") == "<null>");
    CHECK(ParseToText<CustomIdentifier>(u8"default") == "<null>");
    CHECK(ParseToText<CustomIdentifier>(u8"5") == "<null>");
  }

  TEST_CASE("CustomIdentifierExcluding: parsing", "[CSS][Generic]")
  {
    using Name = CustomIdentifierExcluding<keywords::None, keywords::Auto>;
    CHECK(ParseToText<Name>(u8"foo") == "foo");
    CHECK(ParseToText<Name>(u8"nonesuch") == "nonesuch");

    // The excluded keywords, in any case, and those no custom identifier can be.
    CHECK(ParseToText<Name>(u8"none") == "<null>");
    CHECK(ParseToText<Name>(u8"AUTO") == "<null>");
    CHECK(ParseToText<Name>(u8"inherit") == "<null>");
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
