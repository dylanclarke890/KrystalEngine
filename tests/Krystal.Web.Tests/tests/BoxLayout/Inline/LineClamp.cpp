#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"

namespace krys::web::layout::tests
{
  TEST_CASE("BlockLayout: line clamps match the render tree", "[Layout][BlockLayout][css-overflow-4]")
  {
    // A block clamped to its first lines ends with them, through the blocks in it and past those with
    // independent formatting contexts; `max-lines` alone lets the rest overflow.
    CAPTURE(1);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"p { width: 55px; line-clamp: 2 }",
      u8R"html(<p>xx xxx xx xxxx xx xxx</p><p>xx</p><div style="line-clamp: 3; width: 55px"><p style="line-clamp: none">xx xxx xx</p><p style="line-clamp: none">xx xxx xx</p></div>)html"
      u8R"html(<p style="line-clamp: 1 '--'">xx xxx xx</p><div style="line-clamp: 2; width: 55px">xx xxx<div>xx xxx xx</div>after</div>)html"));
    CAPTURE(2);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"div { width: 55px }",
      u8R"html(<div style="max-lines: 2">xx xxx xx xxxx xx</div><div style="line-clamp: 2"><div style="display: )html"
      u8R"html(flow-root">xx xxx xx</div>xx xxx xx</div>)html"
      u8R"html(<div style="line-clamp: 2"><div style="overflow: hidden">xx xxx xx</div>xx xxx xx</div>)html"
      u8R"html(<div style="line-clamp: 2"><div style="container-type: inline-size">xx xxx xx</div>xx xxx xx</div>)html"
      u8R"html(<div style="line-clamp: 3"><div style="line-clamp: 1">xx xxx</div><p>xx xxx xx xxxx</p></div>)html"
      u8R"html(<div style="max-lines: 1"><p style="continue: discard">xx xxx xx</p><p>xx xxx</p></div>)html"
      u8R"html(<div style="line-clamp: 1"><p>xx xxx</p></div><p>xx xxx xx</p>)html"));
    CAPTURE(3);
    CheckBlockLayoutMatchesRenderTree(AhemDocument(
      u8"div { width: 55px } .c { line-clamp: 2; position: relative }",
      u8R"html(<div class=c><div style="float: left">xx xxx xx</div>xx xxx xx</div>)html"
      u8R"html(<div class=c><div style="position: absolute">xx xxx xx</div>xx xxx xx</div>)html"
      u8R"html(<div class=c><div style="contain: layout">xx xxx xx</div>xx xxx xx</div>)html"
      u8R"html(<div class=c><div style="contain: paint">xx xxx xx</div>xx xxx xx</div>)html"
      u8R"html(<div class=c><div style="display: grid"><div>xx xxx xx</div></div>xx xxx xx</div>)html"
      u8R"html(<div class=c><div style="display: grid">xx xxx xx</div>xx xxx xx</div>)html"));
  }

  TEST_CASE("BlockLayout: line clamps count the lines of nested blocks",
            "[Layout][BlockLayout][css-overflow-4]")
  {
    // The lines of the paragraph in the section count towards the clamp, which leaves two for the paragraph
    // after it; the render tree loses them and shows three there (see KNOWN-ISSUES.md).
    ResolverFixture fixture {AhemDocument(
      u8"div { width: 55px }",
      u8R"html(<div style="line-clamp: 3"><section><p>xx</p></section><p>xx xxx xx xxxx xx</p></div>)html")};
    (void)fixture.Document->UpdateLayout();
    auto tree = BoxTree::Build(*fixture.Document);

    CHECK(DumpFragmentTree(LayoutBoxTree(tree, BlockLayoutViewportSize), tree)
          == u8"(initial containing block) at (0,0) size 800x600\n"
             u8"  html at (0,0) size 800x60\n"
             u8"    body at (0,10) size 800x40\n"
             u8"      div at (0,0) size 55x40\n"
             u8"        section at (0,0) size 55x10\n"
             u8"          p at (0,0) size 55x10\n"
             u8"            line at (0,0) size 55x10\n"
             u8"              \"xx\" at (0,0) size 20x10\n"
             u8"        p at (0,20) size 55x20\n"
             u8"          line at (0,0) size 55x10\n"
             u8"            \"xx\" at (0,0) size 20x10\n"
             u8"          line at (0,10) size 55x10\n"
             u8"            \"xxx\" at (0,10) size 30x10\n");
  }
}
