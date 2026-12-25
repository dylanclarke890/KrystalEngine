#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/Rendering/RenderTestUtils.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"

#include <string>

// How layout uses the alignment properties: where they put a box in each formatting context, writing mode and
// direction. They pin down what the used alignment values mean before resolving them moves into ToUsed.
namespace krys::web::tests
{
  using css::tests::ResolverFixture;

  namespace
  {
    /// @brief @p point as `x,y`, which Catch prints.
    KRYS_NODISCARD std::string UsedAlignmentText(LayoutPoint point)
    {
      return std::to_string(point.X().ToInt()) + "," + std::to_string(point.Y().ToInt());
    }

    /// @brief Where `#a`, a 20x10 box styled by @p item, is put in `#c`, a 100x100 container styled by
    /// @p container. @p extra is more style, for other elements.
    KRYS_NODISCARD std::string
      UsedAlignmentLocationOf(utf8_stringview container, utf8_stringview item, utf8_stringview extra = u8"",
                              utf8_stringview body = u8"<div id=c><div id=a></div></div>")
    {
      utf8_string style {u8"#c { width: 100px; height: 100px; "};
      style += container;
      style += u8" } #a { width: 20px; height: 10px; ";
      style += item;
      style += u8" } ";
      style += extra;
      ResolverFixture fixture {layout::tests::AhemDocument(style, body)};
      return UsedAlignmentText(LaidOutBoxOf(fixture, u8"a").Location());
    }

    KRYS_NODISCARD std::string UsedAlignmentGridLocationOf(utf8_stringview container, utf8_stringview item)
    {
      utf8_string style {u8"display: grid; grid-template: 100px / 100px; "};
      style += container;
      return UsedAlignmentLocationOf(style, item);
    }

    KRYS_NODISCARD std::string UsedAlignmentFlexLocationOf(utf8_stringview container, utf8_stringview item)
    {
      utf8_string style {u8"display: flex; "};
      style += container;
      return UsedAlignmentLocationOf(style, item);
    }

    KRYS_NODISCARD std::string UsedAlignmentPositionedLocationOf(utf8_stringview container,
                                                                 utf8_stringview item)
    {
      utf8_string style {u8"position: absolute; inset: 0; "};
      style += item;
      utf8_string containerStyle {u8"position: relative; "};
      containerStyle += container;
      return UsedAlignmentLocationOf(containerStyle, style);
    }
  }

