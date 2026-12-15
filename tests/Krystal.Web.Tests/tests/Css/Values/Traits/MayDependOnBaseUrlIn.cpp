#include "Krystal.Web/Css/Values/Traits/MayDependOnBaseUrlIn.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Shapes/ShapesParsing.hpp"
#include "Krystal.Web/Css/Shapes/Specified/ShapeOutside.hpp"
#include "Krystal.Web/Css/Values/Generic/Indirect.hpp"
#include "Krystal.Web/Css/Values/Identifiers/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("MayDependOnBaseUrlIn: finds the URLs a value holds", "[CSS][Values]")
  {
    auto url = [](CSSOMString text)
    {
      return *specified::CompleteUrl(text, ContextWithBaseUrl());
    };

    // A relative URL may resolve differently against another base URL; a fragment or data URL can't.
    CHECK(MayDependOnBaseUrlIn(url(u8"a.png")));
    CHECK_FALSE(MayDependOnBaseUrlIn(url(u8"#a")));
    CHECK_FALSE(MayDependOnBaseUrlIn(url(u8"data:,a")));

    // Through optionals, variants, aggregates and indirections.
    CHECK(MayDependOnBaseUrlIn(Maybe<specified::Url> {url(u8"a.png")}));
    CHECK_FALSE(MayDependOnBaseUrlIn(Maybe<specified::Url> {}));
    CHECK(MayDependOnBaseUrlIn(Variant<keywords::None, specified::Url> {url(u8"a.png")}));
    CHECK_FALSE(MayDependOnBaseUrlIn(Variant<keywords::None, specified::Url> {keywords::None {}}));
    CHECK(MayDependOnBaseUrlIn(Indirect<specified::Url> {url(u8"a.png")}));
    CHECK(MayDependOnBaseUrlIn(SpaceSeparated<Array<specified::Url, 2>> {url(u8"#a"), url(u8"a.png")}));
    CHECK_FALSE(MayDependOnBaseUrlIn(keywords::None {}));
  }
}
