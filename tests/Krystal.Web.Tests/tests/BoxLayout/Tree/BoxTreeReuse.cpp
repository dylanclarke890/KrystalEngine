#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/BoxLayout/BlockLayoutTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web/BoxLayout/Block/CachedLayout.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineContentCache.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/DOM/Internals/Iterators/ComposedTreeIterator.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"

/// @brief Records a check only if it fails: there are too many here to record them all.
#define CHECK_IF_WRONG(...)                                                                                  \
  do                                                                                                         \
  {                                                                                                          \
    if (!(__VA_ARGS__))                                                                                      \
    {                                                                                                        \
      CHECK((__VA_ARGS__));                                                                                  \
    }                                                                                                        \
  } while (false)
#define REQUIRE_IF_WRONG(...)                                                                                \
  do                                                                                                         \
  {                                                                                                          \
    if (!(__VA_ARGS__))                                                                                      \
    {                                                                                                        \
      REQUIRE((__VA_ARGS__));                                                                                \
    }                                                                                                        \
  } while (false)

namespace krys::web::layout::tests
{
  namespace
  {
    /// @brief Checks that @p box, in @p tree, and all that's in it is as @p fresh, in @p freshTree, is.
    void CheckSameBoxes(const BoxTree &tree, const Box &box, const BoxTree &freshTree, const Box &fresh)
    {
      REQUIRE_IF_WRONG(box.IsInlineTextBox() == fresh.IsInlineTextBox());
      CHECK_IF_WRONG(tree.GeneratingNode(box) == freshTree.GeneratingNode(fresh));
      CHECK_IF_WRONG(tree.MarkerText(box) == freshTree.MarkerText(fresh));
      CHECK_IF_WRONG(tree.TextOffset(box) == freshTree.TextOffset(fresh));
      CHECK_IF_WRONG(box.IsAnonymous() == fresh.IsAnonymous());
      CHECK_IF_WRONG(box.IsRenderedLegend() == fresh.IsRenderedLegend());
      CHECK_IF_WRONG(box.Style() == fresh.Style());
      // Painting doesn't ask of the root, which isn't in anything.
      CHECK_IF_WRONG(Is<InitialContainingBlock>(box)
                     || painting::EstablishesStackingContext(box)
                          == painting::EstablishesStackingContext(fresh));
      CHECK_IF_WRONG(box.FirstLineStyle() == fresh.FirstLineStyle());
      if (const auto *text = DynamicDowncast<InlineTextBox>(box))
      {
        CHECK_IF_WRONG(text->Content() == Downcast<InlineTextBox>(fresh).Content());
        return;
      }
      const auto *child = Downcast<ElementBox>(box).FirstChild();
      const auto *freshChild = Downcast<ElementBox>(fresh).FirstChild();
      for (; child && freshChild; child = child->NextSibling(), freshChild = freshChild->NextSibling())
      {
        CheckSameBoxes(tree, *child, freshTree, *freshChild);
      }
      CHECK_IF_WRONG(!child);
      CHECK_IF_WRONG(!freshChild);
    }

    /// @brief Checks that @p fragment and what's in it have the margins that @p fresh and what's in it have.
    void ForgetPaintedBounds(BoxFragment &fragment)
    {
      fragment.HasPaintedBounds = false;
      for (auto &line : fragment.Lines)
      {
        line.PaintedBounds = null;
      }
      for (auto &child : fragment.Children)
      {
        ForgetPaintedBounds(child);
      }
    }

    void CheckSamePaintedBounds(const BoxFragment &fragment, const BoxFragment &fresh)
    {
      CHECK_IF_WRONG(fragment.PaintedBounds == fresh.PaintedBounds);
      CHECK_IF_WRONG(fragment.HoldsOnlyFlow == fresh.HoldsOnlyFlow);
      REQUIRE_IF_WRONG(fragment.Lines.size() == fresh.Lines.size());
      for (size_t index = 0; index < fresh.Lines.size(); ++index)
      {
        CHECK_IF_WRONG(fragment.Lines[index].PaintedBounds == fresh.Lines[index].PaintedBounds);
      }
      REQUIRE_IF_WRONG(fragment.Children.size() == fresh.Children.size());
      for (size_t index = 0; index < fresh.Children.size(); ++index)
      {
        CheckSamePaintedBounds(fragment.Children[index], fresh.Children[index]);
      }
    }

    void CheckSameMargins(const BoxFragment &fragment, const BoxFragment &fresh)
    {
      CHECK_IF_WRONG(fragment.Margin == fresh.Margin);
      REQUIRE_IF_WRONG(fragment.Children.size() == fresh.Children.size());
      for (size_t index = 0; index < fresh.Children.size(); ++index)
      {
        CheckSameMargins(fragment.Children[index], fresh.Children[index]);
      }
    }

    size_t CountTaken(const ElementBox &box)
    {
      auto *kept = box.ExistingCachedLayout();
      size_t count = kept && kept->IsTaken;
      for (const auto *child = box.FirstChild(); child; child = child->NextSibling())
      {
        if (const auto *element = DynamicDowncast<ElementBox>(*child))
        {
          count += CountTaken(*element);
        }
      }
      return count;
    }

    /// @brief A page whose boxes are kept from one change to the next.
    struct ReuseFixture
    {
      ResolverFixture Page;
      UniquePtr<BoxTree> Tree;
      /// @brief How many blocks the last layout took from the one before.
      size_t Taken {0};

      bool WasUsingBoxLayout;

      explicit ReuseFixture(utf8_string markup)
          : Page(krys::move(markup)), WasUsingBoxLayout(Page.Document->GetSettings().UsesBoxLayout)
      {
        // The page's own box layout would take the marks off.
        Page.Document->GetSettings().UsesBoxLayout = false;
        (void)Page.Document->UpdateLayout();
        Tree = CreateUnique<BoxTree>(BoxTree::Build(*Page.Document));
        Page.Document->ClearLayoutMarks();
      }

      ~ReuseFixture()
      {
        Page.Document->GetSettings().UsesBoxLayout = WasUsingBoxLayout;
      }

      Element &ElementOf(utf8_stringview id)
      {
        auto element = Page.Document->GetElementById(utf8_string(id));
        REQUIRE(element);
        return *element;
      }

      const Box *BoxOf(utf8_stringview id)
      {
        return Tree->BoxOf(ElementOf(id));
      }

      /// @brief Lays the page out, then builds its boxes again after what's changed, and checks that they're
      /// as they'd be from scratch, laid out too.
      void Rebuild()
      {
        // What laying them out leaves on the boxes mustn't outlast it, but for what's kept on purpose.
        auto root = LayoutBoxTree(*Tree, LayoutSize(800, 600));
        Tree->KeepFragments(root);
        Tree->SetLastFragments(krys::move(root));
        (void)Page.Document->UpdateLayout();
        Tree = CreateUnique<BoxTree>(BoxTree::Build(*Page.Document, krys::move(Tree)));
        Page.Document->ClearLayoutMarks();
        auto fresh = BoxTree::Build(*Page.Document);
        CheckSameBoxes(*Tree, Tree->Root(), fresh, fresh.Root());
        auto laidOut = LayoutBoxTree(*Tree, LayoutSize(800, 600));
        Taken = CountTaken(Tree->Root());
        auto freshlyLaidOut = LayoutBoxTree(fresh, LayoutSize(800, 600));
        CHECK(DumpFragmentTree(laidOut, *Tree) == DumpFragmentTree(freshlyLaidOut, fresh));
        CheckSameMargins(laidOut, freshlyLaidOut);
        CHECK(laidOut.HasVerticalScrollbar == freshlyLaidOut.HasVerticalScrollbar);
        CHECK(laidOut.HasHorizontalScrollbar == freshlyLaidOut.HasHorizontalScrollbar);
        painting::RecordPaintedBounds(laidOut);
        // Some are found while it's laid out, so these are found again from how it came out.
        ForgetPaintedBounds(freshlyLaidOut);
        painting::RecordPaintedBounds(freshlyLaidOut);
        CheckSamePaintedBounds(laidOut, freshlyLaidOut);
        Tree->KeepFragments(laidOut);
        Tree->SetLastFragments(krys::move(laidOut));
        // They've been laid out, and Rebuild lays them out once more.
        Tree = CreateUnique<BoxTree>(BoxTree::Build(*Page.Document, krys::move(Tree)));
      }
    };
  }

