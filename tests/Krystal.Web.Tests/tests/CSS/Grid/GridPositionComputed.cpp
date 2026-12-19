#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridPosition.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    css::CustomIdentifier Ident(const char8 *name)
    {
      return css::CustomIdentifier {CSSOMStringAtom {name}};
    }

    css::CustomIdentifier NoName()
    {
      return css::CustomIdentifier {null};
    }
  }

  TEST_CASE("GridPosition(Kinds)", "[Style][Grid][GridPosition]")
  {
    css::computed::GridPosition automatic {css::keywords::Auto {}};
    CHECK(automatic.IsAuto());
    CHECK(automatic.ShouldBeResolvedAgainstOppositePosition());

    css::computed::GridPosition explicitPosition {css::computed::GridPosition::Explicit {{3}, Ident(u8"a")}};
    CHECK(explicitPosition.IsExplicit());
    CHECK(explicitPosition.ExplicitPosition() == 3);
    CHECK(explicitPosition.NamedGridLine() == u8"a");
    CHECK_FALSE(explicitPosition.ShouldBeResolvedAgainstOppositePosition());

    css::computed::GridPosition span {css::computed::GridPosition::Span {{2}, Ident(u8"b")}};
    CHECK(span.IsSpan());
    CHECK(span.SpanPosition() == 2);
    CHECK(span.NamedGridLine() == u8"b");
    CHECK(span.ShouldBeResolvedAgainstOppositePosition());

    css::computed::GridPosition named {Ident(u8"c")};
    CHECK(named.IsNamedGridArea());
    CHECK(named.NamedGridLine() == u8"c");

    CHECK(explicitPosition
          == css::computed::GridPosition {css::computed::GridPosition::Explicit {{3}, Ident(u8"a")}});
    CHECK(explicitPosition
          != css::computed::GridPosition {css::computed::GridPosition::Span {{3}, Ident(u8"a")}});
    CHECK(automatic != named);
  }

  TEST_CASE("GridPosition(Limits)", "[Style][Grid][GridPosition]")
  {
    CHECK(css::computed::GridPosition::Max() == 1'000'000);
    CHECK(css::computed::GridPosition::Min() == -1'000'000);

    css::computed::GridPosition::SetMaxPositionForTesting(5);
    CHECK(css::computed::GridPosition::Max() == 5);
    CHECK(css::computed::GridPosition::Min() == -5);
    CHECK(
      css::computed::GridPosition {css::computed::GridPosition::Explicit {{9}, NoName()}}.ExplicitPosition()
      == 5);
    CHECK(
      css::computed::GridPosition {css::computed::GridPosition::Explicit {{-9}, NoName()}}.ExplicitPosition()
      == -5);
    CHECK(css::computed::GridPosition {css::computed::GridPosition::Span {{9}, NoName()}}.SpanPosition()
          == 5);
    css::computed::GridPosition::SetMaxPositionForTesting(1'000'000);
  }

  TEST_CASE("GridPosition(SwitchOn)", "[Style][Grid][GridPosition]")
  {
    auto kind = [](const css::computed::GridPosition &position)
    {
      return position.SwitchOn([](css::keywords::Auto) { return 0; },
                               [](const css::computed::GridPosition::Explicit &) { return 1; },
                               [](const css::computed::GridPosition::Span &) { return 2; },
                               [](const css::CustomIdentifier &) { return 3; });
    };

    CHECK(kind(css::computed::GridPosition {css::keywords::Auto {}}) == 0);
    CHECK(kind(css::computed::GridPosition {css::computed::GridPosition::Explicit {{1}, NoName()}}) == 1);
    CHECK(kind(css::computed::GridPosition {css::computed::GridPosition::Span {{1}, NoName()}}) == 2);
    CHECK(kind(css::computed::GridPosition {Ident(u8"a")}) == 3);

    // The parts round-trip through SwitchOn.
    css::computed::GridPosition::Span span {{4}, Ident(u8"x")};
    css::computed::GridPosition {span}.SwitchOn([&](const css::computed::GridPosition::Span &value)
                                                { CHECK(value == span); }, [](const auto &) { FAIL(); });

    // `Explicit` without a name is just its integer; `Span` with an integer of 1 drops it.
    auto explicitParts = css::computed::GridPosition::Explicit {{7}, NoName()}.SwitchOn(
      [](const css::computed::GridPosition::Explicit::PositionType &) { return 1; },
      [](const auto &) { return 2; });
    CHECK(explicitParts == 1);

    auto spanParts = css::computed::GridPosition::Span {{1}, Ident(u8"x")}.SwitchOn(
      [](const css::SpaceSeparated<AggregateTuple<css::keywords::Span, css::CustomIdentifier>> &)
      { return 1; }, [](const auto &) { return 2; });
    CHECK(spanParts == 1);
  }
}
