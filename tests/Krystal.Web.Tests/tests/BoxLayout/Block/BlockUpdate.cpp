#include "Krystal.Web/BoxLayout/Block/BlockUpdate.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web/BoxLayout/Fragments/GridFragment.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineContentCache.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineItemCopy.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include <initializer_list>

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
        // Only what changes from here on is marked.
        Page.Document->ClearLayoutMarks();
      }

      static void CheckSame(const BoxFragment &fragment, const BoxFragment &fresh)
      {
        CHECK(fragment.GeneratingBox->GeneratingNode() == fresh.GeneratingBox->GeneratingNode());
        CHECK(fragment.BorderBoxRect == fresh.BorderBoxRect);
        CHECK(fragment.ContentBoxRect == fresh.ContentBoxRect);
        CHECK(fragment.Margin == fresh.Margin);
        CHECK(fragment.RareData().MissingImage == fresh.RareData().MissingImage);
        REQUIRE(!fragment.RareData().Grid == !fresh.RareData().Grid);
        if (fragment.RareData().Grid)
        {
          CHECK(fragment.RareData().Grid->Rows.TrackSizes == fresh.RareData().Grid->Rows.TrackSizes);
          CHECK(fragment.RareData().Grid->Columns.TrackSizes == fresh.RareData().Grid->Columns.TrackSizes);
        }
        CHECK(fragment.ScrollableOverflow == fresh.ScrollableOverflow);
        CHECK(fragment.PaintedBounds == fresh.PaintedBounds);
        CHECK(fragment.HoldsOnlyFlow == fresh.HoldsOnlyFlow);
        CHECK(fragment.HoldsLayers == fresh.HoldsLayers);
        REQUIRE(fragment.RareData().OutOfFlow.has_value() == fresh.RareData().OutOfFlow.has_value());
        if (fragment.RareData().OutOfFlow)
        {
          CHECK(fragment.RareData().OutOfFlow->AreaSize == fresh.RareData().OutOfFlow->AreaSize);
          CHECK(fragment.RareData().OutOfFlow->Distances == fresh.RareData().OutOfFlow->Distances);
        }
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
        // A cell goes with its row.
        const auto *box = Tree->BoxOf(Page.ById(id));
        auto &element = box && box->IsTableCell() ? *Page.ById(id).ParentElement() : Page.ById(id);
        const auto overflowBefore = Root.ScrollableOverflow;
        auto blocks = UpdatedBlocks {};
        auto updates = UpdateBlockInPlace(*Tree, Root, element, UpdateViewport, blocks);
        SettleUpdatedBlocks(*Tree, Root, blocks);
        updates = updates && KeepsScrollbars(Root, overflowBefore, UpdateViewport, 1.f);
        if (!updates)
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

      /// @brief Gives the elements with @p ids @p style, and then updates each in place, or the first box
      /// around it that can be.
      bool UpdateAround(std::initializer_list<const char8_t *> ids, const char8_t *style)
      {
        for (const auto *id : ids)
        {
          (void)Page.ById(id).SetAttribute(u8"style", style);
        }
        (void)Page.Document->UpdateLayout();
        const auto overflowBefore = Root.ScrollableOverflow;
        auto blocks = UpdatedBlocks {};
        for (const auto *id : ids)
        {
          Element *changedIn = nullptr;
          auto isDone = false;
          for (auto *element = &Page.ById(id); element && !isDone; element = element->ParentElement())
          {
            isDone = UpdateBlockInPlace(*Tree, Root, *element, UpdateViewport, blocks, nullptr, &changedIn);
          }
          if (!isDone)
          {
            return false;
          }
        }
        SettleUpdatedBlocks(*Tree, Root, blocks);
        if (!KeepsScrollbars(Root, overflowBefore, UpdateViewport, 1.f))
        {
          return false;
        }
        Page.Document->ClearLayoutMarks();
        auto freshTree = BoxTree::Build(*Page.Document);
        auto fresh = LayoutBoxTree(freshTree, UpdateViewport);
        painting::RecordPaintedBounds(fresh);
        CheckSame(Root, fresh);
        return true;
      }

      /// @brief Gives the elements with @p ids @p style, and then updates each in place.
      bool UpdateAll(std::initializer_list<const char8_t *> ids, const char8_t *style)
      {
        for (const auto *id : ids)
        {
          (void)Page.ById(id).SetAttribute(u8"style", style);
        }
        (void)Page.Document->UpdateLayout();
        const auto overflowBefore = Root.ScrollableOverflow;
        auto blocks = UpdatedBlocks {};
        for (const auto *id : ids)
        {
          if (!UpdateBlockInPlace(*Tree, Root, Page.ById(id), UpdateViewport, blocks))
          {
            return false;
          }
        }
        SettleUpdatedBlocks(*Tree, Root, blocks);
        if (!KeepsScrollbars(Root, overflowBefore, UpdateViewport, 1.f))
        {
          return false;
        }
        Page.Document->ClearLayoutMarks();
        auto freshTree = BoxTree::Build(*Page.Document);
        auto fresh = LayoutBoxTree(freshTree, UpdateViewport);
        painting::RecordPaintedBounds(fresh);
        CheckSame(Root, fresh);
        return true;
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
    CHECK(page.Style(u8"changed", u8"columns: 2"));
    CHECK(page.Style(u8"last", u8"padding-top: 7px"));
  }

  TEST_CASE("BlockUpdate: a block whose lines are kept still holds the layers on them",
            "[Layout][BlockUpdate]")
  {
    UpdateFixture page {u8"<!DOCTYPE html><body><p id=p>one <b style='position: relative'>two</b></p>"};
    auto &block = page.Root.Children.front().Children.front().Children.front();
    REQUIRE(block.GeneratingBox->GeneratingNode() == &page.Page.ById(u8"p"));
    REQUIRE(block.HoldsLayers);
    // As when it's been sized or moved since.
    block.HasPaintedBounds = false;
    painting::RecordPaintedBounds(block);
    CHECK(block.HoldsLayers);
    CHECK_FALSE(block.HoldsOnlyFlow);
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
          u8"height: 0; margin: 0; overflow: hidden", u8"height: 50%", u8"height: 900px", u8"width: 900px"})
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
    for (const auto *style : {u8"min-height: 90px", u8"max-height: 20px", u8"columns: 2", u8"overflow: auto",
                              u8"aspect-ratio: 1", u8"float: left", u8"display: inline-block",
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

  TEST_CASE("BlockUpdate: a grid's row that gets higher moves those after it", "[Layout][BlockUpdate]")
  {
    for (const auto *grid :
         {u8"", u8"gap: 7px 3px; border: 4px solid; padding: 6px", u8"direction: rtl",
          u8"grid-auto-flow: column; grid-template-areas: 'a b' 'c d' 'e f'", u8"align-items: center",
          u8"align-items: end; justify-items: center", u8"grid-template-columns: auto auto auto",
          u8"grid-template-columns: repeat(auto-fit, minmax(90px, 1fr))", u8"overflow: clip"})
    {
      UpdateFixture page {
        u8"<!DOCTYPE html><style>#grid > * { background: teal } p { margin: 3px }</style><body><p>before</p>"
        u8"<div id=grid style='display: grid; grid-template-columns: repeat(3, 1fr); "
        + utf8_string(grid)
        + u8"'><div>one</div><div style='align-self: end'>two<br>two</div><div>three</div><div "
          u8"id=low>four</div><div id=changed><p id=inside>five</p></div><div id=high style='height: "
          u8"50px'>six</div><div style='margin: auto'>seven</div><div id=last>eight</div><div "
          u8"id=ordered style='order: -1'>nine</div></div><p id=after>after</p>"};
      for (const auto *id : {u8"changed", u8"low", u8"last", u8"ordered"})
      {
        const auto order = utf8_string(utf8_stringview(id) == u8"ordered" ? u8"order: -1; " : u8"");
        for (const auto *style :
             {u8"padding-bottom: 80px", u8"padding-top: 9px", u8"align-self: start; margin-top: 60px",
              u8"align-self: center; padding-bottom: 70px", u8"margin: auto 0", u8"border-top: 3px solid",
              u8"line-height: 5", u8""})
        {
          CHECK(page.Style(id, (order + style).c_str()));
        }
      }
      // One with a height of its own isn't kept, so the next change to it is laid out again.
      CHECK(page.Style(u8"changed", u8"min-height: 60px"));
      CHECK_FALSE(page.Style(u8"changed", u8""));
      // What's in an item is updated with it.
      CHECK_FALSE(page.Style(u8"inside", u8"padding-top: 7px"));
      (void)page.Page.ById(u8"inside").SetAttribute(u8"style", u8"padding-top: 90px");
      CHECK(page.Update(u8"changed"));
      CHECK(page.Style(u8"after", u8"padding-top: 5px"));
    }
  }

  TEST_CASE("BlockUpdate: a paragraph's words stay as it gets another width", "[Layout][BlockUpdate]")
  {
    struct Paragraph
    {
      const char8_t *Html;
      bool KeepsWords;
    };

    for (const auto &[html, keepsWords] : std::initializer_list<Paragraph> {
           {u8"Some words that go onto a few lines,<br>and some more after that", true},
           {u8"Some <b>words in bold</b> and <a href=x>a <i>link</i></a> that go onto a few lines", true},
           {u8"Words \u05e9\u05dc\u05d5\u05dd \u05e2\u05d5\u05dc\u05dd of both <b>directions "
            u8"\u05e9\u05dc\u05d5\u05dd</b> on a few lines",
            true},
           {u8"<span style='white-space: pre-wrap'>words  and\ttabs\nand   lines</span> after them", true},
           {u8"Averyveryverylongwordwithoutanyspaces and so<wbr>me<wbr>more<wbr>words", true},
           {u8"Words with <span style='display: inline-block'>something else</span> among them", false},
           {u8"<i style='float: left'>beside</i>Words that go onto a few lines beside that", false}})
    {
      INFO(std::string(reinterpret_cast<const char *>(html)));
      UpdateFixture page {u8"<!DOCTYPE html><style>p { margin: 10px }</style><body><p id=changed>"
                          + utf8_string(html) + u8"</p><p>after</p>"};
      const auto checkText = [&]
      {
        auto freshTree = BoxTree::Build(*page.Page.Document);
        const auto fresh = LayoutBoxTree(freshTree, UpdateViewport);
        CHECK(DumpFragmentTree(page.Root, *page.Tree) == DumpFragmentTree(fresh, freshTree));
      };
      for (const auto *style : {u8"width: 150px", u8"width: 90px", u8"width: 250px; padding: 3px",
                                u8"width: 250px; padding: 5px", u8"width: 120px; text-align: right",
                                u8"width: 130px; font-size: 20px", u8"width: 200px; font-size: 20px",
                                u8"width: 200px; direction: rtl", u8"width: 110px; direction: rtl",
                                u8"width: 110px; white-space: pre", u8"width: 90px; word-break: break-all"})
      {
        INFO(std::string(reinterpret_cast<const char *>(style)));
        // Text that runs out of the page has it all laid out.
        (void)page.Style(u8"changed", style);
        checkText();
      }
      // Those of the last update are there for this one.
      CHECK((page.Style(u8"changed", u8"width: 140px") || !keepsWords));
      CHECK((page.Style(u8"changed", u8"width: 170px") || !keepsWords));
      const auto *words =
        Downcast<ElementBox>(*page.Tree->BoxOf(page.Page.ById(u8"changed"))).ExistingInlineContent();
      CHECK((words && !words->GetInlineItems().IsEmpty()));
      checkText();
      auto copied = InlineContentCache {};
      const auto &box = Downcast<ElementBox>(*page.Tree->BoxOf(page.Page.ById(u8"changed")));
      CopyInlineItems(box, box, copied);
      CHECK(copied.GetInlineItems().IsEmpty() != keepsWords);
    }
  }

  TEST_CASE("BlockUpdate: any number of blocks are updated together", "[Layout][BlockUpdate]")
  {
    size_t updated = 0;
    for (const auto *container :
         {u8"display: block", u8"display: block; padding: 5px; outline: 3px solid", u8"overflow: hidden",
          u8"display: grid; grid-template-columns: 1fr 1fr", u8"display: flex; flex-direction: column",
          u8"display: flex; flex-direction: column-reverse", u8"position: relative; left: 5px"})
    {
      INFO(std::string(reinterpret_cast<const char *>(container)));
      UpdateFixture page {
        u8"<!DOCTYPE html><style>p { margin: 3px } b { display: block; width: 900px }</style><body><p "
        u8"id=a>one"
        u8"</p><div style='"
        + utf8_string(container)
        + u8"'><div style='order: 2'><p id=b>two</p><p>three</p></div><div><p id=c>four</p><b>five</b></div>"
          u8"<div style='order: 1'><p>six</p><p id=d>seven</p></div></div><table><tr><td><p "
          u8"id=e>eight</p><tr><td>nine"
          u8"</table><div><div><p id=f>ten</p></div><p id=g>eleven</p></div><p id=h>twelve</p>"
          u8"<p id=i>thirteen</p><p id=j style='position: relative'>fourteen</p><p>fifteen</p>"};
      for (const auto *style : {u8"padding-top: 9px", u8"padding-bottom: 2px", u8"box-shadow: 0 0 9px", u8""})
      {
        updated += page.UpdateAround({u8"a", u8"b", u8"c", u8"d", u8"e", u8"f", u8"g", u8"h", u8"i"}, style);
        page.LayOut();
        updated += page.UpdateAround({u8"i", u8"h", u8"g", u8"f", u8"e", u8"d", u8"c", u8"b", u8"a"}, style);
        page.LayOut();
      }
    }
    // Each is, rather than the page being laid out again.
    CHECK(updated == 56);
    // None of them needs more than its own block.
    auto html = utf8_string(u8"<!DOCTYPE html><style>p { margin: 3px }</style><body><section>");
    for (auto index = 0; index < 6; ++index)
    {
      html += u8"<div><p id=p" + utf8_string(1, static_cast<char8_t>(u8'0' + index)) + u8">text</p></div>";
    }
    UpdateFixture page {html + u8"</section><p>after</p>"};
    CHECK(page.UpdateAll({u8"p0", u8"p1", u8"p2", u8"p3", u8"p4", u8"p5"}, u8"padding: 7px 0"));
    CHECK(page.UpdateAll({u8"p5", u8"p0", u8"p4", u8"p1"}, u8"padding: 1px 0"));
  }

  TEST_CASE("BlockUpdate: a grid places the items that updates put in it", "[Layout][BlockUpdate]")
  {
    UpdateFixture page {
      u8"<!DOCTYPE html><body><div id=outer><div style='display: grid; grid-template-columns: 1fr 1fr'>"
      u8"<div>one</div><div id=changed>two</div><div><p "
      u8"id=within>three</p></div><div>four</div></div></div>"};
    for (const auto *width : {u8"width: 300px", u8"width: 200px", u8""})
    {
      CHECK(page.Style(u8"changed", u8"padding-top: 9px"));
      (void)page.Style(u8"within", u8"padding-top: 5px");
      (void)page.Style(u8"outer", width);
      CHECK(page.Style(u8"changed", u8""));
      (void)page.Style(u8"within", u8"");
      (void)page.Style(u8"outer", u8"width: 250px");
    }
  }

  TEST_CASE("BlockUpdate: a grid's row that does more than move those after it is laid out again",
            "[Layout][BlockUpdate]")
  {
    const auto html = utf8_string(
      u8"<!DOCTYPE html><body><div id=grid style='display: grid; grid-template-columns: auto 1fr'><div>one"
      u8"</div><div id=beside>two</div><div id=changed>three</div><div>four</div><div>five</div></div>");
    UpdateFixture page {html};
    CHECK(page.Style(u8"changed", u8"padding-top: 9px"));
    // These may change its columns, where it goes, or what it's laid out by.
    for (const auto *style :
         {u8"padding-left: 90px", u8"width: 200px", u8"min-width: 0", u8"margin-right: 5px",
          u8"font-size: 40px", u8"order: 1", u8"grid-column: 2", u8"grid-row: 1 / span 2",
          u8"position: relative", u8"position: absolute", u8"display: none", u8"align-self: baseline",
          u8"height: 50%", u8"overflow: auto"})
    {
      CHECK_FALSE(page.Style(u8"changed", style));
      (void)page.Style(u8"changed", u8"");
      CHECK(page.Style(u8"changed", u8"padding-top: 9px"));
      (void)page.Style(u8"changed", u8"");
    }
    const auto columns = utf8_string(u8"display: grid; grid-template-columns: auto 1fr; ");
    for (const auto *style :
         {u8"height: 300px", u8"min-height: 300px", u8"max-height: 30px", u8"grid-template-rows: 20px 1fr",
          u8"grid-auto-rows: 50px", u8"grid-auto-rows: 1fr", u8"row-gap: 10%", u8"align-items: baseline",
          u8"overflow: auto", u8"margin-trim: block", u8"display: grid-lanes", u8"display: inline-grid",
          u8"float: left", u8"columns: 2; display: block"})
    {
      (void)page.Style(u8"grid", (columns + style).c_str());
      CHECK_FALSE(page.Style(u8"changed", u8"padding-top: 7px"));
      (void)page.Style(u8"changed", u8"");
    }
    (void)page.Style(u8"grid", columns.c_str());
    CHECK(page.Style(u8"changed", u8"padding-top: 7px"));
    // One that spans rows shares its height between them.
    (void)page.Style(u8"beside", u8"grid-row: span 2");
    CHECK_FALSE(page.Style(u8"changed", u8"padding-top: 9px"));
  }

  TEST_CASE("BlockUpdate: a flex container's line or column that gets higher moves what's after it",
            "[Layout][BlockUpdate]")
  {
    for (const auto *flex :
         {u8"flex-direction: column", u8"flex-direction: column; gap: 5px; padding: 6px; border: 3px solid",
          u8"flex-direction: column; align-items: center", u8"flex-direction: column; direction: rtl",
          u8"flex-direction: column; justify-content: space-between", u8"flex-wrap: wrap",
          u8"flex-wrap: wrap; gap: 5px 3px; border: 4px solid", u8"flex-wrap: wrap; direction: rtl",
          u8"flex-wrap: wrap; align-items: center; justify-content: end", u8"flex-flow: row-reverse wrap",
          u8"flex-wrap: wrap; align-content: center", u8"", u8"align-items: end; overflow: clip"})
    {
      INFO(reinterpret_cast<const char *>(flex));
      UpdateFixture page {
        u8"<!DOCTYPE html><style>#flex > * { background: teal; flex: 1 1 auto; width: 90px } p { margin: "
        u8"3px }</style><body><p>before</p><div id=flex style='display: flex; "
        + utf8_string(flex)
        + u8"'><div>one</div><div style='align-self: end'>two<br>two</div><div>three</div><div "
          u8"id=low>four</div><div id=changed><p id=inside>five</p></div><div style='height: "
          u8"50px'>six</div><div style='margin: auto'>seven</div><div id=last>eight</div><div "
          u8"id=ordered style='order: -1'>nine</div></div><p id=after>after</p><div "
          u8"style='height: 900px'></div>"};
      for (const auto *id : {u8"changed", u8"low", u8"last", u8"ordered"})
      {
        const auto order = utf8_string(utf8_stringview(id) == u8"ordered" ? u8"order: -1; " : u8"");
        for (const auto *style : {u8"padding-bottom: 80px", u8"padding-top: 9px", u8"margin-top: 60px",
                                  u8"border-top: 3px solid; margin-bottom: 7px", u8"line-height: 5", u8""})
        {
          INFO(reinterpret_cast<const char *>(style));
          CHECK(page.Style(id, (order + style).c_str()));
        }
      }
      CHECK_FALSE(page.Style(u8"inside", u8"padding-top: 7px"));
      (void)page.Page.ById(u8"inside").SetAttribute(u8"style", u8"padding-top: 90px");
      CHECK(page.Update(u8"changed"));
    }
    // Lines align what's in them by itself.
    UpdateFixture page {u8"<!DOCTYPE html><body><div style='display: flex; flex-wrap: wrap'><div "
                        u8"id=changed style='width: 90px'>one</div><div>two<br>two</div></div>"};
    for (const auto *style :
         {u8"width: 90px; align-self: end", u8"width: 90px; align-self: center; padding-top: 50px",
          u8"width: 90px; margin: auto 0", u8"width: 90px; margin-top: auto", u8"width: 90px"})
    {
      CHECK(page.Style(u8"changed", style));
    }
  }

  TEST_CASE("BlockUpdate: a flex container that does more than move what's after it is laid out again",
            "[Layout][BlockUpdate]")
  {
    for (const auto *direction : {u8"flex-direction: column", u8"flex-wrap: wrap"})
    {
      INFO(reinterpret_cast<const char *>(direction));
      const auto flex = u8"display: flex; " + utf8_string(direction) + u8"; ";
      const auto isColumn = utf8_stringview(direction).contains(u8"column");
      UpdateFixture page {
        u8"<!DOCTYPE html><body><div id=around><div id=flex style='" + flex
        + u8"'><div>one</div><div id=changed>two</div><div>three</div></div></div><p>after</p>"};
      CHECK(page.Style(u8"changed", u8"padding-top: 9px"));
      for (const auto *style :
           {u8"padding-left: 90px", u8"width: 200px", u8"min-width: 200px", u8"margin-left: auto",
            u8"margin-right: 5px", u8"font-size: 40px", u8"order: 1", u8"flex-grow: 1", u8"flex-shrink: 0",
            u8"flex-basis: 70px", u8"flex-basis: 0", u8"position: relative", u8"position: absolute",
            u8"display: none", u8"display: table", u8"overflow: auto", u8"height: 50%", u8"aspect-ratio: 1"})
      {
        INFO(reinterpret_cast<const char *>(style));
        CHECK_FALSE(page.Style(u8"changed", style));
        (void)page.Style(u8"changed", u8"");
        CHECK(page.Style(u8"changed", u8"padding-top: 9px"));
        (void)page.Style(u8"changed", u8"");
      }
      CHECK(page.Style(u8"changed", u8"align-self: center") == !isColumn);
      (void)page.Style(u8"changed", u8"");
      CHECK_FALSE(page.Style(u8"changed", isColumn ? u8"height: 70px" : u8"align-self: baseline"));
      (void)page.Style(u8"changed", u8"");
      for (const auto *style :
           {u8"height: 300px", u8"min-height: 300px", u8"max-height: 30px", u8"overflow: auto",
            u8"margin-trim: block", u8"display: inline-flex", u8"float: left", u8"columns: 2; display: block",
            u8"flex-direction: column-reverse", u8"flex-wrap: wrap-reverse",
            u8"flex-flow: row wrap; align-items: baseline"})
      {
        INFO(reinterpret_cast<const char *>(style));
        (void)page.Style(u8"flex", (flex + style).c_str());
        CHECK_FALSE(page.Style(u8"changed", u8"padding-top: 7px"));
        (void)page.Style(u8"changed", u8"");
      }
    }
  }

  TEST_CASE("BlockUpdate: what's in cards is updated without what's around them", "[Layout][BlockUpdate]")
  {
    for (const auto *row : {u8"display: flex; gap: 10px", u8"display: grid; grid-template-columns: 1fr 1fr"})
    {
      INFO(reinterpret_cast<const char *>(row));
      const auto style = utf8_string(row);
      UpdateFixture page {
        u8"<!DOCTYPE html><style>.card { flex: 1; height: 100px; padding: 5px } p { margin: 4px 0 }</style>"
        u8"<body><div style='width: 700px; height: 10px'></div><div style='position: absolute'>static</div>"
        u8"<div id=row style='"
        + style
        + u8"'><div class=card id=card><p>one</p><p id=changed>two</p><p id=next>three</p></div>"
          u8"<div class=card>four</div></div><p>after</p><div style='height: 400px'></div>"};
      // As high as before, in a page with boxes placed by where they are in it.
      CHECK(page.Style(u8"changed", u8"padding-left: 9px"));
      CHECK(page.Style(u8"changed", u8"text-align: right"));
      CHECK(page.Style(u8"next", u8"padding-left: 9px") == style.contains(u8"flex"));
      CHECK(page.Style(u8"changed", u8"color: red"));
      // Higher, which the card takes up unless something's placed by it.
      CHECK_FALSE(page.Style(u8"changed", u8"padding-top: 30px"));
      (void)page.Style(u8"changed", u8"");
    }
    UpdateFixture page {
      u8"<!DOCTYPE html><style>.card { flex: 1; height: 100px; padding: 5px } p { margin: 4px 0 }</style>"
      u8"<body><div id=row style='display: flex'><div class=card id=card><div id=within><p>one</p><p "
      u8"id=changed>two</p></div><p>three</p></div><div class=card id=other>four</div></div><p>after</p>"
      u8"<div style='height: 400px'></div>"};
    CHECK(page.Style(u8"changed", u8"padding-top: 30px"));
    CHECK(page.Style(u8"changed", u8"padding-top: 90px"));
    CHECK(page.Style(u8"changed", u8""));
    // Wider than its card can be, which the row is laid out by.
    CHECK_FALSE(page.Style(u8"changed", u8"width: 390px"));
    CHECK_FALSE(page.Style(u8"changed", u8""));
    for (const auto *card : {u8"height: auto", u8"height: auto; min-height: 100px", u8"align-self: baseline",
                             u8"align-content: center", u8"overflow: auto", u8"columns: 2", u8"height: 50%",
                             u8"float: left", u8"flex: none", u8"display: flex; flex-direction: column",
                             u8"box-sizing: border-box", u8"position: relative", u8"padding: 5%"})
    {
      INFO(reinterpret_cast<const char *>(card));
      (void)page.Style(u8"card", card);
      // Each is checked against a layout from scratch, however it's updated.
      (void)page.Style(u8"changed", u8"padding-top: 30px");
      (void)page.Style(u8"changed", u8"padding-left: 90px");
      (void)page.Style(u8"within", u8"padding-bottom: 7px");
      (void)page.Style(u8"changed", u8"font-size: 40px");
      (void)page.Style(u8"changed", u8"");
      (void)page.Style(u8"within", u8"");
    }
    (void)page.Style(u8"card", u8"");
    for (const auto *row :
         {u8"display: flex; align-items: baseline", u8"display: flex; flex-direction: column",
          u8"display: flex; flex-direction: column; height: 150px", u8"display: inline-flex",
          u8"display: flex; flex-wrap: wrap", u8"display: flex; height: 80px", u8"display: grid",
          u8"display: grid; grid-template-columns: auto auto; justify-content: start", u8"display: block"})
    {
      INFO(reinterpret_cast<const char *>(row));
      (void)page.Style(u8"row", row);
      (void)page.Style(u8"changed", u8"padding-top: 30px");
      (void)page.Style(u8"changed", u8"padding-left: 90px");
      (void)page.Style(u8"changed", u8"display: inline-block");
      (void)page.Style(u8"changed", u8"");
      (void)page.Style(u8"other", u8"padding-left: 40px");
      (void)page.Style(u8"changed", u8"padding-top: 10px");
      (void)page.Style(u8"other", u8"");
      (void)page.Style(u8"changed", u8"");
    }
  }

  TEST_CASE("BlockUpdate: a row is laid out by itself when its cards change width, with layers in it",
            "[Layout][BlockUpdate]")
  {
    const auto pageWith = [](utf8_string other)
    {
      return u8"<!DOCTYPE html><style>.row { display: flex; gap: 20px } .card { flex: 1; height: 180px; "
             u8"padding: 20px; box-sizing: border-box } .bar { width: 60px; height: 24px; margin: 8px 0 }"
             u8"</style><body><p>before</p><div class=row id=row><div class=card><p>Hover</p><div class=bar "
             u8"id=first></div><div class=bar id=second></div></div><div class=card id=other>"
             + other + u8"</div></div><p>after</p><div style='height: 400px'></div>";
    };
    for (const auto *other :
         {u8"plain", u8"<p style='position: relative; left: 9px'>moved</p>",
          u8"<p style='will-change: transform'>layer</p>",
          u8"<p style='transform: rotate(9deg)'>turned</p><p style='opacity: .5'>faint</p>",
          u8"<p>one <b style='position: relative'>two</b></p>",
          u8"<div style='position: relative; height: 50px'><i style='position: absolute; right: 4px; bottom: "
          u8"3px'>placed</i></div>",
          u8"<div style='overflow: auto; height: 50px; position: relative'><p style='height: 90px; "
          u8"position: relative'>scrolled</p></div>"})
    {
      INFO(reinterpret_cast<const char *>(other));
      UpdateFixture page {pageWith(other)};
      // While it's wide enough, only what's in the card is.
      CHECK(page.UpdateAll({u8"first"}, u8"width: 90px"));
      CHECK(page.UpdateAll({u8"second"}, u8"width: 80px"));
      // Past that it takes room from the other, and both bars ask it for that.
      for (const auto *width : {u8"width: 150px", u8"width: 170px", u8"width: 120px", u8"width: 60px"})
      {
        INFO(reinterpret_cast<const char *>(width));
        CHECK(page.UpdateAround({u8"first", u8"second"}, width));
        CHECK(page.UpdateAll({u8"row"}, u8""));
      }
    }
    {
      // Only the bar's boxes are made again, so what's beside it needn't be such that it can be.
      UpdateFixture page {pageWith(u8"<ul style='list-style: square'><li>one</li><li>two</li></ul>")};
      for (const auto *width : {u8"width: 150px", u8"width: 90px", u8"width: 170px"})
      {
        CHECK(page.UpdateAround({u8"first", u8"second"}, width));
      }
    }
    {
      // What's placed by something on a line has the page laid out.
      UpdateFixture page {pageWith(
        u8"<b style='position: relative'>on <i style='position: absolute; top: 5px'>a line</i></b>")};
      (void)page.UpdateAll({u8"first", u8"second"}, u8"width: 150px");
      (void)page.Update(u8"row");
    }
    // What's placed by something around the row, or in SVG, isn't laid out with it.
    for (const auto *other :
         {u8"<i style='position: absolute; right: 4px'>placed</i>",
          u8"<i style='position: fixed; top: 0'>x</i>", u8"<p style='position: sticky; top: 0'>stuck</p>",
          u8"<svg width=20 height=20><rect width=9 "
          u8"height=9 /></svg>"})
    {
      INFO(reinterpret_cast<const char *>(other));
      UpdateFixture page {pageWith(other)};
      (void)page.UpdateAll({u8"first"}, u8"width: 150px");
      CHECK_FALSE(page.UpdateAll({u8"row"}, u8""));
    }
  }

  TEST_CASE("BlockUpdate: an item beside one with layers is updated if its row stays as high",
            "[Layout][BlockUpdate]")
  {
    for (const auto *container : {u8"display: flex", u8"display: flex; flex-wrap: wrap",
                                  u8"display: grid; grid-template-columns: 1fr 1fr"})
    {
      for (const auto *beside : {u8"filter: blur(2px)", u8"opacity: .5", u8"transform: rotate(4deg)",
                                 u8"position: relative; z-index: 1"})
      {
        INFO(reinterpret_cast<const char *>(container) << " " << reinterpret_cast<const char *>(beside));
        UpdateFixture page {
          u8"<!DOCTYPE html><body><div style='" + utf8_string(container)
          + u8"'><div id=changed style='flex: 1'>one</div><div style='flex: 1; height: 90px'>"
            u8"<p style='"
          + beside + u8"'>two</p></div></div><p>after</p>"};
        for (const auto *style :
             {u8"flex: 1; padding-top: 9px", u8"flex: 1; padding-bottom: 30px", u8"flex: 1"})
        {
          CHECK(page.Style(u8"changed", style));
        }
        CHECK_FALSE(page.Style(u8"changed", u8"flex: 1; padding-top: 120px"));
        CHECK_FALSE(page.Style(u8"changed", u8"flex: 1"));
      }
    }
  }

  namespace
  {
    /// @brief The boxes in @p box, in their order.
    void ListBoxesInUpdate(const ElementBox &box, List<const Box *> &boxes)
    {
      for (const auto *child = box.FirstChild(); child; child = child->NextSibling())
      {
        boxes.push_back(child);
        if (const auto *element = DynamicDowncast<ElementBox>(*child))
        {
          ListBoxesInUpdate(*element, boxes);
        }
      }
    }

    /// @brief Where everything in @p fragment is, and which box each is of.
    void ListRectsInUpdate(const BoxFragment &fragment, List<Pair<const Box *, LayoutRect>> &rects)
    {
      rects.emplace_back(fragment.GeneratingBox.get(), fragment.BorderBoxRect);
      for (const auto &child : fragment.Children)
      {
        ListRectsInUpdate(child, rects);
      }
    }
  }

  TEST_CASE("BlockUpdate: what hasn't changed in a block keeps its boxes, which go back if it isn't updated",
            "[Layout][BlockUpdate]")
  {
    for (
      const utf8_stringview unchanged :
      {u8"<div class=kept>text <b>in it</b></div><p>more</p>",
       u8"<div class=kept style='display: grid'><div style='display: grid'><p>one</p></div><p>two</p></div>",
       u8"<div class=kept style='display: flex'><div style='height: 100%'><p>one</p></div><p>two</p></div>",
       u8"<div><div class=kept><p>one</p><p>two</p></div></div>",
       u8"<div style='display: flow-root'><div class=kept style='float: left'>floats</div><p>beside "
       u8"it</p></div>",
       u8"<table class=kept><tr><td>one<td><p>two</p></table>",
       u8"text <span class=kept style='display: inline-block'><p>in</p></span> and<br>more",
       u8"<div class=kept style='position: relative'><i style='position: absolute; top: "
       u8"3px'>placed</i></div>",
       u8"<div class=kept style='height: 20px; overflow: auto'><p>one</p><p>two</p><p>three</p></div>"})
    {
      INFO(std::string(unchanged.begin(), unchanged.end()));
      UpdateFixture page {
        u8"<!DOCTYPE html><style>body { margin: 0 } p { margin: 4px }</style><body><p>before</p>"
        u8"<div id=block><div id=changed>changes</div>"
        + utf8_string(unchanged) + u8"</div><p id=after>after</p>"};
      auto kept = page.Page.Document->QuerySelector(u8".kept");
      REQUIRE(!kept.HasException());
      auto element = kept.ReleaseValue();
      REQUIRE(element);
      const auto *keptBox = page.Tree->BoxOf(*element);
      REQUIRE(keptBox);
      List<const Box *> inKept;
      ListBoxesInUpdate(Downcast<ElementBox>(*keptBox), inKept);
      const auto checkKept = [&]
      {
        REQUIRE(page.Tree->BoxOf(*element) == keptBox);
        List<const Box *> now;
        ListBoxesInUpdate(Downcast<ElementBox>(*keptBox), now);
        CHECK(now == inKept);
      };

      for (const auto *style : {u8"height: 40px", u8"height: 60px; color: red", u8""})
      {
        (void)page.Page.ById(u8"changed").SetAttribute(u8"style", style);
        CHECK(page.Update(u8"block"));
        checkKept();
      }

      // The block's own margin comes from this one's, so what's around it moves too.
      (void)page.Page.ById(u8"changed").SetAttribute(u8"style", u8"margin-top: 50px");
      (void)page.Page.Document->UpdateLayout();
      List<const Box *> boxes;
      ListBoxesInUpdate(page.Tree->Root(), boxes);
      List<Pair<const Box *, LayoutRect>> rects;
      ListRectsInUpdate(page.Root, rects);
      auto blocks = UpdatedBlocks {};
      CHECK(!UpdateBlockInPlace(*page.Tree, page.Root, page.Page.ById(u8"block"), UpdateViewport, blocks));
      List<const Box *> boxesAfter;
      ListBoxesInUpdate(page.Tree->Root(), boxesAfter);
      CHECK(boxesAfter == boxes);
      List<Pair<const Box *, LayoutRect>> rectsAfter;
      ListRectsInUpdate(page.Root, rectsAfter);
      CHECK(rectsAfter == rects);
      checkKept();

      // The page is then laid out with what went back, and updated as before.
      CHECK_FALSE(page.Update(u8"block"));
      checkKept();
      (void)page.Page.ById(u8"changed").SetAttribute(u8"style", u8"margin-top: 50px; height: 30px");
      CHECK(page.Update(u8"block"));
      checkKept();
    }
  }

  TEST_CASE("BlockUpdate: what's around an updated block scrolls as far as its tracks and alignment go",
            "[Layout][BlockUpdate]")
  {
    for (const auto *container :
         {u8"display: grid; grid-template-columns: 500px",
          u8"display: grid; grid-template-columns: 150px 450px",
          u8"display: grid; grid-template-columns: 500px; justify-content: center",
          u8"display: flex; justify-content: center", u8"display: flex; justify-content: end",
          u8"display: flex; flex-direction: column; align-items: center"})
    {
      const auto style = utf8_string(container);
      INFO(std::string(style.begin(), style.end()));
      UpdateFixture page {
        u8"<!DOCTYPE html><style>body { margin: 0 } .item { flex: none; width: 420px }</style>"
        u8"<body><div style='overflow: auto; width: 200px; padding: 12px; "
        + style
        + u8"'><div class=item><p>before</p><p id=in>in it</p><p>after</p></div></div>"
          u8"<p>after</p>"};
      for (const auto *change : {u8"height: 40px", u8"height: 70px", u8"height: 10px"})
      {
        CHECK(page.UpdateAround({u8"in"}, change));
      }
    }
  }

  TEST_CASE("BlockUpdate: images without a file keep showing their text", "[Layout][BlockUpdate]")
  {
    UpdateFixture page {u8"<!DOCTYPE html><body><p id=changed><img alt='some text'> <input type=image "
                        u8"alt=Go></p><p id=image><img id=inside alt=before></p>"};
    CHECK(page.Style(u8"changed", u8"padding: 5px"));
    CHECK_FALSE(page.Style(u8"changed", u8"margin: 90px"));
    CHECK(page.Style(u8"changed", u8"margin: 90px; padding: 2px"));
    (void)page.Page.ById(u8"inside").SetAttribute(u8"alt", u8"and after");
    CHECK(page.Update(u8"image"));
  }

  TEST_CASE("BlockUpdate: what may have a list item's marker in it is laid out with the item",
            "[Layout][BlockUpdate]")
  {
    UpdateFixture page {u8"<!DOCTYPE html><body><ul><li><p id=empty></p><p id=second>second</p></ul><p "
                        u8"id=after>after</p><div id=item><p id=within>within</p></div>"};
    CHECK(page.Style(u8"after", u8"padding: 5px"));
    CHECK_FALSE(page.Style(u8"second", u8"padding: 5px"));
    // The marker goes in it from the second.
    (void)page.Page.ById(u8"empty").TextContent(u8"text");
    CHECK_FALSE(page.Update(u8"empty"));
    CHECK(page.Style(u8"within", u8"padding: 5px"));
    // Its first block gets one, and loses it.
    for (const auto *style : {u8"display: list-item; margin-left: 30px", u8"", u8"display: list-item"})
    {
      CHECK_FALSE(page.Style(u8"item", style));
    }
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

  TEST_CASE("BlockUpdate: positioned boxes that don't go by a height stay where they are",
            "[Layout][BlockUpdate]")
  {
    const auto page = [](const utf8_string &placed)
    {
      return u8"<!DOCTYPE html><style>p { margin: 5px 0 } #around, #after { position: relative; border: 2px "
             u8"solid } "
             u8"i { width: 40px; height: 20px }</style><body>"
             + placed + u8"<div id=around><p>before</p>" + placed + u8"<p id=changed>one</p>" + placed
             + u8"<p>two</p></div><div>" + placed + u8"<p>three</p></div><div id=after>" + placed
             + u8"<b>four</b></div>" + placed;
    };
    for (const auto *style :
         {u8"position: fixed; top: 0; left: 0", u8"position: fixed; bottom: 4px",
          u8"position: fixed; inset: 0; margin: auto", u8"position: fixed; top: 10%; height: 50%",
          u8"position: absolute; top: 3px; left: 9px", u8"position: absolute; top: -9px; height: auto",
          u8"position: sticky; top: 2px"})
    {
      INFO(reinterpret_cast<const char *>(style));
      UpdateFixture updated {page(u8"<i style='" + utf8_string(style)
                                  + u8"'>placed<b style='position: absolute; top: 2px'>in it</b></i>")};
      CHECK(updated.Style(u8"changed", u8"padding-top: 9px"));
      CHECK(updated.Style(u8"changed", u8"padding-top: 2px"));
      CHECK(updated.Style(u8"changed", u8"color: red"));
      CHECK(updated.Style(u8"changed", u8""));
    }
    for (const auto *style :
         {u8"position: fixed", u8"position: fixed; left: 3px", u8"position: absolute",
          u8"position: absolute; bottom: 0", u8"position: absolute; top: 10%",
          u8"position: absolute; top: 0; height: 50%", u8"position: absolute; top: 0; max-height: 50%",
          u8"position: absolute; top: 0; bottom: 0; height: auto"})
    {
      INFO(reinterpret_cast<const char *>(style));
      UpdateFixture updated {page(u8"<i style='" + utf8_string(style) + u8"'>placed</i>")};
      CHECK_FALSE(updated.Style(u8"changed", u8"padding-top: 9px"));
      CHECK_FALSE(updated.Style(u8"changed", u8"padding-top: 2px"));
    }
    // An item's row moves those after it otherwise.
    UpdateFixture grid {
      u8"<!DOCTYPE html><body><i style='position: fixed; top: 0'>fixed</i><div style='display: grid'><p "
      u8"id=changed>one</p><p>two</p></div>"};
    CHECK(grid.Style(u8"changed", u8"padding-top: 9px"));
    UpdateFixture inGrid {u8"<!DOCTYPE html><body><div style='display: grid'><p id=changed>one</p><p>two<i "
                          u8"style='position: fixed; top: "
                          u8"0'>fixed</i></p></div>"};
    CHECK_FALSE(inGrid.Style(u8"changed", u8"padding-top: 9px"));
  }

  TEST_CASE("BlockUpdate: a table row that gets higher moves what's after it", "[Layout][BlockUpdate]")
  {
    for (const auto *table : {u8"", u8"border-spacing: 5px 9px", u8"direction: rtl", u8"width: 300px",
                              u8"table-layout: fixed; width: 300px", u8"border: 4px solid; padding: 6px"})
    {
      UpdateFixture page {
        u8"<!DOCTYPE html><body><p>before</p><table id=table style='" + utf8_string(table)
        + u8"'><caption>top</caption><caption style='caption-side: bottom'>bottom</caption><tr><td>one<td "
          u8"colspan=2>two<tr id=row><td id=cell>three<td id=middle style='vertical-align: middle'>four "
          u8"four<td id=sized style='height: 30px'>five<tr><td>six<td style='vertical-align: "
          u8"bottom'>seven<br>seven<td>eight<tbody><tr><td>nine<td>ten<td>eleven<tr><td id=other>twelve<td "
          u8"colspan=2 id=spanning><p "
          u8"id=inside>thirteen</p><tr><td>last<td>last<td>last</table><p>after</p>"};
      for (const auto *id : {u8"cell", u8"middle", u8"sized", u8"other", u8"spanning"})
      {
        for (const auto *style :
             {u8"padding-bottom: 20px", u8"height: 60px", u8"vertical-align: top; padding-top: 9px",
              u8"vertical-align: bottom", u8"line-height: 3", u8"background: gold; padding-top: 2px", u8""})
        {
          CHECK(page.Style(id, style));
        }
      }
      CHECK(page.Style(u8"row", u8"height: 90px"));
      CHECK(page.Style(u8"row", u8""));
      // What's in a cell can't be updated by itself, but its row can.
      CHECK_FALSE(page.Style(u8"inside", u8"padding-top: 7px"));
      (void)page.Page.ById(u8"inside").SetAttribute(u8"style", u8"padding-top: 17px");
      // The row it's in is the second in its row group.
      (void)page.Page.ById(u8"spanning").ParentElement()->SetAttribute(u8"id", u8"around");
      CHECK(page.Update(u8"around"));
    }
  }

  TEST_CASE("BlockUpdate: the cells of a table row that haven't changed keep their boxes",
            "[Layout][BlockUpdate]")
  {
    for (const auto *table : {u8"", u8"table-layout: fixed; width: 300px", u8"direction: rtl"})
    {
      UpdateFixture page {
        u8"<!DOCTYPE html><body><table style='" + utf8_string(table)
        + u8"'><tr><td>one<td>two<td>three<tr id=row><td id=cell>four<td id=kept><div "
          u8"style='display: grid'><p id=in>five</p></div><p>six</p><td>seven<tr><td>eight<td>"
          u8"nine<td>ten</table><p>after</p>"};
      const auto *kept = page.Tree->BoxOf(page.Page.ById(u8"kept"));
      const auto *in = page.Tree->BoxOf(page.Page.ById(u8"in"));
      for (const auto *style : {u8"height: 90px", u8"padding-bottom: 7px", u8"vertical-align: bottom", u8""})
      {
        CHECK(page.Style(u8"cell", style));
        CHECK(page.Tree->BoxOf(page.Page.ById(u8"kept")) == kept);
        CHECK(page.Tree->BoxOf(page.Page.ById(u8"in")) == in);
      }
      // Its column gets wider if its table says nothing of that.
      (void)page.Page.ById(u8"cell").SetAttribute(u8"style", u8"padding-right: 30px");
      CHECK(page.Update(u8"cell") == utf8_string(table).contains(u8"fixed"));
      CHECK(page.Tree->BoxOf(page.Page.ById(u8"kept")) == kept);
    }
  }

  TEST_CASE("BlockUpdate: a table row that does more than move what's after it is laid out again",
            "[Layout][BlockUpdate]")
  {
    const auto html = utf8_string(
      u8"<!DOCTYPE html><style>td { padding: 1px }</style><body><table id=table><tbody id=group><tr id=first>"
      u8"<td id=start>one<td>two<tr id=row><td id=cell>three<td>four<tr id=next><td id=beside>five<td>six"
      u8"<tr><td>seven<td>eight</table>");
    UpdateFixture page {html};
    CHECK(page.Style(u8"cell", u8"padding-top: 9px"));
    // The first row's baseline is the table's, and it isn't kept.
    CHECK_FALSE(page.Style(u8"start", u8"padding-top: 9px"));
    // These may change how wide the columns are, or aren't cells.
    for (const auto *style :
         {u8"padding-left: 90px", u8"width: 200px", u8"font-size: 40px", u8"min-width: 90px",
          u8"position: relative", u8"display: block", u8"display: none", u8"writing-mode: vertical-rl"})
    {
      if (utf8_stringview(style) == u8"writing-mode: vertical-rl")
      {
        // Once there's vertical text, nothing is updated in place, so that's last.
        for (const auto *change : {u8"height: 400px", u8"min-height: 400px", u8"border-collapse: collapse",
                                   u8"aspect-ratio: 1", u8"float: left", u8"position: relative"})
        {
          (void)page.Style(u8"table", change);
          const auto updates = page.Style(u8"cell", u8"padding-top: 5px");
          CHECK(updates == (utf8_stringview(change) == u8"position: relative"));
          (void)page.Style(u8"cell", u8"");
        }
        (void)page.Style(u8"table", u8"");
        for (const auto *change : {u8"visibility: collapse", u8"position: relative", u8"display: none"})
        {
          CHECK_FALSE(page.Style(u8"row", change));
          (void)page.Style(u8"row", u8"");
        }
        (void)page.Page.ById(u8"beside").SetAttribute(u8"rowspan", u8"2");
        CHECK_FALSE(page.Update(u8"next"));
        CHECK_FALSE(page.Style(u8"beside", u8"padding-top: 9px"));
      }
      CHECK_FALSE(page.Style(u8"cell", style));
      (void)page.Style(u8"cell", u8"");
    }
  }
}