  TEST_CASE("BoxTree: what hasn't changed keeps its boxes", "[Layout][BoxTree]")
  {
    ReuseFixture page {u8"<!DOCTYPE html><style>.tall { padding: 9px }</style><body>"
                       u8"<div id=before><p>one <b>two</b></p>\nthree</div>"
                       u8"<div id=around><p id=changed>four</p><p id=beside>five</p></div>"
                       u8"<table><tr id=row><td>six<tr><td id=cell>seven</table>"
                       u8"<span id=inline>eight</span> <img id=image alt=nine><div id=after>ten</div>"};
    const auto *before = page.BoxOf(u8"before");
    const auto *around = page.BoxOf(u8"around");
    const auto *changed = page.BoxOf(u8"changed");
    const auto *beside = page.BoxOf(u8"beside");
    const auto *row = page.BoxOf(u8"row");
    const auto *inlineBox = page.BoxOf(u8"inline");
    const auto *after = page.BoxOf(u8"after");

    auto checkOthersKept = [&]
    {
      CHECK(page.BoxOf(u8"before") == before);
      CHECK(page.BoxOf(u8"beside") == beside);
      CHECK(page.BoxOf(u8"row") == row);
      CHECK(page.BoxOf(u8"inline") == inlineBox);
      CHECK(page.BoxOf(u8"after") == after);
    };

    SECTION("a style")
    {
      (void)page.ElementOf(u8"changed").SetAttribute(u8"class", u8"tall");
      page.Rebuild();
      checkOthersKept();
      CHECK(page.BoxOf(u8"changed") != changed);
      CHECK(page.BoxOf(u8"around") != around);
    }
    SECTION("text")
    {
      (void)Downcast<Text>(*page.ElementOf(u8"changed").FirstChild()).Data(u8"other");
      page.Rebuild();
      checkOthersKept();
      CHECK(page.BoxOf(u8"changed") != changed);
    }
    SECTION("an element taken out")
    {
      (void)page.ElementOf(u8"changed").Remove();
      page.Rebuild();
      checkOthersKept();
    }
    SECTION("an element put in")
    {
      auto added = page.Page.Document->CreateElement(u8"p").ReleaseValue();
      (void)page.ElementOf(u8"around").AppendChild(*added);
      page.Rebuild();
      checkOthersKept();
      CHECK(page.BoxOf(u8"changed") == changed);
    }
    SECTION("a cell in a table")
    {
      (void)page.ElementOf(u8"cell").SetAttribute(u8"class", u8"tall");
      page.Rebuild();
      checkOthersKept();
      CHECK(page.BoxOf(u8"around") == around);
    }
    SECTION("nothing, over and over")
    {
      page.Rebuild();
      page.Rebuild();
      checkOthersKept();
      CHECK(page.BoxOf(u8"around") == around);
    }
  }

  TEST_CASE("BoxTree: what comes after a counter keeps its boxes", "[Layout][BoxTree]")
  {
    ReuseFixture page {
      u8"<!DOCTYPE html><style>.set { counter-reset: c 4 } .add { counter-increment: c } .shows::before { "
      u8"content: counter(c) ' ' counter(list-item) }</style><body><ol><li>one<li>two</ol><div "
      u8"id=after>after<p id=inside>a list</p></div><p id=changed>changed</p><div class=set><p "
      u8"id=within>within</p><p id=adds class=add>adds</p><p id=past>past</p></div><p id=shows "
      u8"class=shows>shows</p><ol start=3><li id=item>three</ol><p id=last class=shows>last</p>"};
    page.Rebuild();
    List<const Box *> kept;
    const auto ids = {u8"after", u8"inside", u8"within", u8"past"};
    for (const auto *id : ids)
    {
      kept.push_back(page.BoxOf(id));
    }
    (void)page.ElementOf(u8"changed").SetAttribute(u8"style", u8"padding: 3px");
    page.Rebuild();
    for (size_t index = 0; index < kept.size(); ++index)
    {
      CHECK(page.BoxOf(std::data(ids)[index]) == kept[index]);
    }
    // Those that show them go by what comes before, which Rebuild checks them against.
    for (const auto *style : {u8"counter-increment: c 5", u8"counter-reset: c 9",
                              u8"counter-set: list-item 7", u8"display: list-item", u8"display: none", u8""})
    {
      for (const auto *id : {u8"after", u8"changed", u8"adds", u8"past"})
      {
        (void)page.ElementOf(id).SetAttribute(u8"style", style);
        page.Rebuild();
      }
    }
  }

  TEST_CASE("BoxTree: text that hasn't changed stays measured", "[Layout][BoxTree]")
  {
    ReuseFixture page {u8"<!DOCTYPE html><body><p id=before>one <b>two</b></p>"
                       u8"<p id=around>three <b id=changed>four</b> <i id=beside>five</i></p>"};
    auto isMeasured = [&](utf8_stringview id)
    {
      const auto &box = Downcast<ElementBox>(*page.BoxOf(id));
      return !box.EnsureInlineContent().GetInlineItems().IsEmpty();
    };
    CHECK_FALSE(isMeasured(u8"before"));
    page.Rebuild();
    CHECK(isMeasured(u8"before"));
    CHECK(isMeasured(u8"around"));

    // The one it's in is made again, and the one beside it is taken from what had it measured.
    (void)page.ElementOf(u8"changed").SetAttribute(u8"style", u8"font-size: 30px");
    (void)LayoutBoxTree(*page.Tree, LayoutSize(800, 600));
    (void)page.Page.Document->UpdateLayout();
    const auto *beside = page.BoxOf(u8"beside");
    page.Tree = CreateUnique<BoxTree>(BoxTree::Build(*page.Page.Document, krys::move(page.Tree)));
    CHECK(page.BoxOf(u8"beside") == beside);
    CHECK(isMeasured(u8"before"));
    CHECK_FALSE(isMeasured(u8"around"));
    page.Rebuild();
    CHECK(isMeasured(u8"around"));
  }

