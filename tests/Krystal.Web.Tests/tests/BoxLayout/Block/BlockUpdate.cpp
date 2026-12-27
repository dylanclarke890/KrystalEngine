#include "Krystal.Web/BoxLayout/Block/BlockUpdate.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"

namespace krys::web::layout::tests
{
  namespace
  {
    using css::tests::ResolverFixture;

    constexpr auto UpdateViewport = LayoutSize(400, 300);

    /// @brief A page laid out once, whose blocks are then updated in place.
    struct UpdateFixture
    {
      ResolverFixture Page;
      UniquePtr<BoxTree> Tree;
      BoxFragment Root;
      bool WasUsingBoxLayout;

      explicit UpdateFixture(utf8_string html)
          : Page {krys::move(html)}, WasUsingBoxLayout(Page.Document->GetSettings().UsesBoxLayout)
      {
        // The page's own box layout would take the marks off.
        Page.Document->GetSettings().UsesBoxLayout = false;
        LayOut();
      }

      ~UpdateFixture()
      {
        Page.Document->GetSettings().UsesBoxLayout = WasUsingBoxLayout;
      }

      void LayOut()
      {
        (void)Page.Document->UpdateLayout();
        Root = {};
        Tree = CreateUnique<BoxTree>(BoxTree::Build(*Page.Document));
        Root = LayoutBoxTree(*Tree, UpdateViewport);
        painting::RecordPaintedBounds(Root);
        Tree->KeepFragments(Root);
      }

      static void CheckSame(const BoxFragment &fragment, const BoxFragment &fresh)
      {
        CHECK(fragment.GeneratingBox->GeneratingNode() == fresh.GeneratingBox->GeneratingNode());
        CHECK(fragment.BorderBoxRect == fresh.BorderBoxRect);
        CHECK(fragment.ContentBoxRect == fresh.ContentBoxRect);
        CHECK(fragment.Margin == fresh.Margin);
        CHECK(fragment.ScrollableOverflow == fresh.ScrollableOverflow);
        CHECK(fragment.PaintedBounds == fresh.PaintedBounds);
        CHECK(fragment.HoldsOnlyFlow == fresh.HoldsOnlyFlow);
        CHECK(fragment.HasVerticalScrollbar == fresh.HasVerticalScrollbar);
        CHECK(fragment.Lines.size() == fresh.Lines.size());
        REQUIRE(fragment.Children.size() == fresh.Children.size());
        for (size_t index = 0; index < fragment.Children.size(); ++index)
        {
          CheckSame(fragment.Children[index], fresh.Children[index]);
        }
      }

      /// @brief Updates the element with the id @p id in place, which gives what laying the page out does if
      /// it can be, and otherwise lays the page out from the boxes that leaves.
      bool Update(utf8_stringview id)
      {
        (void)Page.Document->UpdateLayout();
        const auto updates = UpdateBlockInPlace(*Tree, Root, Page.ById(id), UpdateViewport, 1.f);
        if (updates)
        {
          painting::RecordPaintedBounds(Root);
        }
        else
        {
          Tree->SetLastFragments(krys::move(Root));
          Tree = CreateUnique<BoxTree>(BoxTree::Build(*Page.Document, krys::move(Tree)));
          Root = LayoutBoxTree(*Tree, UpdateViewport);
          painting::RecordPaintedBounds(Root);
          Tree->KeepFragments(Root);
        }
        Page.Document->ClearLayoutMarks();
        auto freshTree = BoxTree::Build(*Page.Document);
        auto fresh = LayoutBoxTree(freshTree, UpdateViewport);
        painting::RecordPaintedBounds(fresh);
        CheckSame(Root, fresh);
        return updates;
      }

      bool Style(const char8_t *id, const char8_t *style)
      {
        (void)Page.ById(id).SetAttribute(u8"style", style);
        return Update(id);
      }
    };
  }

