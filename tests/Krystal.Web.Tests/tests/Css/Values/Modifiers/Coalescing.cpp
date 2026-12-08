#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Web.Tests/Css/ConsumerTestUtils.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    template <typename T>
    std::string ParseCoalescing(utf8_stringview css)
    {
      return ConsumeToText(
        css, [](TokenRange &tokens, PropertyParserState &state) { return css::Parse<T>(tokens, state); },
        ParserContext {ParserMode::HTMLStandard});
    }
  }

  TEST_CASE("Coalescing: access goes through the separator", "[CSS][Generic]")
  {
    using Size = SpaceSeparated<Coalescing<WidthAndHeight<int>>>;
    STATIC_CHECK(std::tuple_size_v<Size> == 2);

    Size size {1, 2};
    CHECK(size->Width() == 1);
    CHECK(size->Height() == 2);
    CHECK(get<1>(size) == 2);

    Size both {5};
    CHECK(both == Size {5, 5});

    SpaceSeparated<Coalescing<RectEdges<int>>> edges {1, 2, 3, 4};
    edges->Top() = 9;
    CHECK(edges->Top() == 9);
    CHECK((**edges).Left() == 4);

    STATIC_CHECK_FALSE(ConstructibleFrom<SpaceSeparated<WidthAndHeight<int>>, int>);
    STATIC_CHECK_FALSE(ConvertibleTo<Size, WidthAndHeight<int>>);
    STATIC_CHECK_FALSE(ConvertibleTo<Size, Coalescing<WidthAndHeight<int>>>);
    STATIC_CHECK_FALSE(ConstructibleFrom<SpaceSeparated<WidthAndHeight<int>>, Size>);
  }

  TEST_CASE("Coalescing: parsing and serialisation", "[CSS][Generic]")
  {
    using Pair = SpaceSeparated<Coalescing<Array<CustomIdentifier, 2>>>;
    CHECK(ParseCoalescing<Pair>(u8"a") == "a");
    CHECK(ParseCoalescing<Pair>(u8"a a") == "a");
    CHECK(ParseCoalescing<Pair>(u8"a b") == "a b");
    CHECK(ParseCoalescing<Pair>(u8"a b c") == "<partial>");
    CHECK(ParseCoalescing<Pair>(u8"1") == "<null>");

    using Edges = SpaceSeparated<Coalescing<RectEdges<CustomIdentifier>>>;
    CHECK(ParseCoalescing<Edges>(u8"a") == "a");
    CHECK(ParseCoalescing<Edges>(u8"a b") == "a b");
    CHECK(ParseCoalescing<Edges>(u8"a b c") == "a b c");
    CHECK(ParseCoalescing<Edges>(u8"a b c d") == "a b c d");
    CHECK(ParseCoalescing<Edges>(u8"a b a b") == "a b");
    CHECK(ParseCoalescing<Edges>(u8"a a a a") == "a");
    CHECK(ParseCoalescing<Edges>(u8"a b c b") == "a b c");
    CHECK(ParseCoalescing<Edges>(u8"a a a b") == "a a a b");
  }
}