  TEST_CASE("BoxTree: boxes that only need repainting take their new styles", "[Layout][BoxTree]")
  {
    ReuseFixture page {
      u8"<!DOCTYPE html><style>td { border: 1px solid }"
      u8"#plain::before { content: 'x' }</style><body>"
      u8"<div id=plain>one <b>two</b><p>three</p><i style='display: contents'>four</i></div>"
      u8"<div id=flex style='display: flex'>five<p>six</p></div><button id=button>B</button>"
      u8"<table id=separate><tr><td id=cell>seven</table>"
      u8"<table style='border-collapse: collapse'><tr><td id=collapsed>eight</table>"
      u8"<div id=row><label>Name <input value=text></label> <select><option>One<option>Two"
      u8"</select> <input type=checkbox> <button>Save</button></div>"
      u8"<ul><li id=item>nine</ul><i id=contents style='display: contents'>ten</i>"
      u8"<div id=holds-fixed style='position: relative'><p style='position: fixed'>a</p></div>"
      u8"<div id=holds-absolute style='position: relative'>"
      u8"<p style='position: absolute'>b</p></div>"};
    auto restyle = [&](utf8_stringview id, utf8_stringview style)
    {
      auto &element = page.ElementOf(id);
      (void)element.SetAttribute(u8"style", utf8_string(style));
      (void)page.Page.Document->UpdateLayout();
      return page.Tree->Restyle(List<Element *> {&element});
    };
    auto checkFresh = [&]
    {
      auto fresh = BoxTree::Build(*page.Page.Document);
      CheckSameBoxes(*page.Tree, page.Tree->Root(), fresh, fresh.Root());
    };

    // Of what's in it, its text and anonymous boxes are styled by it.
    CHECK(restyle(u8"plain", u8"background: red; outline: 3px solid"));
    checkFresh();
    CHECK(restyle(u8"flex", u8"display: flex; background: red"));
    checkFresh();
    CHECK(restyle(u8"button", u8"background: red"));
    checkFresh();
    CHECK(restyle(u8"cell", u8"border-color: red; color: blue; cursor: wait"));
    checkFresh();

    CHECK(restyle(u8"row", u8"background: red"));
    checkFresh();

    // Whether it's a layer of its own goes by its new style, though its last one's was known.
    CHECK_FALSE(painting::EstablishesStackingContext(*page.BoxOf(u8"row")));
    for (const auto *style : {u8"opacity: 0.5", u8"isolation: isolate", u8"mix-blend-mode: multiply", u8""})
    {
      const auto isLayer = utf8_stringview(style) != u8"";
      if (!restyle(u8"row", style))
      {
        page.Rebuild();
      }
      CHECK(painting::EstablishesStackingContext(*page.BoxOf(u8"row")) == isLayer);
    }

    // The layout has these.
    CHECK_FALSE(restyle(u8"collapsed", u8"border-color: red"));
    CHECK_FALSE(restyle(u8"plain", u8"filter: url(#none)"));
    page.Rebuild();
    CHECK_FALSE(restyle(u8"plain", u8""));
    page.Rebuild();
    // What's fixed is placed by a box while that has a filter or a transform, and what's absolutely
    // positioned while it's positioned too.
    for (const auto &[style, placesFixed] : {Pair {u8"filter: blur(2px)", true}, Pair {u8"", false},
                                             Pair {u8"rotate: 5deg", true}, Pair {u8"z-index: 1", false}})
    {
      INFO(std::string(reinterpret_cast<const char *>(style)));
      CHECK(restyle(u8"plain", style));
      checkFresh();
      const auto positioned = utf8_string(u8"position: relative; ") + style;
      CHECK(restyle(u8"holds-absolute", positioned));
      checkFresh();
      const auto *fixed = page.BoxOf(u8"holds-fixed");
      const auto placedFixed = fixed->IsContainingBlockForFixedPosition();
      CHECK(restyle(u8"holds-fixed", positioned) == (placedFixed == placesFixed));
      page.Rebuild();
    }
    // This it can't yet.
    CHECK_FALSE(restyle(u8"contents", u8"display: contents; text-decoration: underline"));
  }

  TEST_CASE("BoxTree: list items and their markers take their new styles", "[Layout][BoxTree]")
  {
    ReuseFixture page {
      u8"<!DOCTYPE html><style>#inside { list-style-position: inside }"
      u8"#none { list-style: none } #generated::before { content: 'x' }"
      u8"#float b { float: left } #generated::marker { color: green }</style><body><ol>"
      u8"<li>zero<li id=text>one<li id=block><p id=in-block>two</p><li id=inside><p>three</p>"
      u8"<li id=float><b>four</b><table><tr><td>five</table>"
      u8"<li id=outer><ul><li id=inner>six</ul><li id=none>seven<li id=generated>eight"
      u8"<li id=empty><li id=mixed>nine<p>ten</p></ol>"};
    auto markerTexts = [&]
    {
      utf8_string texts;
      auto collect = [&](this auto self, const Box &box) -> void
      {
        texts += page.Tree->MarkerText(box);
        if (const auto *element = DynamicDowncast<ElementBox>(box))
        {
          for (const auto *child = element->FirstChild(); child; child = child->NextSibling())
          {
            self(*child);
          }
        }
      };
      collect(page.Tree->Root());
      return texts;
    };
    const auto numbers = markerTexts();
    CHECK(numbers.contains(u8"10"));

    for (utf8_stringview id : {u8"text", u8"block", u8"in-block", u8"inside", u8"float", u8"outer", u8"inner",
                               u8"none", u8"generated", u8"empty", u8"mixed"})
    {
      INFO(std::string(id.begin(), id.end()));
      const auto *box = page.BoxOf(id);
      auto &element = page.ElementOf(id);
      (void)element.SetAttribute(u8"style", u8"color: red; background: blue");
      (void)page.Page.Document->UpdateLayout();
      // What's in it inherits the colour.
      List<Element *> elements {&element};
      for (auto &node : dom::ComposedTreeDescendants(element))
      {
        if (auto *descendant = DynamicDowncast<Element>(node))
        {
          elements.push_back(descendant);
        }
      }
      CHECK(page.Tree->Restyle(elements));
      CHECK(page.BoxOf(id) == box);
      auto fresh = BoxTree::Build(*page.Page.Document);
      CheckSameBoxes(*page.Tree, page.Tree->Root(), fresh, fresh.Root());
    }
    CHECK(markerTexts() == numbers);
  }

  TEST_CASE("BoxTree: flex and grid items that haven't changed stay laid out", "[Layout][BoxTree]")
  {
    ReuseFixture page {
      u8"<!DOCTYPE html><style>body { margin: 0 } .grid { display: grid; grid-template-columns: 1fr 2fr }"
      u8".flex { display: flex } .narrow { width: 300px } .tall { padding: 20px; font-size: 30px "
      u8"}</style><body>"
      u8"<div id=container class=grid><div id=first>one two three <b>four</b></div>"
      u8"<div id=second><p>five six</p><img alt=x></div><div id=changed>seven</div>"
      u8"<div id=nested class=flex><div id=inner>eight nine</div><div>ten</div></div>"
      u8"<div id=percent><div style='height: 50%'>eleven</div></div></div>"};
    auto keeps = [&](utf8_stringview id)
    {
      return Downcast<ElementBox>(*page.BoxOf(id)).EnsureCachedLayout().LaidOutItem != nullptr;
    };
    page.Rebuild();
    CHECK(keeps(u8"first"));
    // It's as high as the one beside it, which nothing in it depends on: it isn't laid out for that too.
    CHECK_FALSE(Downcast<ElementBox>(*page.BoxOf(u8"first")).EnsureCachedLayout().StretchedItem);
    CHECK(keeps(u8"second"));
    CHECK(keeps(u8"nested"));
    CHECK(keeps(u8"inner"));
    // How high it is matters to it, and is kept with it.
    CHECK(Downcast<ElementBox>(*page.BoxOf(u8"percent")).EnsureCachedLayout().StretchedItem);

    // Each is checked against a layout from scratch.
    SECTION("one item changes")
    {
      (void)page.ElementOf(u8"changed").SetAttribute(u8"class", u8"tall");
      page.Rebuild();
      (void)page.ElementOf(u8"inner").SetAttribute(u8"class", u8"tall");
      page.Rebuild();
      page.ElementOf(u8"first").Remove();
      page.Rebuild();
    }
    SECTION("the container changes around them")
    {
      for (utf8_stringview name : {u8"grid narrow", u8"flex", u8"flex narrow", u8"", u8"grid", u8"narrow"})
      {
        INFO(std::string(name.begin(), name.end()));
        (void)page.ElementOf(u8"container").SetAttribute(u8"class", utf8_string(name));
        page.Rebuild();
      }
    }
    SECTION("what they inherit changes")
    {
      (void)page.ElementOf(u8"container").SetAttribute(u8"style", u8"font-size: 25px; text-align: right");
      page.Rebuild();
      (void)page.ElementOf(u8"container").SetAttribute(u8"style", u8"direction: rtl");
      page.Rebuild();
    }
  }

