#include "Krystal.Web/CSS/Cascade/PropertyShorthand.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleBase+GettersInlines.hpp"
#include "Krystal.Web/CSS/Properties/PropertyShorthandFunctions.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    List<PropertyId> Longhands(const PropertyShorthand &shorthand)
    {
      return List<PropertyId>(shorthand.begin(), shorthand.end());
    }
  }

  TEST_CASE("PropertyShorthand", "[CSS][Properties][PropertyShorthand]")
  {
    SECTION("Default is empty")
    {
      PropertyShorthand shorthand;
      CHECK(shorthand.Id() == PropertyId::Invalid);
      CHECK(shorthand.Size() == 0uz);
      CHECK(shorthand.begin() == shorthand.end());
    }

    SECTION("ShorthandForProperty")
    {
      auto margin = ShorthandForProperty(PropertyId::Margin);
      CHECK(margin.Id() == PropertyId::Margin);
      CHECK(margin.Size() == 4uz);
      CHECK(margin.Properties().size() == 4uz);
      CHECK(Longhands(margin)
            == List<PropertyId> {PropertyId::MarginTop, PropertyId::MarginRight, PropertyId::MarginBottom,
                                 PropertyId::MarginLeft});
    }

    SECTION("ShorthandForProperty on a longhand is empty")
    {
      auto shorthand = ShorthandForProperty(PropertyId::MarginTop);
      CHECK(shorthand.Id() == PropertyId::Invalid);
      CHECK(shorthand.Size() == 0uz);
    }

    SECTION("MatchingShorthandsForLonghand")
    {
      auto shorthands = MatchingShorthandsForLonghand(PropertyId::MarginTop);
      REQUIRE(shorthands.size() == 2uz);
      CHECK(shorthands[0].Id() == PropertyId::All);
      CHECK(shorthands[1].Id() == PropertyId::Margin);

      CHECK(MatchingShorthandsForLonghand(PropertyId::Margin).empty());
    }

    SECTION("IndexOfShorthandForLonghand")
    {
      auto shorthands = MatchingShorthandsForLonghand(PropertyId::AnimationRangeStart);
      REQUIRE(shorthands.size() == 3uz);
      CHECK(IndexOfShorthandForLonghand(PropertyId::All, shorthands) == 0u);
      CHECK(IndexOfShorthandForLonghand(PropertyId::Animation, shorthands) == 1u);
      CHECK(IndexOfShorthandForLonghand(PropertyId::AnimationRange, shorthands) == 2u);
    }

    SECTION("TransitionShorthandForParsing")
    {
      auto shorthand = TransitionShorthandForParsing();
      CHECK(shorthand.Id() == PropertyId::Transition);
      CHECK(Longhands(shorthand)
            == List<PropertyId> {PropertyId::TransitionDuration, PropertyId::TransitionTimingFunction,
                                 PropertyId::TransitionDelay, PropertyId::TransitionBehavior,
                                 PropertyId::TransitionProperty});

      // Same longhands as the generated shorthand, in a different order.
      auto generated = Longhands(ShorthandForProperty(PropertyId::Transition));
      auto parsing = Longhands(shorthand);
      std::ranges::sort(generated);
      std::ranges::sort(parsing);
      CHECK(generated == parsing);
    }
  }

  TEST_CASE("PropertyShorthand: all", "[CSS][Properties][PropertyShorthand][css-cascade-5:all-shorthand]")
  {
    ResolverFixture fixture {u8R"(<!DOCTYPE html><style>.reset { all: initial; --x: kept }</style>
      <div id=e class=reset dir=rtl lang=fr contenteditable draggable=true style="--y: kept"></div>)"};
    auto style = fixture.Resolve(fixture.ById(u8"e")).Style;

    // direction and unicode-bidi aren't reset, nor are custom properties.
    CHECK(style->GetWritingMode().ComputedTextDirection() == text::TextDirection::RTL);
    CHECK(style->UnicodeBidi() == computed::UnicodeBidi::Isolate);
    CHECK(fixture.Resolve(fixture.ById(u8"e")).Style->Opacity() == css::computed::InitialOpacity());

    // Nor is what the engine's internal properties take from markup.
    CHECK(style->UserModify() != css::computed::InitialUserModify());
    CHECK(style->UserDrag() != css::computed::InitialUserDrag());
    CHECK(style->Locale() != css::computed::InitialLocale());
  }
}
