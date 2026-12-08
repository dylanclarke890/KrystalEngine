#include "Krystal.Web/Css/Values/Parsing/List.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundOrigin.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParser.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::CssText;

  TEST_CASE("parse_property(Items of a shorthand's lists)", "[CSS][Properties][Consumers]")
  {
    using css::specified::BackgroundOrigin;
    constexpr auto property = PropertyId::BackgroundOrigin;

    CHECK(CssText(CreateInitialItemProperty(property)) == "padding-box");
    CHECK(CssText(CreateInitialItemProperty(PropertyId::AnimationTimingFunction)) == "ease");
    CHECK_FALSE(CreateItemProperty(property, Maybe<BackgroundOrigin> {}));

    Maybe<Property> list;
    AppendItems(list, *CreateItemProperty(
                        property, Maybe<BackgroundOrigin> {BackgroundOrigin {keywords::BorderBox {}}}));
    REQUIRE(list);
    CHECK(CssText(*list) == "border-box");
    AppendItems(list, CreateInitialItemProperty(property));
    CHECK(CssText(*list) == "border-box, padding-box");
  }
}