  TEST_CASE("BoxTree: a grid's items stay where they are until something moves them", "[Layout][BoxTree]")
  {
    for (const utf8_stringview grid :
         {u8"grid-template-columns: 1fr 1fr 1fr", u8"grid-template-columns: repeat(auto-fill, 90px)",
          u8"grid-template-columns: repeat(auto-fit, 90px)", u8"grid-auto-flow: column",
          u8"grid-template-columns: 50px 50px; grid-auto-flow: dense",
          u8"grid-template: 'a b' 'c c' / 1fr 2fr",
          u8"grid-template-columns: repeat(auto-fill, 90px); grid-template-rows: repeat(auto-fill, 30px)"})
    {
      INFO(std::string(grid.begin(), grid.end()));
      const auto style = u8"display: grid; " + utf8_string(grid);
      ReuseFixture page {
        u8"<!DOCTYPE html><body><div id=outer><div id=grid style='" + style
        + u8"'><p id=one>one</p><p id=two style='grid-column: 2'>two</p><p id=three>three</p>"
          u8"<p>four</p><p>five</p></div></div>"};
      page.Rebuild();
      // What's around it leaves its box as it is, and they're where they were unless more or fewer tracks
      // fit.
      const auto *box = page.BoxOf(u8"grid");
      for (const utf8_stringview change :
           {u8"width: 200px", u8"width: 380px", u8"width: 100px", u8"direction: rtl; width: 290px", u8""})
      {
        (void)page.ElementOf(u8"outer").SetAttribute(u8"style", utf8_string(change));
        page.Rebuild();
        CHECK((page.BoxOf(u8"grid") == box || change.contains(u8"rtl") || change.empty()));
        CHECK(Downcast<ElementBox>(*page.BoxOf(u8"grid")).EnsureCachedLayout().Placement);
        box = page.BoxOf(u8"grid");
      }
      // Each is checked against a layout from scratch.
      for (const utf8_stringview change : {u8"width: 200px", u8"width: 380px", u8"height: 200px",
                                           u8"width: 100px; height: 90px", u8"direction: rtl", u8""})
      {
        (void)page.ElementOf(u8"grid").SetAttribute(u8"style", style + u8"; " + utf8_string(change));
        page.Rebuild();
      }
      for (const utf8_stringview change : {u8"order: 3", u8"grid-column: span 2", u8"grid-area: 3 / 2",
                                           u8"grid-area: b", u8"position: absolute", u8"display: none", u8""})
      {
        (void)page.ElementOf(u8"one").SetAttribute(u8"style", utf8_string(change));
        page.Rebuild();
      }
      page.ElementOf(u8"two").Remove();
      page.Rebuild();
    }
  }

  TEST_CASE("BoxTree: a grid in a grid isn't laid out again for the height it has", "[Layout][BoxTree]")
  {
    struct Rows
    {
      utf8_stringview Style;
      bool AreOfContent;
    };

    for (const auto &[style, areOfContent] :
         std::initializer_list<Rows> {{u8"", true},
                                      {u8"row-gap: 5px", true},
                                      {u8"align-content: center", true},
                                      {u8"grid-template-rows: 50% auto", false},
                                      {u8"grid-template-rows: repeat(auto-fill, 20px)", false},
                                      {u8"grid-auto-rows: 25%", false},
                                      {u8"row-gap: 10%", false}})
    {
      INFO(std::string(style.begin(), style.end()));
      ReuseFixture page {
        u8"<!DOCTYPE html><body><div id=outer style='display: grid'><div id=inner style='display: "
        u8"grid; "
        + utf8_string(style) + u8"'><p id=one>one</p><p>two</p></div></div>"};
      page.Rebuild();
      const auto &kept = Downcast<ElementBox>(*page.BoxOf(u8"inner")).EnsureCachedLayout();
      CHECK(kept.LaidOutItem);
      CHECK(!kept.StretchedItem == areOfContent);
      // Each is checked against a layout from scratch.
      for (const utf8_stringview change : {u8"height: 60px", u8"height: 10px", u8"margin: 0", u8""})
      {
        (void)page.ElementOf(u8"one").SetAttribute(u8"style", utf8_string(change));
        page.Rebuild();
      }
      for (const utf8_stringview change : {u8"height: 300px", u8"height: 40px", u8"width: 200px", u8""})
      {
        (void)page.ElementOf(u8"outer").SetAttribute(u8"style", u8"display: grid; " + utf8_string(change));
        page.Rebuild();
      }
    }
  }

  TEST_CASE("BoxTree: items with percentage heights stay laid out until what those are of changes",
            "[Layout][BoxTree]")
  {
    for (const utf8_stringview item :
         {u8"height: 100%", u8"height: 50%", u8"min-height: 40%", u8"max-height: 30%; overflow: hidden",
          u8"height: 100%; display: flex; flex-direction: column", u8"height: 100%; display: grid"})
    {
      for (const utf8_stringview container :
           {u8"display: flex", u8"display: flex; align-items: start",
            u8"display: flex; flex-direction: column", u8"display: grid; grid-template-columns: 1fr 100px"})
      {
        const auto style = utf8_string(container);
        INFO(std::string(item.begin(), item.end()) << " in " << std::string(style.begin(), style.end()));
        ReuseFixture page {
          u8"<!DOCTYPE html><style>body { margin: 0 }</style><body><div id=container style='" + style
          + u8"; height: 200px'><div id=item style='" + utf8_string(item)
          + u8"'><p>one</p><p style='height: 25%'>two</p></div><div id=other>three</div></div>"};
        page.Rebuild();
        // Each is checked against a layout from scratch.
        for (const utf8_stringview change : {u8"width: 5px", u8"width: 9px", u8"height: 260px", u8""})
        {
          (void)page.ElementOf(u8"other").SetAttribute(u8"style", utf8_string(change));
          page.Rebuild();
        }
        for (const utf8_stringview change :
             {u8"height: 320px", u8"", u8"height: 90px", u8"height: 90px; width: 300px", u8"height: 200px"})
        {
          (void)page.ElementOf(u8"container").SetAttribute(u8"style", style + u8"; " + utf8_string(change));
          page.Rebuild();
        }
      }
    }
  }

  TEST_CASE("BoxTree: items as wide in a container of another width stay laid out", "[Layout][BoxTree]")
  {
    for (const utf8_stringview container : {u8"display: flex", u8"display: flex; flex-wrap: wrap",
                                            u8"display: flex; align-items: center; justify-content: end",
                                            u8"display: grid; grid-template-columns: 100px 120px 100px",
                                            u8"display: grid; grid-template-columns: 1fr 1fr 1fr"})
    {
      for (const utf8_stringview item :
           {u8"", u8"margin: auto", u8"padding: 5%", u8"margin-left: calc(10px + 1%)"})
      {
        const auto style = utf8_string(container);
        const auto items = utf8_string(u8"<div class=item>one two three <i>four</i></div>");
        ReuseFixture page {
          u8"<!DOCTYPE html><style>body { height: 2000px } .item { flex: none; width: 100px; "
          + utf8_string(item) + u8" }</style><body><div id=container style='" + style + u8"; width: 700px'>"
          + items + items + items + u8"</div>"};
        page.Rebuild();
        page.Taken = 0;
        (void)page.ElementOf(u8"container").SetAttribute(u8"style", style + u8"; width: 640px");
        page.Rebuild();
        // Columns with widths stay as wide, which is what the items' percentages are of.
        const auto isKept = !item.contains(u8'%') || container.contains(u8"120px");
        CHECK((page.Taken >= 3) == isKept);
        (void)page.ElementOf(u8"container").SetAttribute(u8"style", style + u8"; width: 450px");
        page.Rebuild();
      }
    }
  }

