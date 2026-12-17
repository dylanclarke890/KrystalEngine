#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Lists/Computed/Counters.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  TEST_CASE_METHOD(BuilderFixture, "Style list-style-type", "[Style][Values][Lists]")
  {
    auto disc = Convert<css::computed::ListStyleType, PropertyId::ListStyleType>(u8"disc");
    CHECK(disc.IsCounterStyle());
    CHECK(disc.IsDisc());
    CHECK(disc == css::computed::ListStyleType {css::keywords::Disc {}});
    CHECK(Convert<css::computed::ListStyleType, PropertyId::ListStyleType>(u8"none").IsNone());

    auto custom = Convert<css::computed::ListStyleType, PropertyId::ListStyleType>(u8"my-style");
    REQUIRE(custom.TryCounterStyle());
    CHECK(*custom.TryCounterStyle() == u8"my-style");

    auto string = Convert<css::computed::ListStyleType, PropertyId::ListStyleType>(u8"\"-\"");
    CHECK(string.TryString() == u8"-");
    CHECK(Serialised(string) == "\"-\"");
    CHECK(Serialised(disc) == "disc");
    CHECK(Serialised(css::computed::ListStyleType {css::keywords::None {}}) == "none");
  }

  TEST_CASE("Counters", "[Style][Values][Lists]")
  {
    css::computed::Counters lists;
    CHECK(lists.IsEmpty());
    lists.Reset.Value = {{.Name = CSSOMStringAtom {u8"b"}, .Value = 1},
                         {.Name = CSSOMStringAtom {u8"a"}, .Value = 2}};
    lists.Increment.Value = {{.Name = CSSOMStringAtom {u8"a"}, .Value = 3},
                             {.Name = CSSOMStringAtom {u8"c"}, .Value = 4}};
    CHECK_FALSE(lists.IsEmpty());
    CHECK(lists.EffectsOn(u8"a") == css::computed::CounterEffects {.Reset = 2, .Increment = 3});
    CHECK(lists.EffectsOn(u8"d") == css::computed::CounterEffects {});
    CHECK(
      lists.Names()
      == List<CSSOMStringAtom> {CSSOMStringAtom {u8"b"}, CSSOMStringAtom {u8"a"}, CSSOMStringAtom {u8"c"}});

    auto copy = lists;
    CHECK(copy == lists);
    copy.Set.Value.push_back({.Name = CSSOMStringAtom {u8"a"}});
    CHECK_FALSE(copy == lists);
  }
}
