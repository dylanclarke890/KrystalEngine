#include "Krystal.Web/Css/Modules/Values/Parsing/List.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/FillBox.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParser.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"

namespace krys::web::css::parse_property::tests
{
  using css::tests::CssText;

  TEST_CASE("parse_property(Items of a shorthand's lists)", "[CSS][Properties][Consumers]")
  {
    using css::specified::FillBox;
    constexpr auto property = PropertyId::BackgroundOrigin;

    CHECK(CssText(CreateInitialItemProperty(property)) == "padding-box");
    CHECK(CssText(CreateInitialItemProperty(PropertyId::AnimationTimingFunction)) == "ease");
    CHECK_FALSE(CreateItemProperty(property, Maybe<FillBox> {}));

    Maybe<Property> list;
    AppendItems(list, *CreateItemProperty(property, Maybe<FillBox> {FillBox {keywords::BorderBox {}}}));
    REQUIRE(list);
    CHECK(CssText(*list) == "border-box");
    AppendItems(list, CreateInitialItemProperty(property));
    CHECK(CssText(*list) == "border-box, padding-box");
  }
}