  TEST_CASE("BoxTree: items with heights of their own stay laid out", "[Layout][BoxTree]")
  {
    // What a card's height settles, and what it doesn't.
    struct Content
    {
      utf8_stringview Markup;
      bool IsKept;
    };

    for (const auto &[markup, isKept] : std::initializer_list<Content> {
           {u8"plain text", true},
           {u8"<div style='height: 50%'>half</div>", true},
           {u8"<div style='height: 100%; display: grid; grid-template-columns: 1fr "
            u8"1fr'><i>one</i><i>two</i><i>three</i></div>",
            true},
           {u8"<div style='height: 100%; overflow: auto'><p>one</p><p>two</p><p>three</p><p>four</p></div>",
            true},
           {u8"<div style='aspect-ratio: 2; height: 50%; background: red'></div>", true},
           {u8"<div style='display: flex; flex-direction: column; height: 100%'><div style='flex: "
            u8"1'>one</div><div style='height: 20px; flex: 1'><p style='height: 50%'>two</p></div></div>",
            true},
           {u8"<div style='display: flex; flex-wrap: wrap; height: 90%'><i>one</i><i>two</i></div>", true},
           {u8"<p>x <math><mfrac><mi>a</mi><msqrt><mi>b</mi></msqrt></mfrac><mo>(</mo></math></p>", true},
           {u8"<textarea style='height: 50%'>text</textarea>", true},
           {u8"<div style='position: relative; top: 10%'>moved</div>", false},
           {u8"<div style='position: absolute; bottom: 0'>placed</div>", false},
           {u8"<div style='columns: 2'>one two three four</div>", true},
           {u8"<table><tr><td>cell</table>", true},
           {u8"<div style='position: relative; height: 50%'><i style='position: absolute; top: 5px; "
            u8"bottom: 0'>placed</i></div>",
            true},
           {u8"<div>text <span style='position: relative'>in <i style='position: absolute; bottom: 0'>"
            u8"placed</i></span></div>",
            false},
         })
    {
      for (const auto *container :
           {u8"display: flex", u8"display: flex; align-items: center; height: 200px",
            u8"display: grid; grid-template-columns: 1fr 1fr", u8"display: flex; flex-wrap: wrap",
            u8"display: flex; flex-direction: column",
            u8"display: flex; flex-direction: column; height: 90px"})
      {
        const auto style = utf8_string(container);
        INFO(std::string(markup.begin(), markup.end()) << " in " << std::string(style.begin(), style.end()));
        ReuseFixture page {u8"<!DOCTYPE html><style>body { margin: 0 } p { margin: 3px }"
                           u8".card { flex: 1; height: 80px; padding: 5px; box-sizing: border-box }</style>"
                           u8"<body><div id=container style='"
                           + style + u8"'><div class=card id=card>" + utf8_string(markup)
                           + u8"</div><div class=card id=other>other</div></div><p id=after>after</p>"};
        page.Rebuild();
        page.Rebuild();
        if (!style.contains(u8"column;") && !style.ends_with(u8"column"))
        {
          CHECK((Downcast<ElementBox>(*page.BoxOf(u8"card")).EnsureCachedLayout().LaidOutItem != nullptr)
                == isKept);
        }
        for (const auto *change : {u8"height: 120px", u8"height: 50%", u8"min-height: 90px", u8"height: auto",
                                   u8"width: 200px", u8"flex: none", u8"max-height: 40px", u8""})
        {
          (void)page.ElementOf(u8"card").SetAttribute(u8"style", change);
          page.Rebuild();
          (void)page.ElementOf(u8"other").SetAttribute(u8"style", change);
          page.Rebuild();
        }
        for (const auto *change : {u8"height: 300px", u8"width: 250px", u8"align-items: stretch"})
        {
          (void)page.ElementOf(u8"container").SetAttribute(u8"style", style + u8";" + change);
          page.Rebuild();
        }
      }
    }
  }

  TEST_CASE("BoxTree: items that hold what's positioned in them stay laid out", "[Layout][BoxTree]")
  {
    struct Content
    {
      utf8_stringview Markup;
      bool IsKept;
    };

    for (
      const auto &[markup, isKept] : std::initializer_list<Content> {
        {u8"<div class=in style='position: relative'>text<i style='position: absolute; right: 0; bottom: "
         u8"0'>placed</i></div>",
         true},
        {u8"<div class=in style='position: relative'>text<i style='position: absolute; inset: 0'></i><b "
         u8"style='position: absolute; height: 50%'>half</b></div>",
         true},
        {u8"<div class=in style='position: relative'><div>text<i style='position: absolute; width: 50%'>"
         u8"where it would be</i></div></div>",
         true},
        {u8"<div class=in style='position: relative'><div style='position: absolute'>one<i "
         u8"style='position: absolute; bottom: 0'>two</i></div></div>",
         true},
        {u8"<div class=in style='position: relative; display: flex; align-items: end'>one<i "
         u8"style='position: absolute'>two</i></div>",
         true},
        {u8"<div class=in style='position: relative; display: grid; grid-template-columns: 1fr 1fr'><b>one"
         u8"</b><i style='position: absolute; grid-column: 2; inset: 2px'>two</i></div>",
         true},
        {u8"<div class=in style='position: relative; max-height: 30px; overflow: auto'><i "
         u8"style='position: absolute; top: 90px'>placed</i></div>",
         true},
        {u8"<p class=in style='position: relative; top: 4px'>moved</p>", true},
        {u8"<table class=in><tr><td style='height: 50%'>one<td>two<br>three</table>", true},
        {u8"<table class=in style='position: relative'><tr><td>one<td style='position: relative'>two<i "
         u8"style='position: absolute; bottom: 0'>placed</i></table>",
         true},
        {u8"<div class=in style='display: grid; grid-template-columns: 1fr 1fr'><i>one</i><i>two</i></div>",
         true},
        {u8"<p>text <span class=in style='display: inline-block; position: relative'>in<i "
         u8"style='position: absolute; bottom: 0'>placed</i></span></p>",
         true},
        {u8"<i class=in style='position: absolute; bottom: 0'>placed</i>text", false},
        {u8"<div style='position: relative'><i class=in style='position: fixed; bottom: 0'>fixed</i></div>",
         false},
        {u8"<div class=in style='position: relative; top: 10%'>moved</div>", false},
        {u8"<div class=in style='position: sticky; top: 0'>sticks</div>", true},
        {u8"<div style='height: 50%'><i class=in>half</i></div>", true},
      })
    {
      for (const auto *container :
           {u8"display: flex", u8"display: flex; align-items: center; height: 200px",
            u8"display: grid; grid-template-columns: 1fr 1fr", u8"display: flex; flex-direction: column",
            u8"display: flex; position: relative; width: 300px"})
      {
        const auto style = utf8_string(container);
        INFO(std::string(markup.begin(), markup.end()) << " in " << std::string(style.begin(), style.end()));
        ReuseFixture page {
          u8"<!DOCTYPE html><style>body { margin: 0 } p { margin: 3px } .card { flex: 1 1 0; padding: 5px }"
          u8"</style><body><div id=container style='"
          + style + u8"'><div class=card id=card>" + utf8_string(markup)
          + u8"</div><div class=card id=other>other<br>text</div></div><p id=after>after</p>"};
        page.Rebuild();
        page.Rebuild();
        if (!style.ends_with(u8"column"))
        {
          const auto &kept = Downcast<ElementBox>(*page.BoxOf(u8"card")).EnsureCachedLayout();
          CHECK((kept.LaidOutItem || kept.StretchedItem) == isKept);
        }
        for (const auto *change : {u8"font-size: 24px", u8"height: 120px", u8"position: relative",
                                   u8"width: 200px", u8"flex: none", u8"max-height: 40px", u8""})
        {
          for (const auto *id : {u8"other", u8"card", u8"after"})
          {
            (void)page.ElementOf(id).SetAttribute(u8"style", change);
            page.Rebuild();
          }
        }
        for (const auto *change : {u8"height: 300px", u8"width: 250px", u8"position: relative; top: 9px",
                                   u8"align-items: stretch"})
        {
          (void)page.ElementOf(u8"container").SetAttribute(u8"style", style + u8";" + change);
          page.Rebuild();
        }
        auto in = page.Page.Document->QuerySelector(u8".in");
        REQUIRE(!in.HasException());
        auto element = in.ReleaseValue();
        REQUIRE(element);
        const auto was = element->GetAttribute(u8"style").value_or(DOMString {});
        for (const auto *change : {u8"position: static", u8"height: 70px", u8"margin: 9px", u8""})
        {
          (void)element->SetAttribute(u8"style", was + u8";" + change);
          page.Rebuild();
        }
      }
    }
  }