  TEST_CASE("Used alignment: grid items, horizontally", "[Css][Align][Layout]")
  {
    SECTION("justify-self, left to right")
    {
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"") == "0,0");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"justify-self: start") == "0,0");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"justify-self: end") == "80,0");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"justify-self: center") == "40,0");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"justify-self: self-start") == "0,0");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"justify-self: self-end") == "80,0");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"justify-self: flex-start") == "0,0");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"justify-self: flex-end") == "80,0");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"justify-self: left") == "0,0");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"justify-self: right") == "80,0");
      // A box with a width doesn't stretch, and is put at the start.
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"justify-self: stretch") == "0,0");
    }

    SECTION("justify-self, right to left")
    {
      CHECK(UsedAlignmentGridLocationOf(u8"direction: rtl", u8"") == "80,0");
      CHECK(UsedAlignmentGridLocationOf(u8"direction: rtl", u8"justify-self: start") == "80,0");
      CHECK(UsedAlignmentGridLocationOf(u8"direction: rtl", u8"justify-self: end") == "0,0");
      CHECK(UsedAlignmentGridLocationOf(u8"direction: rtl", u8"justify-self: left") == "0,0");
      CHECK(UsedAlignmentGridLocationOf(u8"direction: rtl", u8"justify-self: right") == "80,0");
      CHECK(UsedAlignmentGridLocationOf(u8"direction: rtl", u8"justify-self: flex-start") == "80,0");
      // self-start and self-end follow the item's own direction.
      CHECK(UsedAlignmentGridLocationOf(u8"direction: rtl", u8"justify-self: self-start") == "80,0");
      CHECK(UsedAlignmentGridLocationOf(u8"direction: rtl", u8"justify-self: self-start; direction: ltr")
            == "0,0");
      CHECK(UsedAlignmentGridLocationOf(u8"direction: rtl", u8"justify-self: self-end; direction: ltr")
            == "80,0");
    }

    SECTION("align-self")
    {
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"align-self: start") == "0,0");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"align-self: end") == "0,90");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"align-self: center") == "0,45");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"align-self: flex-end") == "0,90");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"align-self: self-end") == "0,90");
    }

    SECTION("*-items, and auto")
    {
      CHECK(UsedAlignmentGridLocationOf(u8"justify-items: end; align-items: center", u8"") == "80,45");
      CHECK(UsedAlignmentGridLocationOf(u8"justify-items: end", u8"justify-self: auto") == "80,0");
      CHECK(UsedAlignmentGridLocationOf(u8"justify-items: end", u8"justify-self: start") == "0,0");
      CHECK(UsedAlignmentGridLocationOf(u8"justify-items: legacy right", u8"") == "80,0");
      CHECK(UsedAlignmentGridLocationOf(u8"justify-items: legacy center", u8"") == "40,0");
      // A bare legacy is normal when the parent's justify-items has no legacy, so grid items are at the
      // start.
      CHECK(UsedAlignmentGridLocationOf(u8"justify-items: legacy", u8"") == "0,0");
    }

    SECTION("A bare legacy takes the parent's legacy alignment")
    {
      ResolverFixture fixture {
        layout::tests::AhemDocument(u8"#p { justify-items: legacy right } #c { display: grid; grid-template: "
                                    u8"100px / 100px; width: 100px } "
                                    u8"#a { width: 20px; height: 10px }",
                                    u8"<div id=p><div id=c><div id=a></div></div></div>")};
      CHECK(UsedAlignmentText(LaidOutBoxOf(fixture, u8"a").Location()) == "80,0");
    }

    SECTION("Overflow")
    {
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"width: 120px; justify-self: center") == "-10,0");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"width: 120px; justify-self: unsafe center") == "-10,0");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"width: 120px; justify-self: safe center") == "0,0");
      CHECK(UsedAlignmentGridLocationOf(u8"", u8"width: 120px; justify-self: safe end") == "0,0");
    }
  }

  TEST_CASE("Used alignment: grid tracks", "[Css][Align][Layout]")
  {
    // A single 20x10 track holding the item, aligned in the 100x100 grid.
    auto trackLocation = [](utf8_stringview container)
    {
      utf8_string style {u8"grid-template: 10px / 20px; "};
      style += container;
      return UsedAlignmentGridLocationOf(style, u8"");
    };

    SECTION("justify-content, left to right")
    {
      CHECK(trackLocation(u8"justify-content: start") == "0,0");
      CHECK(trackLocation(u8"justify-content: end") == "80,0");
      CHECK(trackLocation(u8"justify-content: center") == "40,0");
      CHECK(trackLocation(u8"justify-content: flex-end") == "80,0");
      CHECK(trackLocation(u8"justify-content: left") == "0,0");
      CHECK(trackLocation(u8"justify-content: right") == "80,0");
    }

    SECTION("justify-content, right to left")
    {
      CHECK(trackLocation(u8"direction: rtl; justify-content: start") == "80,0");
      CHECK(trackLocation(u8"direction: rtl; justify-content: flex-start") == "80,0");
      CHECK(trackLocation(u8"direction: rtl; justify-content: left") == "0,0");
      CHECK(trackLocation(u8"direction: rtl; justify-content: right") == "80,0");
    }

    SECTION("align-content")
    {
      CHECK(trackLocation(u8"align-content: end") == "0,90");
      CHECK(trackLocation(u8"align-content: center") == "0,45");
      CHECK(trackLocation(u8"align-content: flex-end") == "0,90");
    }
  }

  TEST_CASE("Used alignment: grid items, vertically", "[Css][Align][Layout]")
  {
    // The inline axis is vertical, and the block axis goes from right to left. Locations in vertical-rl are
    // flipped, as in WebKit: x is measured from the right, so the block start is at 0.
    CHECK(UsedAlignmentGridLocationOf(u8"writing-mode: vertical-rl", u8"justify-self: start") == "0,0");
    CHECK(UsedAlignmentGridLocationOf(u8"writing-mode: vertical-rl", u8"justify-self: end") == "0,90");
    CHECK(UsedAlignmentGridLocationOf(u8"writing-mode: vertical-rl", u8"justify-self: center") == "0,45");
    CHECK(UsedAlignmentGridLocationOf(u8"writing-mode: vertical-rl", u8"align-self: start") == "0,0");
    CHECK(UsedAlignmentGridLocationOf(u8"writing-mode: vertical-rl", u8"align-self: end") == "80,0");
    CHECK(UsedAlignmentGridLocationOf(u8"writing-mode: vertical-rl", u8"align-self: center") == "40,0");
    CHECK(UsedAlignmentGridLocationOf(u8"writing-mode: vertical-lr", u8"align-self: end") == "80,0");
  }

  TEST_CASE("Used alignment: flex items", "[Css][Align][Layout]")
  {
    SECTION("justify-content")
    {
      CHECK(UsedAlignmentFlexLocationOf(u8"", u8"") == "0,0");
      CHECK(UsedAlignmentFlexLocationOf(u8"justify-content: flex-end", u8"") == "80,0");
      CHECK(UsedAlignmentFlexLocationOf(u8"justify-content: end", u8"") == "80,0");
      CHECK(UsedAlignmentFlexLocationOf(u8"justify-content: center", u8"") == "40,0");
      CHECK(UsedAlignmentFlexLocationOf(u8"justify-content: right", u8"") == "80,0");
      CHECK(UsedAlignmentFlexLocationOf(u8"justify-content: left", u8"") == "0,0");
      CHECK(UsedAlignmentFlexLocationOf(u8"justify-content: space-between", u8"") == "0,0");
      CHECK(UsedAlignmentFlexLocationOf(u8"justify-content: space-around", u8"") == "40,0");
      CHECK(UsedAlignmentFlexLocationOf(u8"justify-content: space-evenly", u8"") == "40,0");
    }

    SECTION("justify-content, reversed and right to left")
    {
      // flex-start is the main start, which row-reverse puts on the right; start is the writing mode's.
      CHECK(UsedAlignmentFlexLocationOf(u8"flex-direction: row-reverse", u8"") == "80,0");
      CHECK(UsedAlignmentFlexLocationOf(u8"flex-direction: row-reverse; justify-content: start", u8"")
            == "0,0");
      CHECK(UsedAlignmentFlexLocationOf(u8"flex-direction: row-reverse; justify-content: left", u8"")
            == "0,0");
      CHECK(UsedAlignmentFlexLocationOf(u8"direction: rtl", u8"") == "80,0");
      CHECK(UsedAlignmentFlexLocationOf(u8"direction: rtl; justify-content: left", u8"") == "0,0");
      CHECK(UsedAlignmentFlexLocationOf(u8"direction: rtl; justify-content: end", u8"") == "0,0");
    }

    SECTION("justify-content in a column")
    {
      CHECK(UsedAlignmentFlexLocationOf(u8"flex-direction: column; justify-content: end", u8"") == "0,90");
      CHECK(UsedAlignmentFlexLocationOf(u8"flex-direction: column-reverse", u8"") == "0,90");
      CHECK(UsedAlignmentFlexLocationOf(u8"flex-direction: column-reverse; justify-content: start", u8"")
            == "0,0");
    }

    SECTION("align-self and align-items")
    {
      CHECK(UsedAlignmentFlexLocationOf(u8"", u8"align-self: flex-end") == "0,90");
      CHECK(UsedAlignmentFlexLocationOf(u8"", u8"align-self: end") == "0,90");
      CHECK(UsedAlignmentFlexLocationOf(u8"", u8"align-self: self-end") == "0,90");
      CHECK(UsedAlignmentFlexLocationOf(u8"", u8"align-self: center") == "0,45");
      CHECK(UsedAlignmentFlexLocationOf(u8"align-items: center", u8"") == "0,45");
      CHECK(UsedAlignmentFlexLocationOf(u8"align-items: center", u8"align-self: start") == "0,0");
      // With wrap-reverse, the cross start is at the bottom; start is still the writing mode's.
      CHECK(UsedAlignmentFlexLocationOf(u8"flex-wrap: wrap-reverse; align-content: stretch",
                                        u8"align-self: flex-start")
            == "0,90");
      CHECK(UsedAlignmentFlexLocationOf(u8"flex-wrap: wrap-reverse; align-content: stretch",
                                        u8"align-self: start")
            == "0,0");
    }

    SECTION("align-content")
    {
      CHECK(UsedAlignmentFlexLocationOf(u8"flex-wrap: wrap; align-content: center", u8"") == "0,45");
      CHECK(UsedAlignmentFlexLocationOf(u8"flex-wrap: wrap; align-content: flex-end", u8"") == "0,90");
      CHECK(UsedAlignmentFlexLocationOf(u8"flex-wrap: wrap; align-content: end", u8"") == "0,90");
      CHECK(UsedAlignmentFlexLocationOf(u8"flex-wrap: wrap; align-content: space-around", u8"") == "0,45");
      CHECK(UsedAlignmentFlexLocationOf(u8"flex-wrap: wrap; align-content: space-between", u8"") == "0,0");
    }
  }

  TEST_CASE("Used alignment: absolutely positioned boxes", "[Css][Align][Layout]")
  {
    SECTION("In their inset-modified containing block")
    {
      CHECK(UsedAlignmentPositionedLocationOf(u8"", u8"") == "0,0");
      CHECK(UsedAlignmentPositionedLocationOf(u8"", u8"justify-self: center") == "40,0");
      CHECK(UsedAlignmentPositionedLocationOf(u8"", u8"justify-self: end; align-self: end") == "80,90");
      CHECK(UsedAlignmentPositionedLocationOf(u8"", u8"justify-self: right") == "80,0");
      CHECK(UsedAlignmentPositionedLocationOf(u8"direction: rtl", u8"justify-self: start") == "80,0");
      // `auto` behaves as `normal`, whatever the container's *-items, outside grid containers.
      CHECK(UsedAlignmentPositionedLocationOf(u8"justify-items: end", u8"") == "0,0");
      // anchor-center without an anchor is center.
      CHECK(UsedAlignmentPositionedLocationOf(u8"", u8"justify-self: anchor-center") == "40,0");
    }

    SECTION("In a grid container, auto takes its *-items")
    {
      auto grid = u8"display: grid; grid-template: 100px / 100px; ";
      utf8_string end {grid};
      end += u8"justify-items: end; align-items: center";
      CHECK(UsedAlignmentLocationOf(utf8_string {u8"position: relative; "} + end, u8"position: absolute")
            == "80,45");
      utf8_string legacy {grid};
      legacy += u8"justify-items: legacy right";
      CHECK(UsedAlignmentLocationOf(utf8_string {u8"position: relative; "} + legacy, u8"position: absolute")
            == "80,0");
    }
  }

  TEST_CASE("Used alignment: block containers' align-content", "[Css][Align][Layout]")
  {
    CHECK(UsedAlignmentLocationOf(u8"", u8"") == "0,0");
    CHECK(UsedAlignmentLocationOf(u8"align-content: center", u8"") == "0,45");
    CHECK(UsedAlignmentLocationOf(u8"align-content: end", u8"") == "0,90");
    CHECK(UsedAlignmentLocationOf(u8"align-content: flex-end", u8"") == "0,90");
    CHECK(UsedAlignmentLocationOf(u8"align-content: start", u8"") == "0,0");
  }
}
