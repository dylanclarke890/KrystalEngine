#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/ListHashSet.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web.Tests/CSS/ConsumerTestUtils.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"
#include <algorithm>
#include <ranges>
#include <tuple>

namespace krys::web::css::tests
{
  namespace
  {
    enum class SeparatedTestFlag : uint8
    {
      A,
      B,
      C,
    };

    consteval SeparatedTestFlag MaxEnumValue(SeparatedTestFlag) noexcept
    {
      return SeparatedTestFlag::C;
    }

    template <typename T>
    std::string ParseSeparated(utf8_stringview css)
    {
      return ConsumeToText(
        css, [](TokenRange &tokens, PropertyParserState &state) { return css::Parse<T>(tokens, state); },
        ParserContext {ParserMode::HTMLStandard});
    }
  }

  TEST_CASE("Separated: lists", "[CSS][Generic]")
  {
    using Type = SpaceSeparated<SmallList<int, 0>>;
    STATIC_CHECK(RangeLike<Type>);
    STATIC_CHECK_FALSE(TupleLike<Type>);

    Type list {1, 2, 3};
    CHECK(list.size() == 3);
    CHECK_FALSE(list.empty());
    CHECK(list[1] == 2);
    CHECK(list.front() == 1);
    CHECK(list.back() == 3);
    CHECK(std::ranges::equal(list, List<int> {1, 2, 3}));
    CHECK(List<int>(list.rbegin(), list.rend()) == List<int> {3, 2, 1});
    CHECK(list == Type {1, 2, 3});
    CHECK(Type {}.empty());

    list->push_back(4);
    CHECK(list.back() == 4);

    CommaSeparated<FixedList<int>> fromRange(
      std::from_range, List<int> {4, 5} | std::views::transform([](int x) { return x + 1; }));
    CHECK(std::ranges::equal(fromRange, List<int> {5, 6}));
  }

  TEST_CASE("Separated: sets", "[CSS][Generic]")
  {
    CommaSeparated<ListHashSet<int>> ordered {3, 1, 3, 2};
    CHECK(std::ranges::equal(ordered, List<int> {3, 1, 2}));
    CHECK(ordered.contains(1));
    CHECK_FALSE(ordered.contains(4));

    using Flag = SeparatedTestFlag;
    SpaceSeparated<EnumSet<Flag>> flags {Flag::C, Flag::A};
    CHECK(flags.size() == 2);
    CHECK(flags.contains(Flag::C));
    CHECK(flags->ContainsOnly({Flag::A, Flag::C}));
    List<Flag> inOrder;
    for (Flag flag : flags)
    {
      inOrder.push_back(flag);
    }
    CHECK(inOrder == List<Flag> {Flag::A, Flag::C});
  }

  TEST_CASE("Separated: tuples", "[CSS][Generic]")
  {
    using Type = CommaSeparated<Tuple<int, float>>;
    STATIC_CHECK(TupleLike<Type>);
    STATIC_CHECK_FALSE(RangeLike<Type>);
    STATIC_CHECK(PartCount<Type> == 2);

    Type tuple {1, 2.5f};
    CHECK(GetPart<0>(tuple) == 1);
    CHECK(GetPart<1>(tuple) == 2.5f);
    CHECK(tuple == Type {1, 2.5f});

    SpaceSeparated<Array<int, 3>> array {1, 2, 3};
    CHECK(GetPart<2>(array) == 3);
    CHECK((*array)[1] == 2);

    SpaceSeparated<RectEdges<int>> edges {1, 2, 3, 4};
    CHECK(edges->Right() == 2);
    CHECK(GetPart<3>(edges) == 4);

    auto created = CreateSpaceSeparated(1, 2.5f);
    STATIC_CHECK(SameType<decltype(created), SpaceSeparated<AggregateTuple<int, float>>>);
    CHECK(GetPart<1>(created) == 2.5f);
  }

  TEST_CASE("Separated: a conversion can't drop or change the separator", "[CSS][Generic]")
  {
    using Values = SmallList<int, 0>;
    STATIC_CHECK(ConvertibleTo<Values, SpaceSeparated<Values>>);
    STATIC_CHECK_FALSE(ConvertibleTo<SpaceSeparated<Values>, Values>);
    STATIC_CHECK_FALSE(ConstructibleFrom<CommaSeparated<Values>, SpaceSeparated<Values>>);

    using Edges = RectEdges<int>;
    STATIC_CHECK_FALSE(ConvertibleTo<SpaceSeparated<Edges>, Edges>);
    STATIC_CHECK_FALSE(ConstructibleFrom<CommaSeparated<Edges>, SpaceSeparated<Edges>>);
  }

  TEST_CASE("Separated: serialisation", "[CSS][Generic]")
  {
    const CustomIdentifier a {u8"a"};
    const CustomIdentifier b {u8"b"};
    CHECK(SerialiseForTest(SpaceSeparated<SmallList<CustomIdentifier, 0>> {a, b}) == u8"a b");
    CHECK(SerialiseForTest(CommaSeparated<SmallList<CustomIdentifier, 0>> {a, b}) == u8"a, b");
    CHECK(SerialiseForTest(SlashSeparated<Array<CustomIdentifier, 2>> {a, b}) == u8"a / b");
    CHECK(SerialiseForTest(SpaceSeparated<Array<CustomIdentifier, 2>> {a, a}) == u8"a a");
  }

  TEST_CASE("Separated: parsing", "[CSS][Generic]")
  {
    using Items = SmallList<CustomIdentifier, 0>;
    CHECK(ParseSeparated<SpaceSeparated<Items>>(u8"a b c") == "a b c");
    CHECK(ParseSeparated<SpaceSeparated<Items>>(u8"a b 1") == "<partial>");
    CHECK(ParseSeparated<SpaceSeparated<Items>>(u8"1") == "<null>");
    CHECK(ParseSeparated<CommaSeparated<Items>>(u8"a, b") == "a, b");
    CHECK(ParseSeparated<CommaSeparated<Items>>(u8"a, 1") == "<null>");

    using Required = Tuple<keywords::Auto, CustomIdentifier>;
    CHECK(ParseSeparated<SpaceSeparated<Required>>(u8"auto a") == "auto a");
    CHECK(ParseSeparated<SpaceSeparated<Required>>(u8"auto") == "<null>");
    CHECK(ParseSeparated<CommaSeparated<Required>>(u8"auto, a") == "auto, a");
    CHECK(ParseSeparated<CommaSeparated<Required>>(u8"auto a") == "<null>");
    CHECK(ParseSeparated<SlashSeparated<Required>>(u8"auto / a") == "auto / a");

    using Optional = Tuple<keywords::Auto, Maybe<CustomIdentifier>>;
    CHECK(ParseSeparated<CommaSeparated<Optional>>(u8"auto") == "auto");
    CHECK(ParseSeparated<CommaSeparated<Optional>>(u8"auto, a") == "auto, a");
    CHECK(ParseSeparated<CommaSeparated<Optional>>(u8"auto,") == "<null>");
    CHECK(ParseSeparated<SpaceSeparated<Optional>>(u8"auto") == "auto");
    CHECK(ParseSeparated<SpaceSeparated<Optional>>(u8"auto 1") == "<partial>");
  }
}