  TEST_CASE("BoxTree: formulas and inline blocks are kept at any width that they fit in", "[Layout][BoxTree]")
  {
    struct Content
    {
      utf8_stringview Markup;
      bool IsKept;
    };

    for (
      const auto &[markup, isKept] : std::initializer_list<Content> {
        {u8"<math display=block id=math><mi id=in>x</mi><mo>=</mo><mfrac><mi>a</mi><msqrt><mi>b</mi></msqrt>"
         u8"</mfrac></math>",
         true},
        {u8"<p>text <math id=math><mo>(</mo><mfrac id=in><mi>a</mi><mi>b</mi></mfrac><mo>)</mo></math> "
         u8"text</p>",
         true},
        {u8"<math display=block id=math style='padding: 0 5%'><mrow><mo>[</mo><mtable id=in><mtr><mtd><mn>1"
         u8"</mn></mtd><mtd><mn>2</mn></mtd></mtr></mtable><mo>]</mo></mrow></math>",
         true},
        {u8"<math display=block id=math><mi id=in style='padding-left: 10%'>x</mi><mo>=</mo></math>", false},
        {u8"<math display=block id=math><mi id=in style='position: relative; top: 2px'>x</mi></math>", false},
        {u8"<math id=math display=block dir=rtl><mi id=in>x</mi><mo>+</mo><mtext>words to wrap</mtext>"
         u8"</math>",
         true},
      })
    {
      INFO(std::string(markup.begin(), markup.end()));
      ReuseFixture page {u8"<!DOCTYPE html><style>body { margin: 0 }</style><body><div id=around>"
                         + utf8_string(markup)
                         + u8"<p><span id=inline style='display: inline-block'>one two <b>three</b></span> "
                           u8"<button>four <i>five</i></button><input value=six></p></div><p>after</p>"};
      page.Rebuild();
      const auto formula = [&]
      {
        const auto *kept = Downcast<ElementBox>(*page.BoxOf(u8"math")).ExistingCachedLayout();
        return kept ? kept->LaidOutFormula.get() : nullptr;
      };
      CHECK((formula() != nullptr) == isKept);
      const auto *before = formula();
      // Down to where they don't fit, and back.
      for (const auto *width : {u8"width: 500px", u8"width: 333.3px", u8"width: 90px", u8"width: 20px",
                                u8"width: 600px; text-align: right", u8"width: 401px; direction: rtl", u8""})
      {
        (void)page.ElementOf(u8"around").SetAttribute(u8"style", width);
        page.Rebuild();
        if (width == utf8_stringview(u8"width: 500px"))
        {
          CHECK(formula() == before);
        }
      }
      for (const auto *id : {u8"in", u8"math", u8"inline"})
      {
        for (const auto *style : {u8"font-size: 30px", u8"padding: 4px", u8"margin: 0 3px", u8"width: 50%",
                                  u8"max-width: 30px", u8"display: none", u8""})
        {
          (void)page.ElementOf(id).SetAttribute(u8"style", style);
          page.Rebuild();
        }
      }
    }
  }

  TEST_CASE("BoxTree: the viewport's scrollbars come out the same after another layout", "[Layout][BoxTree]")
  {
    ReuseFixture page {u8"<!DOCTYPE html><style>body { margin: 0 }</style><body><div id=wide "
                       u8"style='width: 900px; height: 900px'></div><p id=text>text</p>"};
    // Around where each starts to be needed, the viewport being 800 by 600.
    for (const auto *size :
         {u8"width: 900px; height: 900px", u8"width: 790px; height: 900px", u8"width: 800px; height: 900px",
          u8"width: 900px; height: 900px", u8"width: 900px; height: 100px", u8"width: 900px; height: 900px",
          u8"width: 900px; height: 545px", u8"width: 900px; height: 900px", u8"width: 790px; height: 545px",
          u8"width: 900px; height: 900px", u8"width: 800px; height: 540px", u8"width: 900px; height: 900px",
          u8"width: 100%; height: 100vh", u8"width: 900px; height: 900px", u8"width: 100vw; height: 100%"})
    {
      INFO(reinterpret_cast<const char *>(size));
      (void)page.ElementOf(u8"wide").SetAttribute(u8"style", size);
      page.Rebuild();
      page.Rebuild();
    }
  }

  TEST_CASE("BoxTree: scroll containers are as wide after another layout with both scrollbars",
            "[Layout][BoxTree]")
  {
    ReuseFixture page {
      u8"<!DOCTYPE html><style>body { margin: 0 } .row { display: flex } .list { height: 50px; overflow: "
      u8"auto "
      u8"}</style><body><div style='width: 900px; height: 900px'></div><div class=row><div><div class=list>"
      u8"<h4 style='position: sticky; top: 0'>Head</h4><p>item one</p><p>item two</p></div></div>"
      u8"<div style='flex: 1 0 780px'>wide</div></div><p id=text>text</p>"};
    for (const auto *style : {u8"color: red", u8"height: 90px", u8"display: none", u8""})
    {
      INFO(reinterpret_cast<const char *>(style));
      (void)page.ElementOf(u8"text").SetAttribute(u8"style", style);
      page.Rebuild();
      page.Rebuild();
    }
  }

  TEST_CASE("BoxTree: blocks that haven't changed stay laid out", "[Layout][BoxTree]")
  {
    ReuseFixture page {
      u8"<!DOCTYPE html><style>body { margin: 0 } .tall { padding: 20px; font-size: 30px }"
      u8".float { float: left; width: 100px; height: 50px } .narrow { width: 300px }</style><body>"
      u8"<div id=around><p id=first>one two three <b>four</b></p><p id=second>five</p>"
      u8"<div id=nested><p>six</p><div><p id=inner>seven</p><p>eight</p></div></div></div>"
      u8"<div id=margins><p style='margin: 30px 0 -10px'></p></div><p id=changed>nine</p>"
      u8"<div id=last style='overflow: hidden'><p>ten</p></div>"};
    page.Rebuild();
    CHECK(page.Taken > 0);

    SECTION("a block changes")
    {
      (void)page.ElementOf(u8"changed").SetAttribute(u8"class", u8"tall");
      page.Rebuild();
      // Those before it, whole.
      CHECK(page.Taken >= 2);
      (void)page.ElementOf(u8"inner").SetAttribute(u8"class", u8"tall");
      page.Rebuild();
      CHECK(page.Taken >= 5);
      page.ElementOf(u8"first").Remove();
      page.Rebuild();
      CHECK(page.Taken >= 3);
      page.Rebuild();
      CHECK(page.Taken > 0);
    }
    SECTION("the width changes")
    {
      (void)page.ElementOf(u8"around").SetAttribute(u8"class", u8"narrow");
      page.Rebuild();
      (void)page.ElementOf(u8"around").SetAttribute(u8"class", u8"");
      page.Rebuild();
    }
    SECTION("a float comes and goes")
    {
      (void)page.ElementOf(u8"first").SetAttribute(u8"class", u8"float");
      page.Rebuild();
      page.Rebuild();
      (void)page.ElementOf(u8"first").SetAttribute(u8"class", u8"");
      page.Rebuild();
    }
    SECTION("what they're in changes")
    {
      for (utf8_stringview style :
           {u8"margin-trim: block", u8"columns: 2", u8"display: flex", u8"line-clamp: 2",
            u8"writing-mode: vertical-rl", u8"overflow: auto; height: 60px", u8"",
            u8"position: relative; top: 5px", u8"padding-top: 1px", u8""})
      {
        INFO(std::string(style.begin(), style.end()));
        (void)page.ElementOf(u8"around").SetAttribute(u8"style", utf8_string(style));
        page.Rebuild();
        (void)page.ElementOf(u8"changed").SetAttribute(u8"style", utf8_string(style));
        page.Rebuild();
      }
    }
  }

