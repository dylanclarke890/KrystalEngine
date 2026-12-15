#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/CSS/Color/Specified/Types/ChannelKeyword.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    CustomIdentifier Ident(const char8 *name)
    {
      return CustomIdentifier {CSSOMStringAtom(name)};
    }
  }

  TEST_CASE("Serialise: leaves", "[CSS][Types]")
  {
    CHECK(SerialiseForTest(Ident(u8"foo")) == u8"foo");
    CHECK(SerialiseForTest(Ident(u8"1st")) == u8"\\31 st");
    CHECK(SerialiseForTest(PropertyIdentifier {PropertyId::BackgroundColor}) == u8"background-color");
    CHECK(SerialiseForTest(CSSOMString {u8"say \"hi\""}) == u8"\"say \\\"hi\\\"\"");
    CHECK(SerialiseForTest(CSSOMStringAtom {u8"atom"}) == u8"\"atom\"");
    CHECK(SerialiseForTest(keywords::Auto {}) == u8"auto");
    CHECK(SerialiseForTest(css::specified::ChannelKeyword {KeywordId::Pi}) == u8"pi");
    CHECK(SerialiseForTest(css::specified::ChannelKeyword {KeywordId::E}) == u8"e");

    StringBuilder builder;
    builder.Append(u8"x: ");
    Serialise(builder, keywords::None {});
    CHECK(builder == u8"x: none");
  }

  TEST_CASE("Serialise: aggregates", "[CSS][Types]")
  {
    CHECK(SerialiseForTest(
            SpaceSeparated<Tuple<keywords::Auto, CustomIdentifier>> {keywords::Auto {}, Ident(u8"a")})
          == u8"auto a");
    CHECK(
      SerialiseForTest(CommaSeparated<Tuple<CustomIdentifier, CustomIdentifier>> {Ident(u8"a"), Ident(u8"b")})
      == u8"a, b");
    CHECK(SerialiseForTest(
            SpaceSeparated<SmallList<CustomIdentifier, 0>> {Ident(u8"a"), Ident(u8"b"), Ident(u8"c")})
          == u8"a b c");
    CHECK(SerialiseForTest(CommaSeparated<SmallList<CustomIdentifier, 0>> {Ident(u8"a"), Ident(u8"b")})
          == u8"a, b");
    CHECK(SerialiseForTest(SpaceSeparated<SmallList<CustomIdentifier, 0>> {}).empty());

    // Optional-like: empty serialises to nothing, and empty tuple elements are skipped.
    CHECK(SerialiseForTest(Maybe<CustomIdentifier> {}).empty());
    CHECK(SerialiseForTest(Maybe<CustomIdentifier> {Ident(u8"a")}) == u8"a");
    CHECK(SerialiseForTest(SpaceSeparated<Tuple<Maybe<CustomIdentifier>, CustomIdentifier>> {
            Maybe<CustomIdentifier> {}, Ident(u8"b")})
          == u8"b");

    // Variant-like.
    using Alternatives = Variant<keywords::Auto, CustomIdentifier>;
    CHECK(SerialiseForTest(Alternatives {keywords::Auto {}}) == u8"auto");
    CHECK(SerialiseForTest(Alternatives {Ident(u8"a")}) == u8"a");

    // Function notation.
    CHECK(SerialiseForTest(computed::FunctionNotation<KeywordId::Calc, CustomIdentifier> {Ident(u8"x")})
          == u8"calc(x)");
    CHECK(
      SerialiseForTest(computed::FunctionNotation<KeywordId::Calc,
                                                  SpaceSeparated<Tuple<CustomIdentifier, CustomIdentifier>>> {
        {Ident(u8"x"), Ident(u8"y")}})
      == u8"calc(x y)");
  }

  TEST_CASE("Serialise: coalescing tuples", "[CSS][Types]")
  {
    using Pair = SpaceSeparated<Coalescing<Array<CustomIdentifier, 2>>>;
    CHECK(SerialiseForTest(Pair {Ident(u8"a"), Ident(u8"a")}) == u8"a");
    CHECK(SerialiseForTest(Pair {Ident(u8"a"), Ident(u8"b")}) == u8"a b");

    using Edges = SpaceSeparated<Coalescing<RectEdges<CustomIdentifier>>>;
    CHECK(SerialiseForTest(Edges {Ident(u8"a")}) == u8"a");
    CHECK(SerialiseForTest(Edges {Ident(u8"a"), Ident(u8"b"), Ident(u8"a"), Ident(u8"b")}) == u8"a b");
    CHECK(SerialiseForTest(Edges {Ident(u8"a"), Ident(u8"b"), Ident(u8"c"), Ident(u8"b")}) == u8"a b c");
    CHECK(SerialiseForTest(Edges {Ident(u8"a"), Ident(u8"b"), Ident(u8"c"), Ident(u8"d")}) == u8"a b c d");
  }
}