  TEST_CASE("BlockUpdate: a block that gets higher moves what's after it", "[Layout][BlockUpdate]")
  {
    UpdateFixture page {
      u8"<!DOCTYPE html><style>p { margin: 5px 0 } .a { overflow: hidden } .b { margin: 9px; padding: 3px; "
      u8"border: 2px solid }</style><body><p>before</p><div class=b><p>above</p><p id=changed>one two</p><p "
      u8"id=last>below</p></div><div style='width: 340px; margin-left: 20px'>wide</div><p>after</p><div "
      u8"style='position: relative'><i style='position: absolute; top: 3px'>placed</i>text</div>"};
    CHECK(page.Style(u8"changed", u8"padding-bottom: 9px"));
    CHECK(page.Style(u8"changed", u8"padding-bottom: 2px; border-top: 3px solid"));
    CHECK(page.Style(u8"last", u8"font-size: 30px; line-height: 2"));
    CHECK(page.Style(u8"changed", u8"box-shadow: 0 90px 9px 20px red; outline: 4px solid"));
    CHECK(page.Style(u8"changed", u8""));
    (void)page.Page.ById(u8"changed").TextContent(u8"three four five");
    CHECK(page.Update(u8"changed"));
    // Its children too.
    CHECK(page.Style(u8"changed", u8"display: flex; gap: 4px"));
    CHECK(page.Style(u8"changed", u8"display: flow-root; overflow: clip"));
  }

  TEST_CASE("BlockUpdate: what does more than move what's after it is laid out again",
            "[Layout][BlockUpdate]")
  {
    UpdateFixture page {
      u8"<!DOCTYPE html><style>p { margin: 5px 0 }</style><body><div id=around><p id=changed>one</p><p "
      u8"id=other>two</p></div><p id=after>three</p>"};
    for (const auto *style :
         {u8"margin-top: 20px", u8"margin-bottom: 20px", u8"display: none", u8"display: inline",
          u8"float: left", u8"position: absolute", u8"position: relative", u8"opacity: 0.5",
          u8"height: 0; margin: 0; overflow: hidden", u8"columns: 2", u8"height: 50%", u8"height: 900px",
          u8"width: 900px"})
    {
      CHECK_FALSE(page.Style(u8"changed", style));
      (void)page.Style(u8"changed", u8"");
      CHECK(page.Style(u8"changed", u8"padding-top: 4px"));
      (void)page.Style(u8"changed", u8"");
    }
    // What's wider than the viewport may have it change its scrollbars, as does what gets higher than it.
    CHECK_FALSE(page.Style(u8"after", u8"width: 900px"));
    CHECK_FALSE(page.Style(u8"after", u8""));
    CHECK_FALSE(page.Style(u8"after", u8"padding-top: 900px"));
    CHECK(page.Style(u8"after", u8"padding-top: 800px"));
    CHECK_FALSE(page.Style(u8"after", u8""));
    for (const auto *style :
         {u8"height: 90px", u8"min-height: 90px", u8"max-height: 20px", u8"display: flex", u8"display: grid",
          u8"columns: 2", u8"overflow: auto", u8"aspect-ratio: 1", u8"float: left", u8"display: inline-block",
          u8"position: absolute", u8"margin-trim: block", u8"display: table-cell"})
    {
      (void)page.Style(u8"around", style);
      CHECK_FALSE(page.Style(u8"changed", u8"padding-top: 7px"));
      (void)page.Style(u8"changed", u8"");
    }
    // Once there's vertical text, nothing is updated in place.
    (void)page.Style(u8"around", u8"");
    CHECK_FALSE(page.Style(u8"after", u8"writing-mode: vertical-rl"));
    CHECK_FALSE(page.Style(u8"changed", u8"padding-top: 7px"));
  }

  TEST_CASE("BlockUpdate: boxes placed by the height of what they're in are placed again",
            "[Layout][BlockUpdate]")
  {
    UpdateFixture page {
      u8"<!DOCTYPE html><style>p { margin: 5px 0 } i { position: absolute }</style><body><div "
      u8"style='position: relative'><p id=inside>one</p><i style='bottom: 0'>bottom</i></div><p "
      u8"id=outside>two</p><div><i>static</i></div>"};
    CHECK_FALSE(page.Style(u8"inside", u8"padding: 6px"));
    // The last one's containing block is the initial one.
    CHECK_FALSE(page.Style(u8"outside", u8"padding: 6px"));
  }
}