  TEST_CASE("BoxTree: what's in blocks that are only measured keeps its margins", "[Layout][BoxTree]")
  {
    // Floats are measured to be shrunk to fit, before the blocks in them are laid out or taken.
    ReuseFixture page {
      u8"<!DOCTYPE html><style>.float { float: left } p { margin: 1em 5% }</style><body>"
      u8"<div class=float><div id=around><p>one</p><p>two</p></div><p id=changed>three</p></div>"
      u8"<div style='display: flex'><div><div><p>four</p></div></div><div id=item>five</div></div>"
      u8"<div style='width: 50%'><p style='margin: auto; width: 50px'>six</p></div>"};
    page.Rebuild();
    for (const auto *id : {u8"changed", u8"item"})
    {
      for (const auto *style : {u8"padding: 3px", u8"color: red; padding: 1px"})
      {
        (void)page.ElementOf(id).SetAttribute(u8"style", style);
        page.Rebuild();
      }
    }
  }

  TEST_CASE("BoxTree: table cells that haven't changed stay laid out", "[Layout][BoxTree]")
  {
    for (const auto *table : {u8"", u8"border-collapse: collapse", u8"table-layout: fixed; width: 300px",
                              u8"height: 300px", u8"direction: rtl; width: 50%"})
    {
      auto style = utf8_string(table);
      ReuseFixture page {
        u8"<!DOCTYPE html><style>td { border: 1px solid; padding: 2% 3px } p { margin: 5px }</style><body>"
        u8"<table id=table style='"
        + style
        + u8"'><caption>caption</caption>"
          u8"<tr id=row><td id=changed>one<td><p>two</p><p>three</p><td rowspan=2 style='vertical-align: "
          u8"bottom'>four"
          u8"<tr><td colspan=2 id=wide>five six seven<tr><td style='vertical-align: top'>eight<td><td>"
          u8"<div style='height: 50%'>nine</div><tr><td style='height: 40px'>ten<td id=last>eleven</table>"};
      page.Rebuild();
      for (const auto *id : {u8"changed", u8"wide", u8"table"})
      {
        for (const auto *change : {u8"border: 6px solid", u8"width: 200px", u8"vertical-align: middle", u8""})
        {
          (void)page.ElementOf(id).SetAttribute(
            u8"style", id == utf8_stringview(u8"table") ? style + u8";" + change : utf8_string(change));
          page.Rebuild();
        }
      }
    }
  }

  TEST_CASE("BoxTree: flex and grid items that haven't changed are moved", "[Layout][BoxTree]")
  {
    for (const auto *container :
         {u8"display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 5px",
          u8"display: grid; align-items: start", u8"display: flex", u8"display: flex; flex-direction: column",
          u8"display: flex; flex-wrap: wrap", u8"display: grid; writing-mode: vertical-rl",
          u8"display: inline-grid", u8"display: grid; grid-lanes: normal"})
    {
      const auto style = utf8_string(container);
      const auto items =
        utf8_string(u8"<div>one<p>two</p></div><div><div style='display: "
                    u8"flex'><div>three</div><div>four<br>five</div></div></div>"
                    u8"<div><div style='display: grid; grid-template-columns: auto "
                    u8"auto'><div><p>six</p></div><div>seven</div>"
                    u8"</div></div><div style='float: left'>eight</div><div style='height: 40px'>nine</div>");
      ReuseFixture page {u8"<!DOCTYPE html><style>p { margin: 3px } body { height: 2000px }</style><body><p "
                         u8"id=before>before</p><div "
                         u8"id=container style='"
                         + style + u8"'>" + items + u8"<div id=item>ten <span id=inner>eleven</span></div>"
                         + items + u8"</div>"};
      page.Rebuild();
      if (style == u8"display: grid; align-items: start")
      {
        (void)page.ElementOf(u8"item").SetAttribute(u8"style", u8"padding-bottom: 20px");
        page.Rebuild();
        CHECK(page.Taken >= 6);
      }
      for (const auto *change : {u8"width: 300px", u8"height: 700px", u8"direction: rtl", u8""})
      {
        (void)page.ElementOf(u8"container").SetAttribute(u8"style", style + u8";" + change);
        page.Rebuild();
      }
      for (const auto *id : {u8"item", u8"inner"})
      {
        for (const auto *change : {u8"height: 150px", u8"display: none", u8""})
        {
          (void)page.ElementOf(id).SetAttribute(u8"style", change);
          page.Rebuild();
        }
      }
    }
  }

  TEST_CASE("BoxTree: table rows that haven't changed stay laid out", "[Layout][BoxTree]")
  {
    for (const auto *table :
         {u8"", u8"border-collapse: collapse", u8"direction: rtl", u8"table-layout: fixed; width: 90%"})
    {
      const auto style = utf8_string(table);
      auto rows = utf8_string {};
      for (auto index = 0; index < 3; ++index)
      {
        rows += u8"<tr><td>one<td style='vertical-align: bottom'>two<br>three<td><p>four</p>";
      }
      ReuseFixture page {u8"<!DOCTYPE html><style>p { margin: 3px } body { height: 2000px }</style><body><p "
                         u8"id=before>before</p><table id=table style='"
                         + style + u8"'>" + rows + u8"<tr id=row><td id=cell>five<td>six<td>seven" + rows
                         + u8"<tr><td rowspan=2>eight<td>nine<td>ten<tr><td id=spanned>eleven<td>twelve"
                         + rows + u8"</table>"};
      page.Rebuild();
      const auto isCollapsed = style.contains(u8"collapse");
      // Only its height is different, so the columns are as they were.
      (void)page.ElementOf(u8"cell").SetAttribute(u8"style", u8"padding-bottom: 20px");
      page.Rebuild();
      CHECK((page.Taken >= 7) == !isCollapsed);
      for (const auto *change :
           {u8"border-spacing: 7px", u8"border-spacing: 7px 1px", u8"width: 500px", u8"direction: rtl",
            u8"direction: ltr", u8"empty-cells: hide", u8"height: 900px", u8""})
      {
        (void)page.ElementOf(u8"table").SetAttribute(u8"style", style + u8";" + change);
        page.Rebuild();
      }
      for (const auto *id : {u8"cell", u8"row", u8"spanned"})
      {
        for (const auto *change :
             {u8"padding: 0 40px", u8"visibility: collapse", u8"position: relative; top: 5px", u8""})
        {
          (void)page.ElementOf(id).SetAttribute(u8"style", change);
          page.Rebuild();
        }
      }
    }
  }

  TEST_CASE("BoxTree: what table cells ask of their columns is kept until it's different",
            "[Layout][BoxTree]")
  {
    ReuseFixture page {
      u8"<!DOCTYPE html><body><table id=table><colgroup id=columns></colgroup><tr><td id=cell>one<td>two "
      u8"words<td id=empty><tr id=row><td>three<td id=sized style='width: 60px'>four<td><tr><td "
      u8"colspan=2>five of them across<td id=percent style='width: 20%'>six</table>"};
    const auto keeps = [&](utf8_stringview id)
    {
      const auto *kept = Downcast<ElementBox>(*page.BoxOf(id)).ExistingCachedLayout();
      return kept && kept->AskedCellWidths;
    };
    page.Rebuild();
    const auto change = [&](utf8_stringview id, const char8_t *name, const char8_t *value)
    {
      (void)page.ElementOf(id).SetAttribute(name, value);
      page.Rebuild();
    };
    // Its width is up to its column too until there's none.
    CHECK_FALSE(keeps(u8"sized"));
    change(u8"columns", u8"style", u8"display: none");
    CHECK(keeps(u8"sized"));
    CHECK_FALSE(keeps(u8"empty"));
    for (const auto *style :
         {u8"padding: 0 30px", u8"width: 90px", u8"width: 90px; box-sizing: border-box", u8"width: 30%",
          u8"max-width: 5px", u8"min-width: 80px", u8"font-size: 30px", u8"width: min-content",
          u8"writing-mode: vertical-rl", u8"padding-bottom: 9px", u8""})
    {
      change(u8"cell", u8"style", style);
      CHECK(keeps(u8"sized"));
      change(u8"sized", u8"style", style);
      change(u8"sized", u8"style", u8"width: 60px");
      change(u8"empty", u8"style", style);
    }
    for (const auto *style :
         {u8"border-collapse: collapse", u8"writing-mode: vertical-rl", u8"direction: rtl",
          u8"table-layout: fixed; width: 300px", u8"width: 400px", u8"font-size: 20px", u8""})
    {
      change(u8"table", u8"style", style);
      change(u8"cell", u8"style", u8"padding: 4px");
      change(u8"cell", u8"style", u8"");
    }
    // The columns come back, and ask for a width of their own.
    change(u8"columns", u8"style", u8"width: 120px");
    CHECK(page.BoxOf(u8"sized"));
    change(u8"columns", u8"style", u8"display: none");
    change(u8"cell", u8"colspan", u8"2");
    change(u8"cell", u8"colspan", u8"1");
  }

  TEST_CASE("BoxTree: blocks with form controls in them stay laid out", "[Layout][BoxTree]")
  {
    ReuseFixture page {
      u8"<!DOCTYPE html><style>.sized { height: 60px } .part { height: 50% }</style><body><div "
      u8"id=changed>one</div>"
      u8"<div><label>two <input id=field value=text></label> <select><option>three<option>four</select>"
      u8" <input type=checkbox> <button>five</button></div>"
      u8"<div><input placeholder=six><input type=search value=seven><input type=number value=8></div>"
      u8"<div class=sized><input class=part value=nine></div><div><textarea>ten</textarea></div>"
      u8"<div style='display: flex'><div><input value=eleven></div><div>twelve</div></div>"};
    page.Rebuild();
    for (const auto *id : {u8"changed", u8"field"})
    {
      for (const auto *style :
           {u8"padding: 3px", u8"height: 40px", u8"font-size: 30px", u8"border: 5px solid", u8""})
      {
        (void)page.ElementOf(id).SetAttribute(u8"style", style);
        page.Rebuild();
        if (id == utf8_stringview(u8"changed"))
        {
          CHECK(page.Taken >= 2);
        }
      }
    }
  }

  TEST_CASE("BoxTree: how far kept boxes paint is found in every writing mode", "[Layout][BoxTree]")
  {
    for (const auto *writingMode : {u8"horizontal-tb", u8"vertical-rl", u8"vertical-lr", u8"sideways-lr"})
    {
      ReuseFixture page {
        u8"<!DOCTYPE html><html style='writing-mode: " + utf8_string(writingMode)
        + u8"'><style>.shadow { box-shadow: 9px 3px 2px; outline: 2px solid }</style><body><p "
          u8"id=changed>one</p>"
          u8"<div style='display: flex'><div>two<div class=shadow>three</div></div><div>four</div></div>"
          u8"<div style='display: grid; grid-template-columns: auto auto'><div><p class=shadow>five</p></div>"
          u8"<div>six <span class=shadow>seven</span></div></div>"
          u8"<table><tr><td>eight<td style='vertical-align: bottom'><p class=shadow>nine</p><td>ten<br>eleven"
          u8"</table>"};
      page.Rebuild();
      for (const auto *style : {u8"padding: 3px", u8"height: 40px; width: 50px", u8"font-size: 30px"})
      {
        (void)page.ElementOf(u8"changed").SetAttribute(u8"style", style);
        page.Rebuild();
      }
    }
  }

  TEST_CASE("BoxTree: what depends on what's before it is made again", "[Layout][BoxTree]")
  {
    auto takeOutFirst = [](utf8_string markup)
    {
      ReuseFixture page {u8"<!DOCTYPE html><body>" + krys::move(markup)};
      (void)page.ElementOf(u8"first").Remove();
      page.Rebuild();
      page.Rebuild();
    };
    SECTION("list numbers")
    {
      takeOutFirst(u8"<ol><li id=first>a<li>b<li><p>c</p></ol><div><p>d</p></div>");
    }
    SECTION("counters")
    {
      takeOutFirst(u8"<style>p { counter-increment: c } i::before { content: counter(c) }</style>"
                   u8"<p id=first>a</p><p>b</p><div><i>c</i></div>");
    }
    SECTION("quotes")
    {
      takeOutFirst(u8"<b id=first><style>#first::before { content: open-quote }</style></b>"
                   u8"<div><q>a</q></div><div>b</div>");
    }
    SECTION("capitalised text")
    {
      takeOutFirst(u8"<span id=first>a </span><i>b</i><i style='text-transform: capitalize'>c</i>"
                   u8"<table><tr><td>d</table>");
      takeOutFirst(u8"a<b id=first> </b><i></i><i style='text-transform: capitalize'>c d</i>");
    }
    SECTION("first letters and lines")
    {
      takeOutFirst(u8"<style>div::first-letter { color: red; text-transform: uppercase }</style>"
                   u8"<div><p id=first>a\nb</p><p>c\nd</p><p>e</p></div>");
      takeOutFirst(u8"<style>div::first-line { color: red; text-transform: uppercase }</style>"
                   u8"<div><p id=first>a\nb</p><p>c\nd</p><p>e</p></div>");
      ReuseFixture page {u8"<!DOCTYPE html><style>div::first-letter { color: red }"
                         u8"p::before { content: 'x  y'; white-space: pre-line }</style>"
                         u8"<body><div id=block><p>a\nb</p><p>c</p></div>"};
      auto added = page.Page.Document->CreateElement(u8"p").ReleaseValue();
      (void)page.ElementOf(u8"block").InsertBefore(*added, page.ElementOf(u8"block").FirstChild());
      page.Rebuild();
    }
    SECTION("legends")
    {
      takeOutFirst(u8"<fieldset><legend id=first>a</legend><legend>b</legend>c</fieldset>");
    }
    SECTION("subgrids")
    {
      takeOutFirst(u8"<div style='display: grid; grid: 20px 30px / 40px 50px'><p id=first>a</p>"
                   u8"<div style='display: grid; width: 9px; grid: subgrid / subgrid'><p>b</p></div></div>");
    }
    SECTION("SVG text, and pages in SVG")
    {
      takeOutFirst(u8"<p id=first>a</p><svg><text y=20>b</text><rect width=5 height=5 />"
                   u8"<foreignObject width=50 height=50><p>c</p></foreignObject></svg><p>d</p>");
    }
    SECTION("the top layer")
    {
      ReuseFixture page {u8"<!DOCTYPE html><body><p id=first>a</p>"
                         u8"<div><div id=popover popover>b</div></div><p id=after>c</p>"};
      const auto *after = page.BoxOf(u8"after");
      auto &popover = Downcast<HTMLElement>(page.ElementOf(u8"popover"));
      REQUIRE_FALSE(popover.ShowPopover().HasException());
      page.Rebuild();
      CHECK(Is<InitialContainingBlock>(page.BoxOf(u8"popover")->Parent()));
      // It stays there while something else changes.
      page.ElementOf(u8"first").Remove();
      page.Rebuild();
      CHECK(Is<InitialContainingBlock>(page.BoxOf(u8"popover")->Parent()));
      REQUIRE_FALSE(popover.HidePopover().HasException());
      page.Rebuild();
      CHECK_FALSE(page.BoxOf(u8"popover"));
      CHECK(page.BoxOf(u8"after") == after);
    }
  }

  TEST_CASE("BoxTree: what a column group can't hold leaves nothing behind", "[Layout][BoxTree]")
  {
    ReuseFixture page {u8"<!DOCTYPE html><body><div style='display: table'>"
                       u8"<div style='display: table-column-group'><p>a <b>b</b></p>c"
                       u8"<div style='display: table-column'></div></div>"
                       u8"<div style='display: table-row'><div id=cell>d</div></div></div>"};
    CHECK(page.BoxOf(u8"cell"));
    page.Rebuild();
  }
}

#undef CHECK_IF_WRONG
#undef REQUIRE_IF_WRONG
