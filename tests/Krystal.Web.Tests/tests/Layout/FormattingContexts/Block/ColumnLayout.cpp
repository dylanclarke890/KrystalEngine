#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayout.hpp"

#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/Layout/LayoutTestUtils.hpp"
#include "Krystal.Web/DOM/Collections/HTMLCollection.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBox.hpp"
#include <cmath>

namespace krys::web::layout::tests
{
  using css::tests::ResolverFixture;

  namespace
  {
    /// @brief A fragment of an element's box, as it is on the page.
    struct ColumnTestPiece
    {
      const Element *Owner;
      LayoutRect Rect;
    };

    /// @brief Adds the fragments of the elements' boxes in @p fragment, which is at @p offset, to @p pieces.
    void AddColumnTestPieces(const BoxFragment &fragment, LayoutPoint offset, const BoxTree &tree,
                             List<ColumnTestPiece> &pieces)
    {
      auto add = [&](const Box &box, LayoutRect rect)
      {
        rect.MoveBy(offset);
        if (const auto *element = tree.GeneratingElement(box))
        {
          pieces.push_back({element, rect});
        }
        return rect.Location();
      };
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          if (item.GeneratingBox->IsInlineBox())
          {
            (void)add(*item.GeneratingBox, item.Rect);
          }
        }
      }
      for (const auto &child : fragment.Children)
      {
        if (!child.GeneratingBox->IsListMarkerBox())
        {
          AddColumnTestPieces(child, add(*child.GeneratingBox, child.BorderBoxRect), tree, pieces);
        }
      }
    }

    /// @brief The rectangles of each element's box in the columns it's in, as `getClientRects()` gives them:
    /// "x y width height" each, to a thousandth of a pixel, with "|" between.
    KRYS_NODISCARD List<std::pair<RefPtr<Element>, utf8_string>> ColumnTestRects(Document &document)
    {
      (void)document.UpdateStyleIfNeeded();
      auto tree = BoxTree::Build(document);
      auto fragments = LayoutBoxTree(tree, LayoutSize(800_lu, 600_lu));
      ApplyStickyPositions(fragments);
      List<ColumnTestPiece> pieces;
      AddColumnTestPieces(fragments, LayoutPoint {}, tree, pieces);
      List<std::pair<RefPtr<Element>, utf8_string>> rects;
      auto elements = document.GetElementsByTagName(u8"*");
      for (size_t index = 0; index < elements->Length(); ++index)
      {
        auto element = elements->Item(index);
        StringBuilder text;
        for (const auto &piece : pieces)
        {
          if (piece.Owner != element.get())
          {
            continue;
          }
          text.Append(text.IsEmpty() ? u8"" : u8" |");
          for (auto value : {piece.Rect.X(), piece.Rect.Y(), piece.Rect.Width(), piece.Rect.Height()})
          {
            text.Append(text.IsEmpty() ? u8"" : u8" ");
            text.Append(static_cast<float>(std::floor(value.ToDouble() * 1'000 + 0.5) / 1'000));
          }
        }
        rects.emplace_back(krys::move(element), krys::move(text).ToString());
      }
      return rects;
    }

    /// @brief Lays out each of @p bodies, in a document in 10 pixel Ahem styled with @p style, and checks
    /// that the elements with a `rects` attribute have the rectangles in it, which are those that
    /// `getClientRects()` gives in Chrome.
    void CheckColumnRects(utf8_stringview style, std::initializer_list<utf8_stringview> bodies)
    {
      for (auto body : bodies)
      {
        CAPTURE(utf8_string(body));
        ResolverFixture fixture {AhemDocument(style, body)};
        auto count = 0;
        for (const auto &[element, rects] : ColumnTestRects(*fixture.Document))
        {
          if (auto expected = element->GetAttribute(u8"rects"))
          {
            CHECK(DOMString(rects) == *expected);
            ++count;
          }
        }
        CHECK(count > 0);
      }
    }
  }

  TEST_CASE("ColumnLayout: lines are in columns by their line boxes",
            "[Layout][ColumnLayout][css-break-3:possible-breaks]")
  {
    // Not by their glyphs, which reach out of them: the columns are as high as their lines.
    CheckColumnRects(
      u8".c { columns: 2; width: 200px; column-gap: 20px } p { margin: 0 }",
      {u8R"html(<div class=c rects="0 0 200 10" style="line-height:5px"><span rects="0 -3 20 10">jq)html"
       u8R"html(</span><br><span rects="0 2 20 10">jq</span><br><span rects="110 -3 20 10">jq</span>)html"
       u8R"html(<br><span rects="110 2 20 10">jq</span></div>)html",
       u8R"html(<div class=c rects="0 0 200 32" style="font-size:20px;line-height:.8"><p>)html"
       u8R"html(<span rects="0 -2 40 20">jq</span><br><span rects="0 14 40 20">jq</span></p>)html"
       u8R"html(<p rects="110 0 90 16"><span rects="110 -2 40 20">jq</span></p></div>)html"});
    CheckColumnRects(
      u8".m { width: 300px; columns: 2; column-gap: 20px; line-height: 20px } p { margin: 0 }",
      {u8R"html(<div rects="0 0 300 66" class=m><p rects="0 0 140 66 | 160 0 140 40">One two three )html"
       u8R"html(four five six <span rects="0 35 90 30" style="font-size: 30px">big)html"
       u8R"html(</span> eight nine ten eleven</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: lines too tall for a column", "[Layout][ColumnLayout][css-break-3:monolithic]")
  {
    // Each starts one, overflowing it, and what follows it starts the next.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px } .t { columns: )html"
      u8R"html(3; column-gap: 10px } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 20" style="line-height:30px;height:20px">)html"
       u8R"html(<span rects="0 10 20 10">jq</span><br><span rects="110 10 20 10">jq</span><p>)html"
       u8R"html(<span rects="220 10 20 10">jq</span></p></div>)html",
       u8R"html(<div class=c style="height:30px;column-fill: auto;line-height:10px"><p>ab<br>)html"
       u8R"html(<img rects="110 0 9 50" width=9 height=50><br><span rects="220 0 20 10">ab</span>)html"
       u8R"html(</p><p><img rects="330 0 9 50" width=9 height=50></p><p rects="440 0 90 10">ab</p>)html"
       u8R"html(</div>)html"});
    CheckColumnRects(
      u8".m { columns: 3; column-gap: 15px }",
      {u8R"html(<div rects="0 0 30 300" class=m style="writing-mode: vertical-rl; width: 30px; )html"
       u8R"html(height: 300px; column-fill: auto; line-height: 40px">)html"
       u8R"html(<span rects="5 0 10 40 | 5 105 10 50 | 5 210 10 40">Tall lines here</span></div>)html"
       u8R"html(<div rects="0 300 30 300" class=m style="writing-mode: vertical-lr; width: 30px; )html"
       u8R"html(height: 300px; column-fill: auto; line-height: 40px">)html"
       u8R"html(<span rects="15 300 10 40 | 15 405 10 50 | 15 510 10 40">Tall lines here</span>)html"
       u8R"html(</div>)html"});
    CheckColumnRects(
      u8".a { width: 50px; columns: 2; column-gap: 0 }",
      {u8R"html(<div rects="0 0 50 5" class=a style="height: 5px"><span rects="0 0 20 10">aa</span> )html"
       u8R"html(<span rects="25 0 20 10">bb</span> <span rects="50 0 20 10">cc</span></div>)html"});
  }

  TEST_CASE("ColumnLayout: a first line has what's above it with it",
            "[Layout][ColumnLayout][css-break-3:unforced-breaks]")
  {
    // There's nowhere to break between them, so the columns are high enough for both.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px } .t { columns: )html"
      u8R"html(3; column-gap: 10px } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 26"><p rects="0 6 90 20" style="margin: 6px 0">)html"
       u8R"html(<span rects="0 11 20 10">ab</span></p></div>)html",
       u8R"html(<div class="c t" rects="0 0 200 24"><p rects="0 4 60 20" style="margin: 4px 0">)html"
       u8R"html(<span rects="0 9 20 10">ab</span></p></div>)html",
       u8R"html(<div class="c t" rects="0 0 200 76"><p rects="0 4 60 20" style="margin: 4px 0">ab)html"
       u8R"html(</p><p rects="0 28 200 20" style="column-span:all;margin:4px 0">ab</p>)html"
       u8R"html(<p rects="0 56 60 20" style="margin:4px 0">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 35"><div rects="0 0 90 35" style="padding: 9px 9px 0">)html"
       u8R"html(<p rects="9 15 72 20" style="margin-top: 6px"><span rects="9 20 20 10">ab</span></p>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c rects="0 0 200 67" style="orphans: 3; widows: 1">)html"
       u8R"html(<p rects="0 0 90 67 | 110 0 90 20" style="padding-top: 7px">)html"
       u8R"html(<span rects="0 12 20 10">ab</span><br><span rects="0 32 20 10">ab</span><br>)html"
       u8R"html(<span rects="0 52 20 10">ab</span><br><span rects="110 5 20 10">ab</span></p></div>)html"});
    // In columns that can't be, what's above it goes to the next with it, unless it's at a column's top: then
    // the line goes alone.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px } .t { columns: )html"
      u8R"html(3; column-gap: 10px } p { margin: 0 })html",
      {u8R"html(<div class=c style="height: 30px; column-fill: auto"><p>ab</p>)html"
       u8R"html(<div rects="110 0 90 25" style="padding: 5px 5px 0"><p rects="115 5 80 20">)html"
       u8R"html(<span rects="115 10 20 10">ab</span></p></div></div>)html",
       u8R"html(<div class=c style="height: 20px; column-fill: auto">)html"
       u8R"html(<p rects="0 6 90 14 | 110 0 90 20 | 220 0 90 20" style="margin: 6px 0 0">)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="220 5 20 10">ab</span></p>)html"
       u8R"html(<p rects="330 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 30px; column-fill: auto">)html"
       u8R"html(<p rects="0 0 90 30 | 110 0 90 30 | 220 0 90 20" style="padding-top: 15px">)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="220 5 20 10">ab</span></p>)html"
       u8R"html(<p rects="330 0 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: orphans keep lines together if a column fits them",
            "[Layout][ColumnLayout][css-break-3:widows-orphans]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; height: 50px; )html"
      u8R"html(column-fill: auto; orphans: 2 } p { margin: 0 })html",
      {u8R"html(<div class=c><p>ab</p><p rects="110 0 90 50 | 220 0 90 20">)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 5 20 10">ab</span></p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; height: 50px; )html"
      u8R"html(column-fill: auto; orphans: 3 } p { margin: 0 })html",
      {u8R"html(<div class=c><p>ab</p><p rects="110 0 90 50 | 220 0 90 20">)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 5 20 10">ab</span></p></div><div class=c style="height:30px">)html"
       u8R"html(<p rects="0 50 90 30 | 110 50 90 20"><span rects="0 55 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 55 20 10">ab</span></p></div>)html"});
  }

  TEST_CASE("ColumnLayout: forced breaks aren't propagated out of layout containment",
            "[Layout][ColumnLayout][css-contain-2:containment-layout]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; height: 60px; column-fill: auto } p { margin: 0; )html"
      u8R"html(break-before: column; break-after: column })html",
      {u8R"html(<div class=c><div style="contain:layout"><p rects="0 0 95 10">a</p></div>)html"
       u8R"html(<div rects="0 10 95 10">b</div></div><div class=c><div style="contain:layout">)html"
       u8R"html(<p rects="0 60 95 10">a</p><p rects="105 60 95 10">b</p></div>)html"
       u8R"html(<div rects="105 70 95 10">c</div></div><div class=c><div>a</div>)html"
       u8R"html(<p rects="105 120 95 10">b</p><div rects="210 120 95 10">c</div></div>)html"});
  }

  TEST_CASE("ColumnLayout: columns are as high as they need to be",
            "[Layout][ColumnLayout][css-multicol-1:cf]")
  {
    CheckColumnRects(
      u8R"html(body { margin: 8px; font: 16px/20px "Liberation Sans" } fieldset { width: 300px; )html"
      u8R"html(columns: 3; column-gap: 10px } p { margin: 4px 0 })html",
      {u8R"html(<fieldset rects="10 8 328 113.594"><legend rects="24 8 57.391 20">Legend</legend>)html"
       u8R"html(<p rects="24 37.594 93.328 20">one</p><p rects="24 61.594 300 20" )html"
       u8R"html(style="column-span: all">span</p><p rects="24 89.594 93.328 20">two</p></fieldset>)html"});
    CheckColumnRects(
      u8"body { font: 14px/20px \"Liberation Sans\" } .b { height: 30px } p { margin: 6px 0 }",
      {u8R"html(<div rects="0 0 442.531 26" style="float: left; columns: 3; column-gap: 10px">)html"
       u8R"html(<p rects="0 6 140.844 20">Some words to size by</p><div style="width: 50px" class=b>)html"
       u8R"html(</div></div>)html"});
    CheckColumnRects(
      u8".a { width: 50px; columns: 2; column-gap: 0 }",
      {u8R"html(<div class=a rects="0 0 50 5" style="height: 5px; min-height: max-content">)html"
       u8R"html(<span rects="0 0 20 10">aa</span> <span rects="25 0 20 10">bb</span> )html"
       u8R"html(<span rects="50 0 20 10">cc</span> <span rects="75 0 20 10">dd</span></div>)html"});
    CheckColumnRects(
      u8".c { float: left; height: 50px; column-width: 20px }",
      {u8R"html(<div class=c rects="0 0 200 50"><svg rects="0 0 200 100" viewBox="0 0 200 100" )html"
       u8R"html(width=200 height=100 style="width: auto; min-height: 150%"></svg></div>)html"});
  }

  TEST_CASE("ColumnLayout: lines too tall for a vertical column",
            "[Layout][ColumnLayout][css-break-3:monolithic]")
  {
    CheckColumnRects(
      u8R"html(.m { font-size: 20px; line-height: 60px; width: 40px; height: 300px; columns: 3; )html"
      u8R"html(column-gap: 15px; column-fill: auto })html",
      {u8R"html(<div rects="0 0 40 300" class=m style="writing-mode: vertical-rl">)html"
       u8R"html(<span rects="0 0 20 60">abc</span> <span rects="0 105 20 60">abd</span> )html"
       u8R"html(<span rects="0 210 20 40">de</span></div><div rects="0 300 40 300" class=m )html"
       u8R"html(style="writing-mode: vertical-lr"><span rects="20 300 20 60">abc</span> )html"
       u8R"html(<span rects="20 405 20 60">abd</span> <span rects="20 510 20 40">de</span></div>)html"});
  }

  TEST_CASE("ColumnLayout: two lines are kept together by default",
            "[Layout][ColumnLayout][css-break-3:widows-orphans]")
  {
    CheckColumnRects(
      u8".c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px } p { margin: 0 }",
      {u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 40"><span rects="110 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 25 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p><span rects="0 5 20 10">ab)html"
       u8R"html(</span><br><span rects="0 25 20 10">ab</span><br><span rects="110 5 20 10">ab</span>)html"
       u8R"html(<br><span rects="110 25 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><p rects="0 0 90 40">ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: columns break right before a box, not after its top border and padding",
            "[Layout][ColumnLayout][css-break-3:possible-breaks]")
  {
    // What's above a box's first line or first box in it goes with that, up through the boxes it starts.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px } .t { columns: )html"
      u8R"html(3; column-gap: 10px } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 42"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 42" style="border: 3px solid; padding: 5px">)html"
       u8R"html(<p rects="118 14 74 20" style="margin-top: 6px"><span rects="118 19 20 10">ab</span>)html"
       u8R"html(</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 70"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 50" style="padding-top: 30px"><p rects="0 50 90 20">)html"
       u8R"html(<span rects="0 55 20 10">ab</span></p></div><p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 30" style="height: 30px; column-fill: auto">)html"
       u8R"html(<p rects="0 0 90 30 | 110 0 90 30 | 220 0 90 20" style="padding-top: 15px">)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="220 5 20 10">ab</span></p>)html"
       u8R"html(<p rects="330 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 30" style="height: 30px; column-fill: auto">)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="110 0 90 30 | 220 0 90 30 | 330 0 90 20" )html"
       u8R"html(style="padding-top: 15px"><span rects="220 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="330 5 20 10">ab</span></p><p rects="440 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 39"><div rects="0 0 90 39" style="padding-top: 9px">)html"
       u8R"html(<img rects="0 9 20 30" width=20 height=30 style="display: block"></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 39"><div rects="0 0 90 39" style="padding-top: 9px">)html"
       u8R"html(<div rects="0 9 90 30" style="height: 30px; break-inside: avoid"></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8".c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px } p { margin: 0 }",
      {u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 30 | 110 0 90 35" style="padding-top: 25px">)html"
       u8R"html(<div rects="0 45 90 5 | 110 0 90 35" style="height: 40px"></div></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 50 | 220 0 90 23" style="padding-top: 33px">)html"
       u8R"html(<div rects="110 33 90 17 | 220 0 90 23" style="height: 40px"></div></div>)html"
       u8R"html(<p rects="220 23 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 30px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 30 | 220 0 90 25" style="padding-top: 9px">)html"
       u8R"html(<img rects="220 0 9 25" width=9 height=25 style="display: block"></p>)html"
       u8R"html(<p rects="330 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 30px; column-fill: auto">)html"
       u8R"html(<p rects="0 0 90 30 | 110 0 90 25" style="padding-top: 9px">)html"
       u8R"html(<img rects="110 0 9 25" width=9 height=25 style="display: block"></p>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<div rects="0 0 90 50 | 110 0 90 20" style="padding-top: 40px">)html"
       u8R"html(<p rects="0 40 90 10 | 110 0 90 20">ab</p></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 30 | 110 0 90 40" style="padding-top: 30px; height: 40px"></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 30 | 110 0 90 20"><div rects="0 20 90 30 | 110 0 90 20">)html"
       u8R"html(<p rects="0 20 90 30 | 110 0 90 20"><span rects="0 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 5 20 10">ab</span></p></div></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: forced breaks", "[Layout][ColumnLayout][css-break-3:forced-breaks]")
  {
    // Before and after boxes, and through the first and last boxes in them, with nothing between two of them.
    CheckColumnRects(
      u8".c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px } p { margin: 0 }",
      {u8R"html(<div class=c style="height: 30px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 22" style="border: 1px solid">)html"
       u8R"html(<div rects="111 1 88 20" style="break-before: column"><span rects="111 6 20 10">ab)html"
       u8R"html(</span></div></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<div rects="0 0 90 10" style="height: 10px; break-after: column"></div>)html"
       u8R"html(<div rects="110 0 90 10" style="height: 10px"></div>)html"
       u8R"html(<div rects="110 10 90 10" style="height: 10px; break-before: always"></div></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><div rects="0 0 90 20">)html"
       u8R"html(<div rects="0 0 90 20" style="break-after: column">ab</div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 5 90 20" style="break-before: column; margin-top: 5px">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<p rects="0 0 90 20" style="margin-bottom: 5px; break-after: column">ab</p>)html"
       u8R"html(<p rects="110 7 90 20" style="margin-top: 7px">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<div rects="0 0 90 26" style="padding: 3px">)html"
       u8R"html(<p rects="3 3 84 20" style="break-before: column">ab</p></div>)html"
       u8R"html(<p rects="0 26 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 26" style="padding: 3px">)html"
       u8R"html(<p rects="113 3 84 20" style="break-before: column">ab</p></div>)html"
       u8R"html(<p rects="110 26 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 26" style="padding: 3px">)html"
       u8R"html(<p rects="3 23 84 20" style="break-after: column">ab</p></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 5 90 31" style="padding: 3px; margin-top: 5px">)html"
       u8R"html(<div rects="113 13 84 20" style="margin-top: 5px">)html"
       u8R"html(<p rects="113 13 84 20" style="break-before: column; margin-top: 4px">ab</p></div>)html"
       u8R"html(</div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style="break-before: column">ab</p><p rects="110 20 90 20">ab)html"
       u8R"html(</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 20">ab</p><p rects="0 20 90 20">ab)html"
       u8R"html(</p><p rects="0 40 90 20" style="break-after: column">ab</p>)html"
       u8R"html(<p rects="110 0 90 20">ab</p><p rects="220 0 90 20" style="break-before: column">ab)html"
       u8R"html(</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: breaks are avoided where there's a better place in the column",
            "[Layout][ColumnLayout][css-break-3:unforced-breaks]")
  {
    // Before or after a box, or in it, unless there's nowhere better.
    CheckColumnRects(
      u8".c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px } p { margin: 0 }",
      {u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style="break-after: avoid">ab</p><p rects="110 20 90 20">ab)html"
       u8R"html(</p><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style="break-after: avoid-column">ab</p>)html"
       u8R"html(<p rects="110 20 90 20">ab</p><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20">ab</p><p rects="110 20 90 20" style="break-before: avoid">ab)html"
       u8R"html(</p><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<p rects="0 0 90 20" style="break-after: avoid">ab</p>)html"
       u8R"html(<p rects="0 20 90 20" style="break-after: avoid">ab</p><p rects="110 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 70px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 40"><span rects="110 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 25 20 10">ab</span></p><p rects="110 40 90 20" style="break-before: )html"
       u8R"html(avoid">ab</p><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style="break-after: avoid">ab</p><p rects="110 20 90 20">ab)html"
       u8R"html(</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 30 | 110 0 90 20"><p rects="0 20 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style="break-after: avoid">ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style="margin-bottom: 9px; break-after: avoid">ab</p>)html"
       u8R"html(<p rects="110 29 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="0 20 90 20" style="break-after: avoid-page">ab</p>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 50 | 220 0 90 20" style="break-inside: avoid">)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 5 20 10">ab</span></p><p rects="220 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 60" style="break-inside: avoid"><span rects="110 5 20 10">ab)html"
       u8R"html(</span><br><span rects="110 25 20 10">ab</span><br><span rects="110 45 20 10">ab)html"
       u8R"html(</span></p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 40" style="break-inside: avoid"><p rects="110 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 50 | 220 0 90 20" style="break-inside: avoid">)html"
       u8R"html(<p rects="110 0 90 20">ab</p><p rects="110 20 90 20">ab</p><p rects="220 0 90 20">ab)html"
       u8R"html(</p></div><p rects="220 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 50 | 220 0 90 25" style="break-inside: avoid; padding: 5px">)html"
       u8R"html(<p rects="115 5 80 20">ab</p><p rects="115 25 80 20">ab</p><p rects="225 0 80 20">ab)html"
       u8R"html(</p></div><p rects="220 25 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<div rects="0 0 90 50 | 110 0 90 20" style="break-inside: avoid">)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="0 20 90 20">ab</p><p rects="110 0 90 20">ab</p>)html"
       u8R"html(</div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 50" style="padding: 5px">)html"
       u8R"html(<div rects="115 5 80 40" style="break-inside: avoid"><p rects="115 5 80 20">ab</p>)html"
       u8R"html(<p rects="115 25 80 20">ab</p></div></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<p rects="0 0 90 20" style="break-after: avoid; margin-bottom: 40px">ab</p>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style="break-after: avoid">ab</p>)html"
       u8R"html(<p rects="110 20 90 30 | 220 0 90 20" style="break-inside: avoid">)html"
       u8R"html(<span rects="110 25 20 10">ab</span><br><span rects="220 5 20 10">ab</span></p>)html"
       u8R"html(<p rects="220 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style="break-after: avoid">ab</p>)html"
       u8R"html(<p rects="110 20 90 30 | 220 0 90 20"><span rects="110 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 5 20 10">ab</span></p><p rects="220 20 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: margins at breaks", "[Layout][ColumnLayout][css-break-3:break-margins]")
  {
    // They end with their column, and after an unforced break go, but stay after a forced one.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<p rects="0 0 90 40" style="margin-bottom: 15px">ab<br>ab</p>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 40">ab<br>ab)html"
       u8R"html(</p><p rects="110 0 90 20" style="margin-top: 15px">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 40">ab<br>ab)html"
       u8R"html(</p><p rects="110 0 90 20" style="margin-top: 5px">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<p rects="0 0 90 40" style="margin-bottom: 10px">ab<br>ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style="margin-top: 5px">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<p rects="0 0 90 50" style="height: 50px">ab<br>ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style="margin-top: 5px">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<p rects="0 0 90 40" style="margin-bottom: 70px">ab<br>ab</p>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><div rects="0 0 90 40">)html"
       u8R"html(<p rects="0 0 90 40" style="margin-bottom: 15px">ab<br>ab</p></div>)html"
       u8R"html(<div rects="110 0 90 20"><p rects="110 0 90 20" style="margin-top: 15px">ab</p>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<div rects="0 0 90 50 | 110 0 90 36" style="border: 1px solid">)html"
       u8R"html(<p rects="1 1 88 49 | 111 0 88 20" style="margin-bottom: 15px">ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<div rects="0 0 90 50 | 110 0 90 36" style="border: 1px solid">)html"
       u8R"html(<p rects="1 1 88 40">ab<br>ab</p><p rects="111 0 88 20" style="margin: 15px 0">ab)html"
       u8R"html(</p></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 30px; column-fill: auto">)html"
       u8R"html(<div rects="0 0 90 30 | 110 0 90 1" style="border: 1px solid">)html"
       u8R"html(<p rects="1 1 88 20" style="margin-bottom: 15px">ab</p></div>)html"
       u8R"html(<p rects="110 1 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<div rects="0 0 90 50" style="display: flow-root">)html"
       u8R"html(<p rects="0 0 90 20" style="margin-bottom: 45px">ab</p></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<div rects="0 0 90 50" style="display: flow-root"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="0 20 90 20" style="margin-bottom: 15px">ab</p></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<p rects="110 0 90 20" style="margin-top: 70px">ab</p><p rects="110 20 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style="margin-top: 80px">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 30 | 110 0 90 40" style="height: 70px"></div>)html"
       u8R"html(<p rects="220 0 90 20" style="margin-top: 5px">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 30 | 110 0 90 50" style="height: 80px"></div>)html"
       u8R"html(<p rects="220 0 90 20" style="margin-top: 5px">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><p rects="0 0 90 20" style="margin-bottom: 11px">ab)html"
       u8R"html(</p><p rects="110 0 90 20">ab</p><p rects="110 20 90 20" style="margin-bottom: )html"
       u8R"html(7px">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 50" style="height: 50px; )html"
       u8R"html(margin-bottom: 10px"></div><div rects="110 0 90 20" style="break-before: column; )html"
       u8R"html(height: 20px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 50" style="height: 50px; )html"
       u8R"html(margin-bottom: 10px; break-after: column"></div>)html"
       u8R"html(<div rects="110 0 90 20" style="height: 20px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><p rects="0 0 90 40" style="margin-bottom: 10px">ab)html"
       u8R"html(<br>ab</p><div rects="110 0 90 20" style="break-before: column; height: 20px"></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><div rects="0 0 90 20" style="height: 20px; )html"
       u8R"html(margin-bottom: 10px"></div><div rects="110 0 90 40" style="break-before: column; )html"
       u8R"html(height: 40px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 30"><div rects="0 0 90 20" style="height: 20px; )html"
       u8R"html(margin-bottom: 10px"></div><div rects="110 0 90 25" style="break-before: column; )html"
       u8R"html(height: 25px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 30"><div rects="0 0 90 20" style="height: 20px; )html"
       u8R"html(margin-bottom: 10px"></div><div rects="110 0 90 20" style="break-before: column; )html"
       u8R"html(height: 20px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 50">)html"
       u8R"html(<div rects="0 0 90 50" style="height: 50px; margin-bottom: 10px"></div></div>)html"
       u8R"html(<div rects="110 0 90 20" style="break-before: column; height: 20px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 50" style="height: 50px; )html"
       u8R"html(margin-bottom: 10px"></div><div rects="110 5 90 20" style="break-before: column; )html"
       u8R"html(height: 20px; margin-top: 5px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 50" style="height: 50px"></div>)html"
       u8R"html(<div rects="110 5 90 20" style="break-before: column; height: 20px; margin-top: )html"
       u8R"html(5px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 50" style="height: 50px; )html"
       u8R"html(margin-bottom: 10px"></div><div rects="0 60 90 20" style="height: 20px"></div>)html"
       u8R"html(<div rects="110 0 90 20" style="break-before: column; height: 20px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><div rects="0 0 90 40 | 110 0 90 10" style="height: )html"
       u8R"html(50px"></div><div rects="110 10 90 20" style="height: 20px; margin-bottom: 10px">)html"
       u8R"html(</div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 3; width: 300px; column-gap: 15px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 300 30"><div rects="0 0 90 30 | 105 0 90 20" style="height: )html"
       u8R"html(50px; margin-bottom: 10px"></div><div rects="210 0 90 20" style="break-before: )html"
       u8R"html(column; height: 20px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 25"><div rects="0 0 90 20" style="height: 20px; )html"
       u8R"html(margin-bottom: 10px"></div><div rects="105 0 90 25" style="break-before: column; )html"
       u8R"html(height: 25px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 30"><div rects="0 0 90 20" style="height: 20px; )html"
       u8R"html(margin-bottom: 10px"></div><div rects="105 0 90 30 | 210 0 90 14" )html"
       u8R"html(style="break-before: column; height: 44px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 20"><div rects="0 0 90 20 | 105 0 90 20 | 210 0 90 5">)html"
       u8R"html(<div rects="0 0 90 20" style="height: 20px; margin-bottom: 10px"></div>)html"
       u8R"html(<div rects="105 0 90 20 | 210 0 90 5" style="break-before: column; height: 25px">)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 30"><div rects="0 0 90 30 | 105 0 90 30" )html"
       u8R"html(style="padding-bottom: 5px"><div rects="0 0 90 20" style="height: 20px; )html"
       u8R"html(margin-bottom: 10px"></div><div rects="105 0 90 25" style="break-before: column; )html"
       u8R"html(height: 25px"></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 30"><div rects="0 0 90 30 | 105 0 90 30" )html"
       u8R"html(style="border-bottom: 5px solid"><div rects="0 0 90 20" style="height: 20px; )html"
       u8R"html(margin-bottom: 10px"></div><div rects="105 0 90 25" style="break-before: column; )html"
       u8R"html(height: 25px"></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 25"><div rects="0 0 90 25 | 105 0 90 25" style="display: )html"
       u8R"html(flow-root"><div rects="0 0 90 20" style="height: 20px; margin-bottom: 10px"></div>)html"
       u8R"html(<div rects="105 0 90 25" style="break-before: column; height: 25px"></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 300 25"><div rects="0 0 90 25 | 105 0 90 25" )html"
       u8R"html(style="padding-top: 5px"><div rects="0 5 90 20" style="height: 20px; margin-bottom: )html"
       u8R"html(10px"></div><div rects="105 0 90 25" style="break-before: column; height: 25px">)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 30"><div rects="0 0 90 30 | 105 0 90 30" )html"
       u8R"html(style="padding-bottom: 5px"><div rects="0 0 90 20">)html"
       u8R"html(<div rects="0 0 90 20" style="height: 20px; margin-bottom: 10px"></div></div>)html"
       u8R"html(<div rects="105 0 90 25" style="break-before: column; height: 25px"></div></div>)html"
       u8R"html(</div>)html"});
    // Negative ones take what follows up as far as its column's top.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 50 | 220 0 90 20">ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="220 10 90 20" style="margin-top: -10px">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 40">ab<br>ab)html"
       u8R"html(</p><p rects="0 30 90 20 | 110 0 90 20" style="margin-top: -10px">ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: empty space in boxes breaks anywhere",
            "[Layout][ColumnLayout][css-break-3:possible-breaks]")
  {
    CheckColumnRects(
      u8".c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px } p { margin: 0 }",
      {u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 50 | 220 0 90 20" style="padding-top: 30px">)html"
       u8R"html(<div rects="110 30 90 20 | 220 0 90 20" style="height: 40px"></div></div>)html"
       u8R"html(<p rects="220 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><div rects="0 0 90 40 | 110 0 90 20" style="height: )html"
       u8R"html(60px"></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 49"><div rects="0 0 90 49 | 110 0 90 29" style="height: )html"
       u8R"html(60px; padding: 9px"></div><p rects="110 29 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 58"><div rects="0 0 90 58" style="padding: 29px 0">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c style="height: 30px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 18" style="padding: 9px 0"></div><p rects="220 0 90 20">ab</p>)html"
       u8R"html(</div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 30 | 110 0 90 40" style="height: 70px; background: red">)html"
       u8R"html(<p rects="0 20 90 20">ab</p></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 30 | 110 0 90 40" style="padding-top: 30px; height: 40px"></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 30 | 110 0 90 40" style="padding: 5px 0; height: 60px"></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: a box's bottom border and padding stay with what's right above them",
            "[Layout][ColumnLayout][css-break-3:possible-breaks]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px } .t { columns: )html"
      u8R"html(3; column-gap: 10px } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 39"><div rects="0 0 90 39" style="padding-bottom: 19px">)html"
       u8R"html(<p rects="0 0 90 20">ab</p></div><p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 25"><div rects="0 0 90 25 | 110 0 90 25" style="border: )html"
       u8R"html(5px solid"><p rects="5 5 80 20">ab</p><p rects="115 0 80 20">ab</p></div></div>)html"});
    CheckColumnRects(
      u8".c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px } p { margin: 0 }",
      {u8R"html(<div class=c style="height: 45px; column-fill: auto">)html"
       u8R"html(<p rects="0 0 90 45 | 110 0 90 39" style="padding-bottom: 19px">)html"
       u8R"html(<span rects="0 5 20 10">ab</span><br><span rects="110 5 20 10">ab</span></p>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 45px; column-fill: auto; orphans: 2; widows: 2">)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="110 0 90 45 | 220 0 90 39" )html"
       u8R"html(style="padding-bottom: 19px"><span rects="110 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 5 20 10">ab</span></p><p rects="330 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 35" style="padding-bottom: 15px; height: 20px">)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div style="padding-bottom: 15px; height: 25px"><p rects="0 20 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 15 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 50 | 220 0 90 20" style="border-top: 40px solid">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 60 | 220 0 90 20" style="border-top: 60px solid">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 54"><div rects="0 0 90 54" style="padding: 7px">)html"
       u8R"html(<p rects="7 7 76 20">ab</p><p rects="7 27 76 20">ab</p></div>)html"
       u8R"html(<div rects="110 0 90 54" style="padding: 7px"><p rects="117 7 76 20">ab</p>)html"
       u8R"html(<p rects="117 27 76 20">ab</p></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 3; width: 300px; column-gap: 15px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 300 20"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div style="height: 10px; padding-bottom: 12px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 20"><p rects="0 0 90 20 | 105 0 90 17" )html"
       u8R"html(style="padding-bottom: 12px; height: 25px">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 300 24"><p rects="0 0 90 24 | 105 0 90 24 | 210 0 90 24" )html"
       u8R"html(style="padding-bottom: 12px; height: 60px">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: boxes that can't break", "[Layout][ColumnLayout][css-break-3:monolithic]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c style="height: 50px; column-fill: auto">)html"
       u8R"html(<img rects="110 0 9 45" width=9 height=45 style="display: block; margin-top: 10px">)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 40" style="overflow: hidden; height: 40px">)html"
       u8R"html(<p rects="110 0 90 20">ab</p><p rects="110 20 90 20">ab</p></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 30 | 110 0 90 10" style="overflow: clip; height: 40px">)html"
       u8R"html(<p rects="0 20 90 20">ab</p><p rects="110 0 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 10 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 20 40" style="writing-mode: vertical-rl; height: 40px">ab</p>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; column-fill: )html"
      u8R"html(auto; orphans: 1; widows: 1; height: 50px } p { margin: 0 })html",
      {u8R"html(<div class=c><p rects="0 0 90 20">ab</p><button rects="110 0 20 60" style="display: )html"
       u8R"html(block; border: 0; padding: 0; font: inherit; line-height: inherit">)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 45 20 10">ab</span></button><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><textarea rects="110 0 60 60" )html"
       u8R"html(style="display: block; border: 0; padding: 0; height: 60px; width: 60px; overflow: )html"
       u8R"html(visible"></textarea><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><input rects="110 0 60 60" style="display: )html"
       u8R"html(block; border: 0; padding: 0; height: 60px; width: 60px"><p rects="220 0 90 20">ab)html"
       u8R"html(</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><math rects="110 0 90 60" display=block )html"
       u8R"html(style="height: 60px"></math><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><fieldset rects="0 20 90 30 | 110 0 90 40" )html"
       u8R"html(style="border: 0; margin: 0; padding: 0"><span rects="0 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span>)html"
       u8R"html(</fieldset><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><fieldset rects="110 0 90 50 | 220 0 90 40" )html"
       u8R"html(style="border: 0; margin: 0; padding: 0"><legend rects="110 0 20 20" style="padding: )html"
       u8R"html(0">ab</legend><span rects="110 25 20 10">ab</span><br><span rects="220 5 20 10">ab)html"
       u8R"html(</span><br><span rects="220 25 20 10">ab</span></fieldset><p rects="330 0 90 20">ab)html"
       u8R"html(</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><details open rects="0 20 90 30 | 110 0 90 )html"
       u8R"html(50 | 220 0 90 20"><summary rects="0 20 90 20">ab</summary>)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 5 20 10">ab</span></details><p rects="220 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="0 20 90 30 | 110 0 90 40" )html"
       u8R"html(style="overflow: clip"><span rects="0 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="110 0 90 60" style="contain: )html"
       u8R"html(size; height: 60px"><span rects="110 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 25 20 10">ab</span><br><span rects="110 45 20 10">ab</span></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="110 0 60 60" )html"
       u8R"html(style="writing-mode: vertical-rl; height: 60px"><span rects="155 0 10 20">ab</span>)html"
       u8R"html(<br><span rects="135 0 10 20">ab</span><br><span rects="115 0 10 20">ab</span></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="0 20 90 30 | 110 0 90 40" )html"
       u8R"html(style="writing-mode: horizontal-tb; direction: rtl"><span rects="70 25 20 10">ab)html"
       u8R"html(</span><br><span rects="180 5 20 10">ab</span><br><span rects="180 25 20 10">ab)html"
       u8R"html(</span></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="0 20 90 30 | 110 0 90 30" )html"
       u8R"html(style="aspect-ratio: 90/60"></div><p rects="110 30 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="0 20 90 30 | 110 0 90 40" )html"
       u8R"html(style="contain: layout paint"><span rects="0 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="0 20 90 30 | 110 0 90 40" )html"
       u8R"html(style="container-type: inline-size"><span rects="0 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="0 20 90 30 | 110 0 90 40" )html"
       u8R"html(style="opacity: 0.5; transform: translate(0)"><span rects="0 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><hr rects="110 0 90 60" style="height: 60px; )html"
       u8R"html(margin: 0; border: 0"><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><svg rects="110 0 60 60" style="display: )html"
       u8R"html(block; height: 60px; width: 60px"></svg><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><canvas rects="110 0 60 60" style="display: )html"
       u8R"html(block; height: 60px; width: 60px"></canvas><p rects="220 0 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: balanced columns are as high as what shouldn't break",
            "[Layout][ColumnLayout][css-multicol-1:cf]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 3; width: 300px; column-gap: 15px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 300 20"><div rects="0 10 90 10" style="margin-top: 10px; )html"
       u8R"html(height: 10px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 20"><div rects="0 10 90 10 | 105 0 90 20 | 210 0 90 20" )html"
       u8R"html(style="margin-top: 10px; height: 50px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 10"><div rects="0 0 90 10 | 105 0 90 10" )html"
       u8R"html(style="padding-top: 10px; height: 10px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 20"><div rects="0 0 90 20 | 105 0 90 20 | 210 0 90 20" )html"
       u8R"html(style="padding-top: 10px; height: 50px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 30"><div rects="0 0 90 30 | 105 0 90 6" )html"
       u8R"html(style="padding-top: 30px; height: 6px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 36"><div rects="0 0 90 36" style="padding-top: 30px">)html"
       u8R"html(<div rects="0 30 90 6" style="height: 6px"></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 45"><div rects="0 0 90 45" style="padding-top: 30px">)html"
       u8R"html(<div rects="0 30 90 15" style="height: 15px"></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 45"><div rects="0 0 90 45 | 105 0 90 30" )html"
       u8R"html(style="padding-top: 30px"><div rects="0 30 90 15 | 105 0 90 30" style="height: )html"
       u8R"html(45px"></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 30"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 10" style="break-before: avoid; height: 10px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 40"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 20 | 105 0 90 20" style="break-before: avoid; height: 40px">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c rects="0 0 300 26.672"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 6.672 | 105 0 90 26.672 | 210 0 90 26.656" style="break-before: )html"
       u8R"html(avoid; height: 60px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 40"><div rects="0 0 90 20" style="height: 20px"></div>)html"
       u8R"html(<div rects="0 20 90 20 | 105 0 90 20" style="break-before: avoid; height: 40px">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c rects="0 0 300 60"><div rects="0 0 90 40" style="height: 40px"></div>)html"
       u8R"html(<div rects="0 40 90 20" style="break-before: avoid; height: 20px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 60"><div rects="0 0 90 40" style="height: 40px"></div>)html"
       u8R"html(<p rects="0 40 90 20" style="break-before: avoid">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 300 15.328"><div rects="0 0 90 10" style="height: 10px">)html"
       u8R"html(</div><div rects="0 10 90 5.328 | 105 0 90 15.328 | 210 0 90 7.344" )html"
       u8R"html(style="border-top: 3px solid; height: 25px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 17.328"><div rects="0 0 90 10" style="height: 10px">)html"
       u8R"html(</div><div rects="0 10 90 7.328 | 105 0 90 17.328 | 210 0 90 6.344" )html"
       u8R"html(style="border-top: 6px solid; height: 25px"></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: what overflows a box goes on in columns of its own",
            "[Layout][ColumnLayout][css-break-3:parallel-flows]")
  {
    // What comes after the box starts right below it, and a spanner below all of it.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 20 | 110 0 90 0" style="height: )html"
       u8R"html(20px"><div rects="0 0 90 50 | 110 0 90 50" style="height: 100px"></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><div rects="0 0 90 20 | 110 0 90 0" style="height: )html"
       u8R"html(20px"><p rects="0 0 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><div rects="0 0 90 20 | 110 0 90 0" style="height: )html"
       u8R"html(20px"><p rects="0 0 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 20 | 110 0 90 0" style="height: )html"
       u8R"html(20px"><p rects="0 0 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<div rects="0 40 200 20" style="column-span: all">ab</div><p rects="0 60 90 20">ab)html"
       u8R"html(</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 20" style="height: 20px">)html"
       u8R"html(<p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 0 90 20" style="break-before: column">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 20" style="height: 20px">)html"
       u8R"html(<p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p></div><p rects="0 20 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style="break-before: column">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 5"><p rects="0 0 90 5 | 110 0 90 5" style="height: 10px; )html"
       u8R"html(margin-bottom: -12px"></p></div>)html",
       u8R"html(<div class=c rects="0 0 200 15"><p rects="0 0 90 15 | 110 0 90 15" style="height: )html"
       u8R"html(30px; margin-bottom: -12px"></p></div>)html",
       u8R"html(<div class=c rects="0 0 200 15"><p rects="0 0 90 15 | 110 0 90 15" style="height: )html"
       u8R"html(30px; margin-bottom: -12px"></p><p rects="110 3 90 10" style="height: 10px"></p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 19"><p rects="0 0 90 19 | 110 0 90 11" style="height: )html"
       u8R"html(30px; margin-bottom: -12px"></p><p rects="110 -1 90 20" style="height: 20px"></p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><p rects="0 0 90 40 | 110 0 90 20" )html"
       u8R"html(style="margin-bottom: -20px">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><div rects="0 0 90 40 | 110 0 90 20">)html"
       u8R"html(<p rects="0 0 90 40 | 110 0 90 20" style="margin-bottom: -20px">ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 5 90 20" style="margin-top: 5px">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 20" style="height: 20px">)html"
       u8R"html(<img rects="0 0 9 60" width=9 height=60 style="display: block"></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 20" style="height: 20px">)html"
       u8R"html(<img rects="0 0 9 60" width=9 height=60 style="display: block"></div>)html"
       u8R"html(<p rects="0 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 0 | 0 20 90 20 | 110 20 90 0" )html"
       u8R"html(style="height: 20px"><div rects="0 0 200 20" style="column-span: all">ab</div>)html"
       u8R"html(<p rects="0 20 90 40 | 110 20 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 20 | 110 0 90 0 | 0 60 90 0" )html"
       u8R"html(style="height: 20px"><p rects="0 0 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 200 20" style="column-span: all">ab</div></div>)html"
       u8R"html(<p rects="0 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><div rects="0 0 90 20 | 110 0 90 0" )html"
       u8R"html(style="max-height: 20px"><p rects="0 0 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="0 20 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1; height: 50px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 20 | 110 0 90 0" style="height: )html"
       u8R"html(20px"><p rects="0 0 90 50 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 20 | 110 0 90 0" style="height: )html"
       u8R"html(20px"><p rects="0 0 90 50 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 0 90 20" style="break-before: column">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 20 | 110 0 90 0 | 220 0 90 0" )html"
       u8R"html(style="height: 20px"><p rects="0 0 90 50 | 110 0 90 50 | 220 0 90 20">ab<br>ab<br>ab)html"
       u8R"html(<br>ab<br><span rects="220 5 20 10">ab</span></p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 20 | 110 0 90 0" style="height: )html"
       u8R"html(20px"><p rects="0 0 90 50 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 20 90 30 | 110 0 90 20">ab<br>ab</p><p rects="110 20 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: balanced columns are high enough for the first margin",
            "[Layout][ColumnLayout][css-multicol-1:cf]")
  {
    // What's first needs the margin above it in its column too, even if it has no height.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 17"><p rects="0 17 90 0" style="margin: 17px 0"></p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 20"><div rects="0 10 90 10" style="margin-top: 10px; )html"
       u8R"html(height: 10px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 25"><div rects="0 0 90 10" style="height: 10px; )html"
       u8R"html(margin-bottom: 40px"></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 40 90 20" style="margin-top: 40px">ab)html"
       u8R"html(</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 12.5"><p rects="0 0 90 5" style="height: 5px"></p>)html"
       u8R"html(<p style="margin: 20px 0"></p></div>)html",
       u8R"html(<div class=c rects="0 0 200 17"><p rects="0 17 90 0" style="margin: 17px 0"></p>)html"
       u8R"html(<p rects="110 0 90 5" style="height: 5px"></p></div>)html",
       u8R"html(<div class=c rects="0 0 200 20"><p rects="0 17 90 0" style="margin: 17px 0"></p>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 37"><p rects="0 17 90 0" style="margin: 17px 0"></p>)html"
       u8R"html(<p rects="0 17 90 20">ab</p><p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 20"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p style="margin: 17px 0"></p></div>)html",
       u8R"html(<div class=c rects="0 0 200 37"><div rects="0 0 200 20" style="height: 20px; )html"
       u8R"html(column-span: all"></div><p rects="0 37 90 0" style="margin: 17px 0"></p></div>)html",
       u8R"html(<div class=c rects="0 0 200 30"><p rects="0 17 90 0" style="margin: 17px 0 30px">)html"
       u8R"html(</p><p rects="110 0 90 20" style="break-before: column">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: lines are clamped and trimmed once in boxes that are laid out again",
            "[Layout][ColumnLayout][css-inline-3:text-box-trim][css-overflow-4:line-clamp]")
  {
    // A box that goes to the next column, or is beside floats and moved by margins that collapse through it.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1; height: 50px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c><p rects="0 0 90 20">ab</p><p rects="110 0 90 48" style="text-box: )html"
       u8R"html(trim-both cap alphabetic; break-inside: avoid">ab<br><span rects="110 20 20 10">ab)html"
       u8R"html(</span><br>ab</p><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="110 0 90 35" style="text-box: )html"
       u8R"html(trim-start cap alphabetic"><div rects="110 0 90 35" style="break-inside: avoid">)html"
       u8R"html(<p rects="110 0 90 35">ab<br>ab</p></div></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 15" style="text-box: trim-start cap alphabetic">)html"
       u8R"html(<p rects="110 0 90 15">ab</p></div><p rects="110 15 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="0 20 90 30 | 110 0 90 33" )html"
       u8R"html(style="text-box: trim-both cap alphabetic"><p rects="0 20 90 30 | 110 0 90 33">ab)html"
       u8R"html(<br><span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span></p>)html"
       u8R"html(</div><p rects="220 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(p { margin: 0 } body { line-height: 20px } .f { float: left; width: 30px; height: )html"
      u8R"html(50px })html",
      {u8R"html(<div rects="0 10 800 15" style="text-box: trim-start cap alphabetic">)html"
       u8R"html(<div rects="0 10 30 50" class=f></div><div rects="0 10 800 15">)html"
       u8R"html(<p rects="0 10 800 15" style="margin-top: 10px">ab</p></div></div>)html",
       u8R"html(<div rects="0 10 800 55" style="text-box: trim-start cap alphabetic">)html"
       u8R"html(<div rects="0 10 30 50" class=f></div><div rects="0 10 800 35">)html"
       u8R"html(<p rects="0 10 800 35" style="margin-top: 10px"><span rects="30 10 20 10">ab</span>)html"
       u8R"html(<br>ab</p></div><p rects="0 45 800 20">ab</p></div>)html"});
    // (Chrome doesn't support `line-clamp`.)
    CheckColumnRects(
      u8R"html(p { margin: 0 } body { line-height: 20px } .f { float: left; width: 30px; height: )html"
      u8R"html(50px })html",
      {u8R"html(<div rects="0 10 800 40" style="line-clamp: 2"><div rects="0 10 30 50" class=f>)html"
       u8R"html(</div><div rects="0 10 800 40"><p rects="0 10 800 40" style="margin-top: 10px">ab)html"
       u8R"html(<br>ab<br>ab</p></div><p rects="0 50 800 0">ab</p></div>)html",
       u8R"html(<div rects="0 0 800 70" style="line-clamp: 3"><div rects="0 0 30 50" class=f></div>)html"
       u8R"html(<p rects="0 0 800 20">ab</p><div rects="0 30 800 40">)html"
       u8R"html(<p rects="0 30 800 40" style="margin-top: 10px">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 70 800 0">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1; height: 50px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c><div rects="0 0 90 50 | 110 0 90 40" style="line-clamp: 3">)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="110 0 90 40" style="break-inside: avoid">ab)html"
       u8R"html(<br>ab<br>ab<br>ab</p><p rects="110 40 90 0">ab</p></div><p rects="220 0 90 20">ab)html"
       u8R"html(</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 90 50 | 110 0 90 40" style="line-clamp: 3">)html"
       u8R"html(<p rects="0 0 90 20">ab</p><div rects="110 0 90 40" style="break-inside: avoid">)html"
       u8R"html(<p rects="110 0 90 40">ab<br>ab</p><p rects="110 40 90 0">ab</p></div>)html"
       u8R"html(<p rects="110 40 90 0">ab</p></div><p rects="220 0 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: an empty editable box is a line high in columns too",
            "[Layout][ColumnLayout][css-break-3:possible-breaks]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1; height: 50px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 20" contenteditable></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 25" contenteditable style="padding-top: 5px"></div>)html"
       u8R"html(<p rects="110 25 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="0 20 90 25" contenteditable )html"
       u8R"html(style="padding-top: 5px"></div><p rects="110 0 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: boxes that avoid breaks in one another",
            "[Layout][ColumnLayout][css-break-3:break-within]")
  {
    // The best places to break are outside them all, then in the outermost, and so on.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1; height: 50px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="110 0 90 50 | 220 0 90 40" )html"
       u8R"html(style="break-inside: avoid"><p rects="110 0 90 20">ab</p>)html"
       u8R"html(<div rects="220 0 90 40" style="break-inside: avoid"><p rects="220 0 90 20">ab</p>)html"
       u8R"html(<p rects="220 20 90 20">ab</p></div></div><p rects="330 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 90 50 | 110 0 90 40" style="break-inside: avoid">)html"
       u8R"html(<p rects="0 0 90 20">ab</p><div rects="110 0 90 40" style="break-inside: avoid">)html"
       u8R"html(<p rects="110 0 90 20">ab</p><p rects="110 20 90 20">ab</p></div></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 90 50 | 110 0 90 50 | 220 0 90 20" style="break-inside: )html"
       u8R"html(avoid"><p rects="0 0 90 20">ab</p><p rects="110 0 90 20" style="break-after: )html"
       u8R"html(avoid">ab</p><div rects="110 20 90 30 | 220 0 90 20" style="break-inside: avoid">)html"
       u8R"html(<p rects="110 20 90 20">ab</p><p rects="220 0 90 20">ab</p></div></div>)html"
       u8R"html(<p rects="220 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 90 40" style="break-inside: avoid">)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="0 20 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 0 90 20" style="break-before: avoid">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="110 0 90 40" )html"
       u8R"html(style="break-inside: avoid-column"><p rects="110 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="0 20 90 30 | 110 0 90 20" )html"
       u8R"html(style="break-inside: avoid-page"><p rects="0 20 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div><p rects="110 20 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: fieldsets with columns", "[Layout][ColumnLayout][css-multicol-1:cf]")
  {
    CheckColumnRects(
      u8R"html(fieldset { width: 300px; columns: 3; column-gap: 15px; border: 2px solid; margin: 0; )html"
      u8R"html(padding: 0; line-height: 20px } p { margin: 4px 0 } legend { padding: 0 })html",
      {u8R"html(<fieldset rects="0 0 304 66"><legend rects="2 0 20 20">ab</legend>)html"
       u8R"html(<p rects="2 24 90 20">ab</p><p rects="107 20 90 20">ab</p><p rects="107 44 90 20">ab)html"
       u8R"html(</p><p rects="212 20 90 20">ab</p><p rects="212 44 90 20">ab</p></fieldset>)html",
       u8R"html(<fieldset rects="0 0 304 94" style="height: 90px; column-fill: auto">)html"
       u8R"html(<p rects="2 24 90 20">ab</p><p rects="2 48 90 20">ab</p><legend rects="2 0 20 20">ab)html"
       u8R"html(</legend><p rects="2 72 90 20">ab</p><p rects="107 20 90 20">ab</p>)html"
       u8R"html(<p rects="107 44 90 20">ab</p></fieldset>)html",
       u8R"html(<fieldset rects="0 0 304 98"><legend rects="2 0 20 20">ab</legend>)html"
       u8R"html(<p rects="2 24 90 20">ab</p><p rects="2 48 300 20" style="column-span: all">ab</p>)html"
       u8R"html(<p rects="2 76 90 20">ab</p></fieldset>)html"});
    CheckColumnRects(
      u8R"html(fieldset { width: 300px; columns: 3; column-gap: 15px; border: 2px solid; margin: 0; )html"
      u8R"html(padding: 0; line-height: 20px; orphans: 1; widows: 1 } p { margin: 4px 0 } legend { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<fieldset rects="0 0 304 42"><legend rects="2 0 20 20" style="column-span: all">ab)html"
       u8R"html(</legend><span rects="2 25 80 10 | 107 25 80 10 | 212 25 50 10">ab ab ab ab ab ab ab )html"
       u8R"html(ab</span></fieldset>)html"});
  }

  TEST_CASE("ColumnLayout: boxes beside floats that go to the next column",
            "[Layout][ColumnLayout][css-multicol-1:cf]")
  {
    // They're beside the floats there, or none.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1; height: 50px; column-fill: auto } p { margin: 0 } .f { float: left; )html"
      u8R"html(width: 30px } .r { display: flow-root; break-inside: avoid })html",
      {u8R"html(<div class=c><div rects="0 0 30 50" class=f style="height: 50px"></div>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><div rects="110 0 90 40" class=r>)html"
       u8R"html(<p rects="110 0 90 40">ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c><div rects="0 0 30 50 | 110 0 30 30" class=f style="height: 80px">)html"
       u8R"html(</div><p rects="0 0 90 20">ab</p><div rects="140 0 60 40" class=r>)html"
       u8R"html(<p rects="140 0 60 40">ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c><div rects="0 0 30 50" class=f style="height: 50px"></div>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><div rects="110 0 40 40" class=r style="width: 40px">)html"
       u8R"html(<p rects="110 0 40 40">ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c><div rects="0 0 30 50 | 110 0 30 30" class=f style="height: 80px">)html"
       u8R"html(</div><p rects="0 0 90 20">ab</p><div rects="140 0 40 40" class=r style="width: )html"
       u8R"html(40px"><p rects="140 0 40 40">ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c><div rects="0 0 30 50" class=f style="height: 50px"></div>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><div rects="110 0 90 40" class=r>)html"
       u8R"html(<p rects="110 0 90 40">ab ab ab ab ab ab</p></div></div>)html",
       u8R"html(<div class=c><div rects="0 0 30 50" class=f style="height: 50px"></div>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><img rects="110 0 20 40" class=r width=20 height=40 )html"
       u8R"html(style="display: block"></div>)html",
       u8R"html(<div class=c><div rects="0 0 30 50" class=f style="height: 50px"></div>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><table rects="110 0 90 40" class=r cellpadding=0 )html"
       u8R"html(cellspacing=0><tr><td>ab<br>ab</table></div>)html",
       u8R"html(<div class=c><div rects="0 0 30 50" class=f style="height: 50px"></div>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><div rects="110 0 90 40" class=r style="overflow: auto; )html"
       u8R"html(height: 40px"></div></div>)html",
       u8R"html(<div class=c><div rects="0 0 30 50" class=f style="height: 50px"></div>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><hr rects="110 0 90 40" class=r style="height: 40px; )html"
       u8R"html(margin: 0; border: 0"></div>)html",
       u8R"html(<div class=c><div rects="0 0 30 50" class=f style="height: 50px"></div>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><div style="padding-top: 5px" rects="110 0 90 45">)html"
       u8R"html(<div rects="110 5 90 40" class=r style="overflow: auto; height: 40px"></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c><div rects="0 0 30 50" class=f style="height: 50px"></div>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><div rects="110 0 90 40" class=r style="break-before: )html"
       u8R"html(column"><p rects="110 0 90 40">ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c><div rects="0 0 30 50 | 110 0 30 30" class=f style="height: 80px">)html"
       u8R"html(</div><p rects="0 0 90 20">ab</p><div rects="140 0 60 40" class=r )html"
       u8R"html(style="break-before: column"><p rects="140 0 60 40">ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c><div rects="0 0 30 40" class=f style="height: 40px"></div>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><div rects="110 0 90 20" class=r style="min-width: 70px">)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div></div>)html",
       u8R"html(<div class=c><div rects="0 0 30 45" class=f style="height: 45px"></div>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><div rects="110 0 90 40" class=r style="min-width: 70px; )html"
       u8R"html(break-inside: auto"><p rects="110 0 90 40">ab<br>ab</p></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 } .f { float: left; width: 30px } .r { display: flow-root; )html"
      u8R"html(break-inside: avoid })html",
      {u8R"html(<div class=c><div rects="0 0 30 40 | 110 0 30 10" class=f style="height: 50px">)html"
       u8R"html(</div><p rects="0 0 90 20">ab</p><div rects="140 0 60 40" class=r>)html"
       u8R"html(<p rects="140 0 60 40">ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c><div rects="0 0 30 45 | 110 0 30 5" class=f style="height: 50px"></div>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><div rects="110 5 90 40" class=r style="min-width: 70px">)html"
       u8R"html(<p rects="110 5 90 40">ab<br>ab</p></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: orphans and widows", "[Layout][ColumnLayout][css-break-3:widows-orphans]")
  {
    // `orphans` counts the lines in each column, and `widows` takes a break up only as far as that lets it.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; column-fill: )html"
      u8R"html(auto } p { margin: 0 })html",
      {u8R"html(<div class=c style="height: 70px; orphans: 1; widows: 2"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="0 20 90 50 | 110 0 90 40"><span rects="0 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span></p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c style="height: 70px; orphans: 3; widows: 1"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 70 | 220 0 90 20"><span rects="110 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 25 20 10">ab</span><br><span rects="110 45 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 5 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c style="height: 50px; orphans: 3; widows: 1"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 50 | 220 0 90 40"><span rects="110 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 25 20 10">ab</span><br><span rects="220 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 25 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c style="height: 50px; orphans: 1; widows: 3"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="0 20 90 30 | 110 0 90 50 | 220 0 90 20"><span rects="0 25 20 10">ab</span>)html"
       u8R"html(<br><span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 5 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c style="height: 50px; orphans: 1; widows: 4"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="0 20 90 30 | 110 0 90 50 | 220 0 90 40"><span rects="0 25 20 10">ab</span>)html"
       u8R"html(<br><span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 5 20 10">ab</span><br><span rects="220 25 20 10">ab</span></p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c style="height: 50px; orphans: 1; widows: 3">)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 50 | 220 0 90 20"><span rects="0 5 20 10">ab</span>)html"
       u8R"html(<br><span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 5 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c style="height: 50px; orphans: 1; widows: 3">)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 50 | 220 0 90 20"><span rects="0 5 20 10">ab</span>)html"
       u8R"html(<br><span rects="0 25 20 10">ab</span><br><span rects="110 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 25 20 10">ab</span><br><span rects="220 5 20 10">ab</span></p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c style="height: 70px; orphans: 1; widows: 4">)html"
       u8R"html(<p rects="0 0 90 70 | 110 0 90 70 | 220 0 90 20"><span rects="0 5 20 10">ab</span>)html"
       u8R"html(<br><span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 45 20 10">ab</span><br><span rects="220 5 20 10">ab</span></p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c style="height: 70px; orphans: 3; widows: 1"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="0 20 90 20">ab</p><p rects="110 0 90 70 | 220 0 90 40">)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 45 20 10">ab</span><br><span rects="220 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 25 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c style="height: 70px; orphans: 1; widows: 2">)html"
       u8R"html(<p rects="0 0 90 20" style="break-after: avoid">ab</p>)html"
       u8R"html(<p rects="0 20 90 50 | 110 0 90 40"><span rects="0 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span></p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c style="height: 70px; orphans: 2; widows: 2">)html"
       u8R"html(<p rects="0 0 90 20" style="break-after: avoid">ab</p>)html"
       u8R"html(<p rects="0 20 90 50 | 110 0 90 20"><span rects="0 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="0 45 20 10">ab</span><br><span rects="110 5 20 10">ab</span></p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c style="height: 50px; column-fill: auto; orphans: 3">)html"
       u8R"html(<p rects="0 0 90 20">ab</p><div rects="110 0 90 45" style="padding-top: 5px">)html"
       u8R"html(<p rects="110 5 90 40"><span rects="110 10 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 30 20 10">ab</span></p></div></div>)html",
       u8R"html(<div class=c style="height: 50px; column-fill: auto; widows: 2">)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 40"><span rects="0 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span></p>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 30" style="height: 30px"></div>)html"
       u8R"html(<p rects="110 0 90 80" style="orphans: 3">ab<br>ab<br><span rects="110 45 20 10">ab)html"
       u8R"html(</span><br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 70"><div rects="0 0 90 30" style="height: 30px"></div>)html"
       u8R"html(<p rects="0 30 90 40 | 110 0 90 40" style="orphans: 2">ab<br>ab<br>)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 70"><div rects="0 0 90 30" style="height: 30px"></div>)html"
       u8R"html(<p rects="0 30 90 40 | 110 0 90 60" style="orphans: 2; widows: 2">ab<br>ab<br>)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br>ab<br>ab</p></div>)html"});
    // A paragraph that can't keep both moves to the next column whole if there's a place to break before it,
    // or makes balanced columns high enough for it. (Chrome breaks it with too few lines after the break.)
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; column-fill: )html"
      u8R"html(auto } p { margin: 0 })html",
      {u8R"html(<div class=c style="height: 50px; orphans: 1; widows: 2"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 40"><span rects="110 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 25 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c style="height: 70px; orphans: 2; widows: 2"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 60"><span rects="110 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 25 20 10">ab</span><br><span rects="110 45 20 10">ab</span></p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c style="height: 70px; orphans: 1; widows: 3"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 60"><span rects="110 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 25 20 10">ab</span><br><span rects="110 45 20 10">ab</span></p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c style="height: 70px; orphans: 1; widows: 4"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 70 | 220 0 90 60"><span rects="110 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 5 20 10">ab</span><br><span rects="220 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 45 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c style="height: 70px; orphans: 2; widows: 3"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 70 | 220 0 90 40"><span rects="110 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 25 20 10">ab</span><br><span rects="220 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 25 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c style="height: 90px; orphans: 2; widows: 3"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 80"><span rects="110 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 25 20 10">ab</span><br><span rects="110 45 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 65 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c style="height: 90px; orphans: 3; widows: 3"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 80"><span rects="110 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 25 20 10">ab</span><br><span rects="110 45 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 65 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c style="height: 90px; orphans: 2; widows: 2"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style="break-after: avoid">ab</p><p rects="110 20 90 60">)html"
       u8R"html(<span rects="110 25 20 10">ab</span><br><span rects="110 45 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 65 20 10">ab</span></p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c style="height: 50px; column-fill: auto; widows: 3">)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="110 0 90 50 | 220 0 90 40">)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="220 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="220 25 20 10">ab</span></p><p rects="330 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px } .t { columns: )html"
      u8R"html(3; column-gap: 10px } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 87" style="orphans: 3">)html"
       u8R"html(<p rects="0 0 90 87" style="padding-top: 7px"><span rects="0 12 20 10">ab</span><br>)html"
       u8R"html(<span rects="0 32 20 10">ab</span><br><span rects="0 52 20 10">ab</span><br>)html"
       u8R"html(<span rects="0 72 20 10">ab</span></p></div>)html"});
    CheckColumnRects(
      u8".c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px } p { margin: 0 }",
      {u8R"html(<div class=c rects="0 0 200 80" style="orphans: 3; widows: 3">)html"
       u8R"html(<span rects="0 5 20 10">ab</span><br><span rects="0 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="0 45 20 10">ab</span><br><span rects="0 65 20 10">ab</span></div>)html",
       u8R"html(<div class=c rects="0 0 200 100" style="orphans: 3; widows: 3">)html"
       u8R"html(<span rects="0 5 20 10">ab</span><br><span rects="0 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="0 45 20 10">ab</span><br><span rects="0 65 20 10">ab</span><br>)html"
       u8R"html(<span rects="0 85 20 10">ab</span></div>)html",
       u8R"html(<div class=c rects="0 0 200 74" style="orphans: 2; widows: 2">)html"
       u8R"html(<p style="padding: 7px 0" rects="0 0 90 74"><span rects="0 12 20 10">ab</span><br>)html"
       u8R"html(<span rects="0 32 20 10">ab</span><br><span rects="0 52 20 10">ab</span></p></div>)html"});
  }

  TEST_CASE("ColumnLayout: balanced columns are high enough for the lines that stay together",
            "[Layout][ColumnLayout][css-break-3:widows-orphans][css-multicol-1:cf]")
  {
    // Only a paragraph's first lines and its last have to: one it goes on with in a column can go back alone.
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .b { height: 30px } p { margin: 0 })html",
      {u8R"html(<div rects="0 0 320 60" class=m><div rects="0 0 100 10" style="height: 10px"></div>)html"
       u8R"html(<p rects="0 10 100 50 | 110 0 100 60 | 220 0 100 60">line1<br>line2<br>line3)html"
       u8R"html(<br>line4<br>line5<br>line6<br>line7<br>line8</p></div>)html",
       u8R"html(<div rects="0 0 320 70" class=m><div rects="0 0 100 30" style="height: 30px"></div>)html"
       u8R"html(<p rects="0 30 100 40 | 110 0 100 70 | 220 0 100 60">line1<br>line2<br>line3)html"
       u8R"html(<br>line4<br>line5<br>line6<br>line7<br>line8</p></div>)html",
       u8R"html(<div rects="0 0 320 80" class=m><div rects="0 0 100 50" style="height: 50px"></div>)html"
       u8R"html(<p rects="110 0 100 80 | 220 0 100 80">line1<br>line2<br>line3<br>line4<br>line5)html"
       u8R"html(<br>line6<br>line7<br>line8</p></div>)html",
       u8R"html(<div rects="0 0 320 80" class=m><div rects="0 0 100 70" style="height: 70px"></div>)html"
       u8R"html(<p rects="110 0 100 80 | 220 0 100 80">line1<br>line2<br>line3<br>line4<br>line5)html"
       u8R"html(<br>line6<br>line7<br>line8</p></div>)html",
       u8R"html(<div rects="0 0 320 40" class=m><p rects="0 0 100 40 | 110 0 100 40">line1<br>line2)html"
       u8R"html(<br>line3<br>line4</p></div>)html",
       u8R"html(<div rects="0 0 320 40" class=m><p rects="0 0 100 40 | 110 0 100 40 | 220 0 100 )html"
       u8R"html(40">line1<br>line2<br>line3<br>line4<br>line5<br>line6</p></div>)html",
       u8R"html(<div rects="0 0 320 60" class=m><p rects="0 0 100 60 | 110 0 100 60 | 220 0 100 )html"
       u8R"html(40">line1<br>line2<br>line3<br>line4<br>line5<br>line6<br>line7</p></div>)html",
       u8R"html(<div rects="0 0 320 60" class=m><p rects="0 0 100 60 | 110 0 100 60 | 220 0 100 )html"
       u8R"html(60">line1<br>line2<br>line3<br>line4<br>line5<br>line6<br>line7<br>line8<br>line9)html"
       u8R"html(</p></div>)html",
       u8R"html(<div rects="0 0 320 80" class=m><p rects="0 0 100 80 | 110 0 100 80 | 220 0 100 )html"
       u8R"html(40">line1<br>line2<br>line3<br>line4<br>line5<br>line6<br>line7<br>line8<br>line9)html"
       u8R"html(<br>line10</p></div>)html",
       u8R"html(<div rects="0 0 320 80" class=m><p rects="0 0 100 80 | 110 0 100 80 | 220 0 100 )html"
       u8R"html(60">line1<br>line2<br>line3<br>line4<br>line5<br>line6<br>line7<br>line8<br>line9)html"
       u8R"html(<br>line10<br>line11</p></div>)html",
       u8R"html(<div rects="0 0 320 100" class=m><p rects="0 0 100 60">line1<br>line2<br>line3</p>)html"
       u8R"html(<p rects="0 60 100 40 | 110 0 100 40">line1<br>line2<br>line3<br>line4</p>)html"
       u8R"html(<p rects="110 40 100 60 | 220 0 100 40">line1<br>line2<br>line3<br>line4<br>line5)html"
       u8R"html(</p></div>)html",
       u8R"html(<div rects="0 0 320 80" class=m>line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="110 0 100 30" class=b></div>line1<br>line2<br>line3<br>line4<br>line5)html"
       u8R"html(</div>)html",
       u8R"html(<div rects="0 0 320 100" class=m><div rects="0 0 100 30" class=b></div>)html"
       u8R"html(<div rects="0 30 100 70 | 110 0 100 100 | 220 0 100 100">line1<br>line2<br>line3)html"
       u8R"html(<br>line4<br>line5<div rects="110 40 100 30" class=b></div>line1<br>line2<br>line3)html"
       u8R"html(<br>line4<br>line5</div></div>)html",
       u8R"html(<div rects="0 0 320 110" class=m style="columns: 2"><div rects="0 0 155 30" class=b>)html"
       u8R"html(</div><p rects="0 30 155 80 | 165 0 155 100">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<br>line5<br>line6<br>line7<br>line8<br>line9</p></div>)html",
       u8R"html(<div rects="0 0 430 70" class=m style="columns: 4; width: 430px">)html"
       u8R"html(<div rects="0 0 100 30" class=b></div><p rects="0 30 100 40 | 110 0 100 70 | 220 0 )html"
       u8R"html(100 70 | 330 0 100 60">line1<br>line2<br>line3<br>line4<br>line5<br>line6<br>line7)html"
       u8R"html(<br>line8<br>line9<br>line10<br>line11</p></div>)html",
       u8R"html(<div rects="0 0 320 100" class=m><h4 rects="0 0 100 20" style="margin: 0; )html"
       u8R"html(break-after: avoid">Head</h4><p rects="0 20 100 80">line1<br>line2<br>line3<br>line4)html"
       u8R"html(</p><h4 rects="110 0 100 20" style="margin: 0; break-after: avoid">Head</h4>)html"
       u8R"html(<p rects="110 20 100 80 | 220 0 100 40">line1<br>line2<br>line3<br>line4<br>line5)html"
       u8R"html(</p></div>)html",
       u8R"html(<div rects="0 0 320 80" class=m><p rects="0 0 100 80">line1<br>line2<br>line3)html"
       u8R"html(<br>line4</p><p rects="110 0 100 60" style="break-inside: avoid">line1<br>line2)html"
       u8R"html(<br>line3</p><p rects="220 0 100 80">line1<br>line2<br>line3<br>line4</p></div>)html"});
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .b { height: 30px } p { margin: 0 } .m { orphans: 1; widows: 1 })html",
      {u8R"html(<div rects="0 0 320 80" class=m><div rects="0 0 100 30" class=b></div>)html"
       u8R"html(<p rects="0 30 100 50 | 110 0 100 80 | 220 0 100 20">line1<br>line2<br>line3)html"
       u8R"html(<br>line4<br>line5<br>line6<br>line7</p><p rects="220 20 100 60">line1<br>line2)html"
       u8R"html(<br>line3</p></div>)html"});
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .b { height: 30px } p { margin: 0 } .m { orphans: 1; widows: 2 })html",
      {u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 30" class=b></div>)html"
       u8R"html(<p rects="0 30 100 60 | 110 0 100 80">line1<br>line2<br>line3<br>line4<br>line5)html"
       u8R"html(<br>line6<br>line7</p><p rects="220 0 100 60">line1<br>line2<br>line3</p></div>)html"});
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .b { height: 30px } p { margin: 0 } .m { orphans: 2; widows: 1 })html",
      {u8R"html(<div rects="0 0 320 80" class=m><div rects="0 0 100 30" class=b></div>)html"
       u8R"html(<p rects="0 30 100 50 | 110 0 100 80 | 220 0 100 20">line1<br>line2<br>line3)html"
       u8R"html(<br>line4<br>line5<br>line6<br>line7</p><p rects="220 20 100 60">line1<br>line2)html"
       u8R"html(<br>line3</p></div>)html"});
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .b { height: 30px } p { margin: 0 } .m { orphans: 3; widows: 1 })html",
      {u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 30" class=b></div>)html"
       u8R"html(<p rects="0 30 100 60 | 110 0 100 80">line1<br>line2<br>line3<br>line4<br>line5)html"
       u8R"html(<br>line6<br>line7</p><p rects="220 0 100 60">line1<br>line2<br>line3</p></div>)html"});
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .b { height: 30px } p { margin: 0 } .m { orphans: 1; widows: 3 })html",
      {u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 30" class=b></div>)html"
       u8R"html(<p rects="0 30 100 60 | 110 0 100 80">line1<br>line2<br>line3<br>line4<br>line5)html"
       u8R"html(<br>line6<br>line7</p><p rects="220 0 100 60">line1<br>line2<br>line3</p></div>)html"});
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .b { height: 30px } p { margin: 0 } .m { orphans: 3; widows: 3 })html",
      {u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 30" class=b></div>)html"
       u8R"html(<p rects="0 30 100 60 | 110 0 100 80">line1<br>line2<br>line3<br>line4<br>line5)html"
       u8R"html(<br>line6<br>line7</p><p rects="220 0 100 60">line1<br>line2<br>line3</p></div>)html"});
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .b { height: 30px } p { margin: 0 } .m { orphans: 4; widows: 2 })html",
      {u8R"html(<div rects="0 0 320 100" class=m><div rects="0 0 100 30" class=b></div>)html"
       u8R"html(<p rects="110 0 100 100 | 220 0 100 40">line1<br>line2<br>line3<br>line4<br>line5)html"
       u8R"html(<br>line6<br>line7</p><p rects="220 40 100 60">line1<br>line2<br>line3</p></div>)html"});
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .b { height: 30px } p { margin: 0 } p { margin: 10px 0 })html",
      {u8R"html(<div rects="0 0 320 90" class=m><p rects="0 10 100 80 | 110 0 100 40">line1<br>line2)html"
       u8R"html(<br>line3<br>line4<br>line5</p><p rects="110 50 100 40 | 220 0 100 80">line1)html"
       u8R"html(<br>line2<br>line3<br>line4<br>line5<br>line6</p></div>)html"});
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .b { height: 30px } p { margin: 0 } p { padding: 5px 0; )html"
      u8R"html(border-bottom: 2px solid })html",
      {u8R"html(<div rects="0 0 320 92" class=m><p rects="0 0 100 92 | 110 0 100 47">line1<br>line2)html"
       u8R"html(<br>line3<br>line4<br>line5</p><p rects="110 47 100 45 | 220 0 100 87">line1)html"
       u8R"html(<br>line2<br>line3<br>line4<br>line5<br>line6</p></div>)html"});
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .b { height: 30px } p { margin: 0 } p::first-line { line-height: )html"
      u8R"html(34px })html",
      {u8R"html(<div rects="0 0 320 94" class=m><p rects="0 0 100 94 | 110 0 100 40">line1<br>line2)html"
       u8R"html(<br>line3<br>line4<br>line5</p><p rects="110 40 100 54 | 220 0 100 60">line1)html"
       u8R"html(<br>line2<br>line3<br>line4<br>line5</p></div>)html"});
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .b { height: 30px } p { margin: 0 } p { line-height: 17px })html",
      {u8R"html(<div rects="0 0 320 68" class=m><p rects="0 0 100 68 | 110 0 100 34">line1<br>line2)html"
       u8R"html(<br>line3<br>line4<br>line5<br>line6</p><p rects="110 34 100 34 | 220 0 100 )html"
       u8R"html(51">line1<br>line2<br>line3<br>line4<br>line5</p></div>)html"});
    // With too few for `orphans` and `widows` both, all of them stay together.
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .b { height: 30px } p { margin: 0 })html",
      {u8R"html(<div rects="0 0 320 60" class=m><p rects="0 0 100 60">line1<br>line2<br>line3</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div rects="0 0 320 60" class=m><p rects="0 0 100 60 | 110 0 100 40">line1<br>line2)html"
       u8R"html(<br>line3<br>line4<br>line5</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: `overflow: hidden` only keeps a box with a height together",
            "[Layout][ColumnLayout][css-break-3:monolithic]")
  {
    // (Chrome doesn't break one with an auto height either.)
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; column-fill: )html"
      u8R"html(auto; orphans: 1; widows: 1; height: 50px } p { margin: 0 })html",
      {u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="0 20 90 30 | 110 0 90 40" )html"
       u8R"html(style="overflow: hidden"><span rects="0 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="0 20 90 30 | 110 0 90 40" )html"
       u8R"html(style="overflow-x: hidden; overflow-y: clip"><span rects="0 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="110 0 90 60" style="overflow: )html"
       u8R"html(hidden; height: 60px"><span rects="110 5 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 25 20 10">ab</span><br><span rects="110 45 20 10">ab</span></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c style="height: 50px; column-fill: auto"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 30 | 110 0 90 20" style="overflow: hidden">)html"
       u8R"html(<p rects="0 20 90 20">ab</p><p rects="110 0 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: size containment, blocks in inline boxes and spanners",
            "[Layout][ColumnLayout][css-multicol-1:cf]")
  {
    CheckColumnRects(
      u8R"html(.m { width: 300px; columns: 3; column-gap: 15px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1 } .b { height: 30px } .s { column-span: all; height: 25px; margin: 10px 0 )html"
      u8R"html(} p { margin: 6px 0 })html",
      {u8R"html(<div rects="0 0 300 60" class=m><div rects="0 0 90 60" style="height: 60px; )html"
       u8R"html(break-inside: avoid"></div><p rects="105 0 90 60 | 210 0 90 20">ab ab ab ab ab ab ab )html"
       u8R"html(ab ab ab ab ab</p></div>)html",
       u8R"html(<div rects="0 0 300 51.672" class=m><div rects="0 0 90 15 | 105 0 90 15" class=b )html"
       u8R"html(style="margin-bottom: 15px"></div><div rects="0 15 300 25" class=s style="margin: )html"
       u8R"html(0"></div><div rects="0 45 90 6.672 | 105 40 90 11.672 | 210 40 90 11.656" class=b )html"
       u8R"html(style="margin-top: 5px"></div></div>)html",
       u8R"html(<div rects="0 0 300 45" class=m><span rects="0 5 80 10 | 0 20 90 25 | 105 0 90 45 | )html"
       u8R"html(210 0 90 25 | 210 30 50 10">ab ab ab <div rects="0 20 90 25 | 105 0 90 45 | 210 0 90 )html"
       u8R"html(25"><div rects="0 20 90 25" style="height: 25px; break-inside: avoid"></div>)html"
       u8R"html(<div rects="105 0 90 25" style="height: 25px; break-inside: avoid"></div>)html"
       u8R"html(<div rects="210 0 90 25" style="height: 25px; break-inside: avoid"></div>)html"
       u8R"html(</div> ab ab</span></div>)html",
       u8R"html(<div rects="0 0 300 26.672" class=m><div rects="0 0 90 26.672 | 105 0 90 3.328" )html"
       u8R"html(class=b></div><div rects="105 3.328 90 20" style="contain: size; height: 20px">)html"
       u8R"html(<div rects="105 3.328 90 50" style="height: 50px"></div></div>)html"
       u8R"html(<div rects="105 23.328 90 3.344 | 210 0 90 26.656" class=b></div></div>)html",
       u8R"html(<div rects="0 0 300 40" class=m><div rects="0 0 90 20" class=b style="height: 20px">)html"
       u8R"html(</div><div rects="105 0 90 40"><span rects="105 0 0 0 | 105 0 90 40 | 105 40 0 0">)html"
       u8R"html(<div rects="105 0 90 40" style="height: 40px; break-inside: avoid"></div></span>)html"
       u8R"html(</div><div rects="210 0 90 30" class=b></div></div>)html",
       u8R"html(<div rects="0 0 300 50" class=m><div rects="0 0 90 10" style="height: 10px"></div>)html"
       u8R"html(<div rects="0 10 90 35" style="contain: size; height: 35px"></div>)html"
       u8R"html(<div rects="0 45 90 5 | 105 0 90 10" style="height: 15px"></div>)html"
       u8R"html(<div rects="105 10 90 40" style="contain: size; height: 40px"></div>)html"
       u8R"html(<div rects="210 0 90 10" style="height: 10px"></div></div>)html",
       u8R"html(<div rects="0 0 300 151" class=m><p rects="0 6 90 145 | 105 0 90 20">ab ab ab ab ab )html"
       u8R"html(ab ab ab ab ab ab ab ab ab ab ab ab ab ab ab ab ab ab ab</p>)html"
       u8R"html(<div rects="105 26 90 45" style="contain: size; height: 45px"></div>)html"
       u8R"html(<p rects="105 77 90 74 | 210 0 90 100">ab ab ab ab ab ab ab ab ab ab ab ab ab ab ab )html"
       u8R"html(ab ab ab ab ab ab ab ab ab</p><div rects="210 106 90 45" style="contain: size; )html"
       u8R"html(height: 45px"></div></div>)html",
       u8R"html(<div rects="0 0 300 45" class=m><div rects="0 0 90 30" class=b></div>)html"
       u8R"html(<div rects="105 0 90 45" style="contain: size; height: 45px"></div>)html"
       u8R"html(<div rects="210 0 90 30" class=b></div><div rects="210 30 90 15" style="contain: )html"
       u8R"html(size; height: 15px"></div></div>)html",
       u8R"html(<div rects="0 0 300 60.672" class=m><div rects="0 0 90 30" class=b></div>)html"
       u8R"html(<div rects="0 30 30 30.672 | 105 0 30 9.328" style="float: left; width: 30px; )html"
       u8R"html(height: 40px"></div><div rects="0 30 90 30" class=b></div>)html"
       u8R"html(<div rects="0 60 90 0.672 | 105 0 90 29.328" class=b></div>)html"
       u8R"html(<p rects="105 35.328 90 25.344 | 210 0 90 60">ab ab ab ab ab ab ab ab ab ab ab ab)html"
       u8R"html(</p></div>)html",
       u8R"html(<div rects="0 0 300 50" class=m><div rects="0 0 90 10 | 105 0 90 10 | 210 0 90 10" )html"
       u8R"html(class=b></div><div rects="0 20 300 0" style="column-span: all; margin: 10px 0 20px">)html"
       u8R"html(</div><div rects="0 40 90 10 | 105 40 90 10 | 210 40 90 10" class=b></div></div>)html",
       u8R"html(<div rects="0 0 300 60" class=m style="height: 60px; column-fill: auto; widows: 2">)html"
       u8R"html(<span rects="0 5 20 10 | 0 25 20 10 | 0 40 90 15 | 105 5 20 10 | 105 25 20 10">ab)html"
       u8R"html(<br>ab<br><div rects="0 40 90 15" style="height: 15px"></div>ab<br>ab</span></div>)html",
       u8R"html(<div rects="0 0 300 50" class=m style="height: 50px; column-fill: auto">)html"
       u8R"html(<span rects="0 5 20 10 | 0 25 20 10 | 105 0 90 30 | 105 35 20 10">ab<br>ab)html"
       u8R"html(<div rects="105 0 90 30" class=b style="margin-top: 15px"></div>ab</span></div>)html"});
  }

  TEST_CASE("ColumnLayout: what's after content too tall for its column",
            "[Layout][ColumnLayout][css-break-3:box-splitting]")
  {
    // The box it's in is as high as it there, and goes on in the next column, but for a bottom border and
    // padding that fit beside it.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; height: 50px; )html"
      u8R"html(column-fill: auto } .b { height: auto; column-fill: balance } p { margin: 0 } img { )html"
      u8R"html(display: block })html",
      {u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 50 | 110 0 90 70 | 220 0 90 5" )html"
       u8R"html(style="padding: 5px"><img rects="115 0 20 70" width=20 height=70></div>)html"
       u8R"html(<p rects="220 5 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 70 | 110 0 90 5" )html"
       u8R"html(style="padding-bottom: 5px"><img rects="0 0 20 70" width=20 height=70></div>)html"
       u8R"html(<p rects="110 5 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 70 | 110 0 90 5" )html"
       u8R"html(style="border-bottom: 5px solid"><img rects="0 0 20 70" width=20 height=70></div>)html"
       u8R"html(<p rects="110 5 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 70 | 110 0 90 8" )html"
       u8R"html(style="padding-bottom: 3px"><div rects="0 0 90 70 | 110 0 90 5" )html"
       u8R"html(style="padding-bottom: 5px"><img rects="0 0 20 70" width=20 height=70></div></div>)html"
       u8R"html(<p rects="110 8 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 70 | 110 0 90 5" style="height: )html"
       u8R"html(75px"><img rects="0 0 20 70" width=20 height=70></div><p rects="110 5 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 70 | 110 0 90 25" style="height: )html"
       u8R"html(90px; padding-bottom: 5px"><img rects="0 0 20 70" width=20 height=70></div>)html"
       u8R"html(<p rects="110 25 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 65" style="height: 60px; )html"
       u8R"html(padding-bottom: 5px"><img rects="0 0 20 70" width=20 height=70></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 60" style="height: 60px">)html"
       u8R"html(<img rects="0 0 20 70" width=20 height=70></div><p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 35" style="height: 30px; )html"
       u8R"html(padding-bottom: 5px"><img rects="0 0 20 70" width=20 height=70></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><p rects="0 0 90 70 | 110 0 90 5" )html"
       u8R"html(style="padding-bottom: 5px; line-height: 70px"><span rects="0 30 20 10">ab</span>)html"
       u8R"html(</p><p rects="110 5 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 70 | 110 0 90 60" )html"
       u8R"html(style="padding-bottom: 60px"><img rects="0 0 20 70" width=20 height=70></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 70 | 220 0 90 5" style="padding-bottom: 5px">)html"
       u8R"html(<img rects="110 0 20 70" width=20 height=70></div><p rects="220 5 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 70 | 110 0 90 5" )html"
       u8R"html(style="padding-bottom: 5px"><img rects="0 0 20 70" width=20 height=70 )html"
       u8R"html(style="margin-bottom: 10px"></div><p rects="110 5 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 70 | 110 0 90 35" )html"
       u8R"html(style="padding-bottom: 5px; min-height: 100px">)html"
       u8R"html(<img rects="0 0 20 70" width=20 height=70></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 70 | 110 0 90 5" )html"
       u8R"html(style="padding-bottom: 5px"><img rects="0 0 20 70" width=20 height=70>)html"
       u8R"html(<p rects="110 0 90 0"></p></div><p rects="110 5 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 70 | 110 0 90 5">)html"
       u8R"html(<div rects="0 0 90 70 | 110 0 90 5" style="padding-bottom: 5px">)html"
       u8R"html(<img rects="0 0 20 70" width=20 height=70></div></div><p rects="110 5 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 70 | 110 0 90 5" )html"
       u8R"html(style="padding-bottom: 5px; break-after: column">)html"
       u8R"html(<img rects="0 0 20 70" width=20 height=70></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 53" style="height: 48px; )html"
       u8R"html(padding-bottom: 5px"><img rects="0 0 20 70" width=20 height=70></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div style="height: 48px; padding-bottom: 25px">)html"
       u8R"html(<img rects="0 0 20 70" width=20 height=70></div><p rects="110 25 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 70" style="height: 65px; )html"
       u8R"html(padding-bottom: 5px"><img rects="0 0 20 70" width=20 height=70></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 66 | 110 0 90 5" style="height: )html"
       u8R"html(66px; padding-bottom: 5px"><img rects="0 0 20 70" width=20 height=70></div>)html"
       u8R"html(<p rects="110 5 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 70 | 110 0 90 5" style="height: )html"
       u8R"html(70px; padding-bottom: 5px"><img rects="0 0 20 70" width=20 height=70></div>)html"
       u8R"html(<p rects="110 5 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 70 | 110 0 90 35" style="height: )html"
       u8R"html(100px; padding-bottom: 5px"><img rects="0 0 20 70" width=20 height=70>)html"
       u8R"html(<img rects="110 0 20 60" width=20 height=60></div><p rects="220 0 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 70 | 110 0 90 59" style="height: )html"
       u8R"html(125px; padding-bottom: 4px"><img rects="0 0 20 70" width=20 height=70>)html"
       u8R"html(<img rects="110 0 20 60" width=20 height=60></div><p rects="220 0 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 62" style="height: 60px; )html"
       u8R"html(padding-bottom: 2px"><div rects="0 0 90 65" style="height: 60px; padding-bottom: )html"
       u8R"html(5px"><img rects="0 0 20 70" width=20 height=70></div></div><p rects="110 0 90 20">ab)html"
       u8R"html(</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: top borders and padding too tall for a column",
            "[Layout][ColumnLayout][css-break-3:box-splitting]")
  {
    // They overflow it, and the content starts the next one.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; height: 50px; )html"
      u8R"html(column-fill: auto } .b { height: auto; column-fill: balance } p { margin: 0 } img { )html"
      u8R"html(display: block })html",
      {u8R"html(<div class=c rects="0 0 200 50"><p rects="0 0 90 60 | 110 0 90 20" )html"
       u8R"html(style="padding-top: 60px">ab</p><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><p rects="0 0 90 60" style="padding-top: 60px"></p>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><p rects="0 0 90 60 | 110 0 90 5" style="border-top: )html"
       u8R"html(60px solid; border-bottom: 5px solid"></p><p rects="110 5 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><p rects="0 0 90 60 | 110 0 90 25" )html"
       u8R"html(style="border-top: 60px solid; border-bottom: 5px solid; height: 20px"></p>)html"
       u8R"html(<p rects="110 25 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 50 | 110 0 90 50" )html"
       u8R"html(style="padding-top: 30px"><p rects="110 0 90 50" style="padding-top: 30px">)html"
       u8R"html(<span rects="110 35 20 10">ab</span></p></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div rects="0 0 90 60 | 110 0 90 60 | 220 0 90 20" )html"
       u8R"html(style="padding-top: 60px"><p rects="110 0 90 60 | 220 0 90 20" style="padding-top: )html"
       u8R"html(60px"><span rects="220 5 20 10">ab</span></p></div><p rects="220 20 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><p rects="0 0 90 60 | 110 0 90 50 | 220 0 90 50" )html"
       u8R"html(style="padding-top: 60px; height: 100px">ab</p><p rects="330 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 60 | 220 0 90 50 | 330 0 90 50" style="padding-top: 60px; height: )html"
       u8R"html(100px">ab</p><p rects="440 0 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: boxes end with their content before a spanner in them",
            "[Layout][ColumnLayout][css-multicol-1:column-span]")
  {
    // With the margins above it if they can't be the box's too, and not past a height of its own.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; height: 50px; )html"
      u8R"html(column-fill: auto } .b { height: auto; column-fill: balance } p { margin: 0 } img { )html"
      u8R"html(display: block })html",
      {u8R"html(<div class="c b" rects="0 0 200 80"><div rects="0 0 90 23 | 110 0 90 0 | 0 60 90 0" )html"
       u8R"html(style="height: 20px; border-bottom: 3px solid"><p rects="0 0 90 40 | 110 0 90 40">ab)html"
       u8R"html(<br>ab<br>ab<br>ab</p><div rects="0 40 200 20" style="column-span: all">ab</div>)html"
       u8R"html(</div><p rects="0 60 90 20">ab</p></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 80"><div rects="0 0 90 20 | 110 0 90 0 | 0 60 90 0" )html"
       u8R"html(style="height: 20px"><p rects="0 0 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 200 20" style="column-span: all">ab</div><p rects="0 60 90 20">ab)html"
       u8R"html(</p></div><p rects="0 60 90 20">ab</p></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 80"><div rects="0 0 90 40 | 110 0 90 20 | 0 60 90 0" )html"
       u8R"html(style="height: 60px"><p rects="0 0 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 200 20" style="column-span: all">ab</div><p rects="0 60 90 20">ab)html"
       u8R"html(</p></div><p rects="0 60 90 20">ab</p></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 80"><div rects="0 0 90 40 | 110 0 90 40 | 0 60 90 )html"
       u8R"html(20" style="height: 100px"><p rects="0 0 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab)html"
       u8R"html(</p><div rects="0 40 200 20" style="column-span: all">ab</div>)html"
       u8R"html(<p rects="0 60 90 20">ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 80"><div rects="0 0 90 40 | 110 0 90 0 | 0 60 90 0">)html"
       u8R"html(<div style="float: left; width: 10px; height: 70px" rects="0 0 10 40 | 110 0 10 30">)html"
       u8R"html(</div><p rects="0 0 90 40">ab<br>ab</p><div rects="0 40 200 20" style="column-span: )html"
       u8R"html(all">ab</div></div><p rects="0 60 90 20">ab</p></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 60"><div rects="0 0 90 20">)html"
       u8R"html(<p rects="0 0 90 20" style="margin-bottom: 10px">ab</p></div>)html"
       u8R"html(<div rects="0 20 200 20" style="column-span: all">ab</div><p rects="0 40 90 20">ab)html"
       u8R"html(</p></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 41"><div rects="0 0 90 1 | 0 21 90 1" style="border: )html"
       u8R"html(1px solid"><div rects="0 1 200 20" style="column-span: all">ab</div></div>)html"
       u8R"html(<p rects="110 21 90 20">ab</p></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 40"><div rects="0 0 90 0 | 0 20 90 0">)html"
       u8R"html(<div rects="0 0 200 20" style="column-span: all">ab</div></div>)html"
       u8R"html(<p rects="0 20 90 20">ab</p></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 80"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 0 | 0 40 90 40"><div rects="0 20 200 20" style="column-span: )html"
       u8R"html(all">ab</div><p rects="0 40 90 40">ab<br>ab</p></div><p rects="110 40 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class="c b" rects="0 0 200 80" style="orphans: 1; widows: 1">)html"
       u8R"html(<div rects="0 0 90 40 | 110 0 90 30 | 0 60 90 5" style="padding-bottom: 5px">)html"
       u8R"html(<p rects="0 0 90 40 | 110 0 90 20" style="margin-bottom: 10px">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 200 20" style="column-span: all">ab</div></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 80" style="orphans: 1; widows: 1">)html"
       u8R"html(<div rects="0 0 90 40 | 110 0 90 20 | 0 60 90 5" style="padding-bottom: 5px">)html"
       u8R"html(<div rects="0 0 90 40 | 110 0 90 20 | 0 60 90 0">)html"
       u8R"html(<p rects="0 0 90 40 | 110 0 90 20" style="margin-bottom: 10px">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 200 20" style="column-span: all">ab</div></div></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 80" style="orphans: 1; widows: 1">)html"
       u8R"html(<div rects="0 0 90 40 | 110 0 90 20 | 0 60 90 5" style="padding-bottom: 5px">)html"
       u8R"html(<div rects="0 0 90 40 | 110 0 90 20 | 0 60 90 0" style="min-height: 5px">)html"
       u8R"html(<p rects="0 0 90 40 | 110 0 90 20" style="margin-bottom: 10px">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 200 20" style="column-span: all">ab</div></div></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 60" style="orphans: 1; widows: 1">)html"
       u8R"html(<div rects="0 0 90 0 | 0 20 90 30 | 110 20 90 0" style="height: 30px">)html"
       u8R"html(<div rects="0 0 200 20" style="column-span: all">ab</div>)html"
       u8R"html(<p rects="0 20 90 40 | 110 20 90 20">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 80" style="orphans: 1; widows: 1">)html"
       u8R"html(<div rects="0 0 90 20 | 0 40 90 10 | 110 40 90 0" style="height: 30px">)html"
       u8R"html(<p rects="0 0 90 20">ab</p><div rects="0 20 200 20" style="column-span: all">ab)html"
       u8R"html(</div><p rects="0 40 90 40 | 110 40 90 20">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 50 90 20">ab</p></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 120" style="orphans: 1; widows: 1">)html"
       u8R"html(<div rects="0 0 90 20 | 0 40 90 12 | 110 40 90 0 | 0 100 90 0" style="height: 30px; )html"
       u8R"html(border-bottom: 2px solid"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 200 20" style="column-span: all">ab</div>)html"
       u8R"html(<p rects="0 40 90 40 | 110 40 90 20">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 200 20" style="column-span: all">ab</div></div>)html"
       u8R"html(<p rects="0 100 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: balancing counts margins above forced breaks that can't be the box's",
            "[Layout][ColumnLayout][css-multicol-1:cf]")
  {
    // As its height is its own, or it has a minimum height that its content hasn't got to.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; height: 50px; )html"
      u8R"html(column-fill: auto } .b { height: auto; column-fill: balance } p { margin: 0 } img { )html"
      u8R"html(display: block })html",
      {u8R"html(<div class="c b" rects="0 0 200 30" style="columns: 3; column-gap: 10px">)html"
       u8R"html(<div rects="0 0 60 30 | 70 0 60 30" style="height: 60px">)html"
       u8R"html(<div rects="0 0 60 20" style="height: 20px; margin-bottom: 10px"></div>)html"
       u8R"html(<div rects="70 0 60 25" style="break-before: column; height: 25px"></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class="c b" rects="0 0 200 30" style="columns: 3; column-gap: 10px">)html"
       u8R"html(<div rects="0 0 60 30 | 70 0 60 30" style="min-height: 60px">)html"
       u8R"html(<div rects="0 0 60 20" style="height: 20px; margin-bottom: 10px"></div>)html"
       u8R"html(<div rects="70 0 60 25" style="break-before: column; height: 25px"></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class="c b" rects="0 0 200 20" style="columns: 3; column-gap: 10px">)html"
       u8R"html(<div rects="0 0 60 20 | 70 0 60 20 | 140 0 60 5" style="max-height: 60px">)html"
       u8R"html(<div rects="0 0 60 20" style="height: 20px; margin-bottom: 10px"></div>)html"
       u8R"html(<div rects="70 0 60 20 | 140 0 60 5" style="break-before: column; height: 25px">)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 30" style="columns: 3; column-gap: 10px">)html"
       u8R"html(<div rects="0 0 60 30 | 70 0 60 30"><div rects="0 0 60 30 | 70 0 60 30" )html"
       u8R"html(style="height: 60px"><div rects="0 0 60 20" style="height: 20px; margin-bottom: )html"
       u8R"html(10px"></div><div rects="70 0 60 25" style="break-before: column; height: 25px">)html"
       u8R"html(</div></div></div></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 20" style="columns: 3; column-gap: 10px">)html"
       u8R"html(<div rects="0 0 60 20 | 70 0 60 20 | 140 0 60 5" style="min-height: 10px">)html"
       u8R"html(<div rects="0 0 60 20" style="height: 20px; margin-bottom: 10px"></div>)html"
       u8R"html(<div rects="70 0 60 20 | 140 0 60 5" style="break-before: column; height: 25px">)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 20" style="columns: 3; column-gap: 10px">)html"
       u8R"html(<div rects="0 0 60 20 | 70 0 60 20 | 140 0 60 5" style="height: 50%">)html"
       u8R"html(<div rects="0 0 60 20" style="height: 20px; margin-bottom: 10px"></div>)html"
       u8R"html(<div rects="70 0 60 20 | 140 0 60 5" style="break-before: column; height: 25px">)html"
       u8R"html(</div></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: empty boxes after forced breaks have columns",
            "[Layout][ColumnLayout][css-break-3:forced-breaks]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; height: 50px; )html"
      u8R"html(column-fill: auto } .b { height: auto; column-fill: balance } p { margin: 0 } img { )html"
      u8R"html(display: block })html",
      {u8R"html(<div class="c b" rects="0 0 200 10" style="columns: 3; column-gap: 10px">)html"
       u8R"html(<div rects="0 0 60 10 | 70 0 60 10" style="height: 20px"></div>)html"
       u8R"html(<div rects="140 0 60 0" style="break-before: column"></div></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 30" style="columns: 3; column-gap: 10px">)html"
       u8R"html(<div rects="0 0 60 30 | 70 0 60 30" style="height: 60px"></div>)html"
       u8R"html(<div rects="140 0 60 0" style="break-before: column"></div></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 60" style="columns: 3; column-gap: 10px">)html"
       u8R"html(<div rects="0 0 60 60" style="height: 60px"></div>)html"
       u8R"html(<div rects="70 0 60 0" style="break-before: column"></div>)html"
       u8R"html(<div rects="140 0 60 0" style="break-before: column"></div></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 60" style="columns: 3; column-gap: 10px">)html"
       u8R"html(<div rects="0 0 60 60" style="height: 60px"></div>)html"
       u8R"html(<div rects="70 0 60 0" style="break-before: column"></div>)html"
       u8R"html(<div rects="140 0 60 10" style="break-before: column; height: 10px"></div></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 30" style="columns: 3; column-gap: 10px">)html"
       u8R"html(<div rects="0 0 60 0" style="break-after: column"></div>)html"
       u8R"html(<div rects="70 0 60 30 | 140 0 60 30" style="height: 60px"></div></div>)html",
       u8R"html(<div class="c b" rects="0 0 200 50" style="columns: 3; column-gap: 10px">)html"
       u8R"html(<div rects="0 0 60 30 | 70 0 60 30" style="height: 60px"></div>)html"
       u8R"html(<div rects="140 0 60 0" style="break-before: column"></div>)html"
       u8R"html(<div rects="0 30 200 20" style="column-span: all">ab</div></div>)html"});
  }

  TEST_CASE("ColumnLayout: a spanner in another block formatting context doesn't span",
            "[Layout][ColumnLayout][css-multicol-1:column-span]")
  {
    // Only a box in the multi-column container's own does. (The render tree takes one in a `flow-root` block
    // for a spanner too.)
    CheckColumnRects(
      u8".m { width: 300px; columns: 3; column-gap: 12px }",
      {u8R"html(<div class=m rects="0 0 300 23.344"><div rects="0 0 92 23.344 | 104 0 92 6.656" )html"
       u8R"html(style="height: 30px"></div><div rects="104 6.656 92 10" style="display: flow-root">)html"
       u8R"html(<div rects="104 6.656 92 10" style="column-span: all; height: 10px"></div></div>)html"
       u8R"html(<div rects="104 16.656 92 6.688 | 208 0 92 23.313" style="height: 30px"></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: a spanner in a box that contains fixed boxes doesn't span",
            "[Layout][ColumnLayout][css-multicol-1:column-span]")
  {
    // One with a transform, a filter or containment, say. (The render tree's spanners span in most of them.)
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .s { column-span: all; height: 10px })html",
      {u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344" style="transform: rotate(0deg)">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5<br>line6</div>)html"
       u8R"html(</div>)html",
       u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344" style="transform: translateX(0)">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5<br>line6</div>)html"
       u8R"html(</div>)html",
       u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344" style="filter: blur(0px)">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5<br>line6</div>)html"
       u8R"html(</div>)html",
       u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344" style="perspective: 100px">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5<br>line6</div>)html"
       u8R"html(</div>)html",
       u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344" style="will-change: transform">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5<br>line6</div>)html"
       u8R"html(</div>)html",
       u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344" style="backdrop-filter: blur(1px)">line1<br>line2<br>line3)html"
       u8R"html(<br>line4<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5)html"
       u8R"html(<br>line6</div></div>)html",
       u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344" style="transform-style: preserve-3d">line1<br>line2<br>line3)html"
       u8R"html(<br>line4<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5)html"
       u8R"html(<br>line6</div></div>)html",
       u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344" style="rotate: 0deg">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5<br>line6</div>)html"
       u8R"html(</div>)html",
       u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344" style="scale: 1">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5<br>line6</div>)html"
       u8R"html(</div>)html",
       u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344" style="will-change: filter">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5<br>line6</div>)html"
       u8R"html(</div>)html",
       u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344" style="contain: paint">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5<br>line6</div>)html"
       u8R"html(</div>)html",
       u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344" style="contain: layout">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5<br>line6</div>)html"
       u8R"html(</div>)html",
       u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344" style="container-type: inline-size">line1<br>line2<br>line3)html"
       u8R"html(<br>line4<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5)html"
       u8R"html(<br>line6</div></div>)html"});
    // Other effects don't keep it from spanning, nor does the multi-column container's own transform.
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .s { column-span: all; height: 10px })html",
      {u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 40 | 110 0 100 40 | 0 50 100 40" )html"
       u8R"html(style="opacity: .5">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="0 40 320 10" class=s></div>line5<br>line6</div></div>)html",
       u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 40 | 110 0 100 40 | 0 50 100 40" )html"
       u8R"html(style="position: relative">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="0 40 320 10" class=s></div>line5<br>line6</div></div>)html",
       u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 40 | 110 0 100 40 | 0 50 100 40" )html"
       u8R"html(style="position: relative; z-index: 1">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="0 40 320 10" class=s></div>line5<br>line6</div></div>)html",
       u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 40 | 110 0 100 40 | 0 50 100 40" )html"
       u8R"html(style="contain: style">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="0 40 320 10" class=s></div>line5<br>line6</div></div>)html",
       u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 40 | 110 0 100 40 | 0 50 100 40" )html"
       u8R"html(style="contain: inline-size">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="0 40 320 10" class=s></div>line5<br>line6</div></div>)html",
       u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 40 | 110 0 100 40 | 0 50 100 40" )html"
       u8R"html(style="clip-path: inset(0)">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="0 40 320 10" class=s></div>line5<br>line6</div></div>)html",
       u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 40 | 110 0 100 40 | 0 50 100 40" )html"
       u8R"html(style="mask-image: linear-gradient(#000, #000)">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="0 40 320 10" class=s></div>line5<br>line6</div></div>)html",
       u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 40 | 110 0 100 40 | 0 50 100 40" )html"
       u8R"html(style="overflow: clip">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="0 40 320 10" class=s></div>line5<br>line6</div></div>)html",
       u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 40 | 110 0 100 40 | 0 50 100 40" )html"
       u8R"html(style="isolation: isolate">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="0 40 320 10" class=s></div>line5<br>line6</div></div>)html",
       u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 40 | 110 0 100 40 | 0 50 100 40" )html"
       u8R"html(style="mix-blend-mode: multiply">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="0 40 320 10" class=s></div>line5<br>line6</div></div>)html",
       u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 40 | 110 0 100 40 | 0 50 100 40" )html"
       u8R"html(style="will-change: opacity">line1<br>line2<br>line3<br>line4)html"
       u8R"html(<div rects="0 40 320 10" class=s></div>line5<br>line6</div></div>)html",
       u8R"html(<div rects="0 0 320 90" class=m style="transform: rotate(0deg)">)html"
       u8R"html(<div rects="0 0 100 40 | 110 0 100 40 | 0 50 100 40">line1<br>line2<br>line3)html"
       u8R"html(<br>line4<div rects="0 40 320 10" class=s></div>line5<br>line6</div></div>)html"});
    // In inline boxes it's the same, though a transform doesn't apply to them. (In Chrome it spans in all of
    // these.)
    CheckColumnRects(
      u8R"html(body { font: 14px/20px "Liberation Sans" } .m { width: 320px; columns: 3; )html"
      u8R"html(column-gap: 10px } .s { column-span: all; height: 10px })html",
      {u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344">line1<br><span style="filter: blur(0px)">line2<br>line3<br>line4)html"
       u8R"html(<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5<br>line6</span>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344">line1<br><span style="backdrop-filter: blur(1px)">line2<br>line3)html"
       u8R"html(<br>line4<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5)html"
       u8R"html(<br>line6</span></div></div>)html",
       u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 40 | 110 0 100 40 | 0 50 100 )html"
       u8R"html(40">line1<br><span style="transform: scale(1)">line2<br>line3<br>line4)html"
       u8R"html(<div rects="0 40 320 10" class=s></div>line5<br>line6</span></div></div>)html",
       u8R"html(<div rects="0 0 320 46.656" class=m><div rects="0 0 100 46.656 | 110 0 100 46.656 | )html"
       u8R"html(220 0 100 43.344">line1<br><span style="will-change: filter">line2<br>line3<br>line4)html"
       u8R"html(<div rects="110 40 100 6.656 | 220 0 100 3.344" class=s></div>line5<br>line6</span>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div rects="0 0 320 90" class=m><div rects="0 0 100 40 | 110 0 100 40 | 0 50 100 )html"
       u8R"html(40">line1<br><span style="opacity: .5">line2<br>line3<br>line4)html"
       u8R"html(<div rects="0 40 320 10" class=s></div>line5<br>line6</span></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: a column set after a spanner balances its runs from its own start",
            "[Layout][ColumnLayout][css-multicol-1:column-span]")
  {
    // Its runs, 30px to the forced break and 100px after it, give it 50px columns. (The render tree takes its
    // first run from the flow's start, 130px, and makes them 100px high; KNOWN-ISSUES.md.)
    CheckColumnRects(
      u8R"html(.m { width: 300px; columns: 3; column-gap: 12px } div div { height: 30px } .s { )html"
      u8R"html(column-span: all; height: 25px })html",
      {u8R"html(<div class=m rects="0 0 300 108.344"><div rects="0 0 92 33.344 | 104 0 92 33.344 | )html"
       u8R"html(208 0 92 33.313" style="height: 100px"></div><div rects="0 33.344 300 25" class=s>)html"
       u8R"html(</div><div rects="0 58.344 92 30"></div><div rects="104 58.344 92 50 | 208 58.344 92 )html"
       u8R"html(50" style="height: 100px; break-before: column"></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: lines take the blocks inside inline boxes after them along",
            "[Layout][ColumnLayout][css-break-3:possible-breaks]")
  {
    CheckColumnRects(
      u8".m { width: 300px; columns: 3; column-gap: 0; height: 52px; column-fill: auto }",
      {u8R"html(<div rects="0 0 300 52" class=m><span>Text )html"
       u8R"html(<div rects="0 10 100 42 | 100 0 100 3" style="height: 45px"></div>)html"
       u8R"html(<div rects="100 3 100 45" style="height: 45px"></div>after)html"
       u8R"html(<div rects="200 10 100 42 | 300 0 100 3" style="height: 45px"></div></span></div>)html",
       u8R"html(<div rects="0 0 300 52" class=m><span>Text )html"
       u8R"html(<div rects="0 10 100 42 | 100 0 100 3" style="height: 45px"></div>)html"
       u8R"html(<div rects="100 3 100 45" style="height: 45px"></div>after)html"
       u8R"html(<div rects="200 10 100 20" style="height: 20px"></div>zz</span></div>)html"});
    CheckColumnRects(
      u8R"html(.m { width: 300px; columns: 3; column-gap: 0; height: 52px; column-fill: auto ; )html"
      u8R"html(orphans: 1; widows: 1 })html",
      {u8R"html(<div rects="0 0 300 52" class=m><span rects="0 0 10 10 | 0 10 10 10 | 0 20 10 10 | 0 )html"
       u8R"html(30 10 10 | 0 40 10 10 | 100 0 10 10 | 100 10 100 20 | 100 30 20 10">a<br>a<br>a<br>a)html"
       u8R"html(<br>a<br>a<div rects="100 10 100 20" style="height: 20px"></div>zz</span></div>)html",
       u8R"html(<div rects="0 0 300 52" class=m><span rects="0 0 10 10 | 0 10 10 10 | 0 20 10 10 | 0 )html"
       u8R"html(30 10 10 | 0 40 10 10 | 100 0 10 10 | 100 10 100 35 | 200 0 20 10">a<br>a<br>a<br>a)html"
       u8R"html(<br>a<br>a<div rects="100 10 100 35" style="height: 35px">x<br>x<br>x</div>zz</span>)html"
       u8R"html(</div>)html"});
  }

  TEST_CASE("ColumnLayout: boxes positioned outside the columns don't break",
            "[Layout][ColumnLayout][css-multicol-1:cf]")
  {
    // Their containing block isn't in the columns, though one's static position is.
    CheckColumnRects(
      u8".a { position: absolute; width: 50px; height: 20px }",
      {u8R"html(<div rects="0 0 100 15" style="columns: 2; column-gap: 0; text-align: center; width: )html"
       u8R"html(100px"><div style="height: 10px"></div><div rects="0 10 10 5 | 50 0 10 15" )html"
       u8R"html(style="float: left; width: 10px; height: 20px"></div>)html"
       u8R"html(<div rects="0 10 50 20" class=a></div></div>)html"});
    CheckColumnRects(
      u8R"html(.a { position: absolute; width: 20px; height: 20px } .m { width: 300px; columns: 3; )html"
      u8R"html(column-gap: 0; position: relative } .b { height: 30px })html",
      {u8R"html(<div rects="0 0 300 30" class=m><div rects="0 0 100 30" class=b></div>)html"
       u8R"html(<div rects="100 0 100 30" class=b></div><div rects="10 10 20 20" class=a style="top: )html"
       u8R"html(10px; left: 10px"></div><div rects="200 0 100 30" class=b></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: baselines", "[Layout][ColumnLayout][css-align-3:baseline-export]")
  {
    // The first is the highest of the first ones of its columns and spanners, and the last the lowest of
    // their last.
    CheckColumnRects(
      u8R"html(.m { display: inline-block; width: 100px; columns: 2; column-gap: 0; line-height: )html"
      u8R"html(20px; orphans: 1; widows: 1 } i { display: inline-block; width: 5px; height: 5px })html",
      {u8R"html(<p style="margin: 0"><i rects="0 28 5 5"></i><span rects="5 0 100 40" class=m>a<br>a)html"
       u8R"html(<br>a</span></p>)html",
       u8R"html(<p style="margin: 0"><i rects="0 29 5 5"></i><span rects="5 0 100 30" class=m>)html"
       u8R"html(<u rects="5 0 50 20" style="display: block; overflow: hidden; margin-bottom: 4px">a)html"
       u8R"html(</u><u rects="55 0 50 30" style="display: block; overflow: hidden; height: 30px; )html"
       u8R"html(margin-bottom: 4px">a</u></span></p>)html"});
    CheckColumnRects(
      u8R"html(.m { display: inline-block; width: 100px; columns: 2; column-gap: 0; line-height: )html"
      u8R"html(20px; orphans: 1; widows: 1 } i { display: inline-block; width: 5px; height: 5px } b )html"
      u8R"html({ display: block; column-span: all; font-weight: normal })html",
      {u8R"html(<p style="margin: 0"><i rects="0 48 5 5"></i><span rects="5 0 100 60" class=m>a<br>a)html"
       u8R"html(<br>a<b rects="5 40 100 20">b</b></span></p>)html",
       u8R"html(<p style="margin: 0"><i rects="0 48 5 5"></i><span rects="5 0 100 60" class=m>)html"
       u8R"html(<b rects="5 0 100 20">b</b>a<br>a<br>a</span></p>)html"});
    CheckColumnRects(
      u8R"html(.f { display: flex; align-items: baseline } .m { width: 100px; columns: 2; )html"
      u8R"html(column-gap: 0; line-height: 20px; orphans: 1; widows: 1 } i { width: 5px; height: )html"
      u8R"html(5px })html",
      {u8R"html(<div class=f><i rects="0 8 5 5"></i><div rects="5 0 100 45" class=m>)html"
       u8R"html(<p rects="5 0 50 45" style="margin: 0; padding-top: 25px">a</p>)html"
       u8R"html(<p rects="55 0 50 40" style="margin: 0">a<br>a</p></div></div>)html"});
    CheckColumnRects(
      u8R"html(.f { display: flex; align-items: last baseline } .m { width: 100px; columns: 2; )html"
      u8R"html(column-gap: 0; line-height: 20px; orphans: 1; widows: 1 } i { width: 5px; height: )html"
      u8R"html(5px })html",
      {u8R"html(<div class=f><i rects="0 33 5 5"></i><div rects="5 0 100 45" class=m>)html"
       u8R"html(<p rects="5 0 50 45" style="margin: 0; padding-top: 25px">a</p>)html"
       u8R"html(<p rects="55 0 50 40" style="margin: 0">a<br>a</p></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: floats break by themselves", "[Layout][ColumnLayout][css-break-3:parallel-flows]")
  {
    // What's beside them goes on in its own column.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { float: left;)html"
      u8R"html( width: 40px } .g { float: right; width: 40px })html",
      {u8R"html(<div class=c><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 40 40 | 110 0 40 40" class=f><p rects="0 60 40 40 | 110 0 40 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab</p></div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 40 20 | 110 0 40 20" class=f><p rects="0 80 40 20 | 110 0 40 )html"
       u8R"html(20">ab<br>ab</p></div><p rects="0 80 90 20 | 110 0 90 40">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 40 100 | 110 0 40 40" class=f>)html"
       u8R"html(<p rects="0 0 40 100 | 110 0 40 40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 0 90 100 | 110 0 90 80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>a)html"
       u8R"html(b</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 100 | 110 0 90 60">ab<br>ab<br>ab<br>)html"
       u8R"html(<span rects="0 60 40 40 | 110 0 40 40" class=f>ab<br>ab<br>ab<br>ab</span>ab<br>ab<br)html"
       u8R"html(>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 90 100 | 110 0 90 30" style='display: flow-root'>)html"
       u8R"html(<div rects="0 0 40 100 | 110 0 40 30" class=f style='height: 130px'></div>)html"
       u8R"html(<p rects="0 0 90 20">ab</p></div><p rects="110 30 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 90 100 | 110 0 90 40" style='display: flow-root'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><div rects="0 60 40 40 | 110 0 40 40" )html"
       u8R"html(class=f><p rects="0 60 40 40 | 110 0 40 40">ab<br>ab<br>ab<br>ab</p></div></div>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 90 20 | 110 0 90 0">)html"
       u8R"html(<div rects="0 0 40 100 | 110 0 40 30" class=f style='height: 130px'></div>)html"
       u8R"html(<p rects="0 0 90 20">ab</p></div><p rects="0 20 90 80 | 110 0 90 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 40 100 | 110 0 40 100 | 220 0 40 40" class=f>)html"
       u8R"html(<p rects="0 0 40 100 | 110 0 40 100 | 220 0 40 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 70 40 | 110 0 70 60" class=f style='width: 70px'>)html"
       u8R"html(<div rects="0 60 40 40 | 110 0 40 30" class=f style='height: 70px'></div>)html"
       u8R"html(<p rects="0 60 70 40 | 110 0 70 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: floats that can't break go to the next column",
            "[Layout][ColumnLayout][css-break-3:monolithic][css-break-3:break-within]")
  {
    // Without what comes after them.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { float: left;)html"
      u8R"html( width: 40px } .g { float: right; width: 40px })html",
      {u8R"html(<div class=c><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 40 40" class=f style='break-inside: avoid'>)html"
       u8R"html(<p rects="110 0 40 40">ab<br>ab</p></div><p rects="0 80 90 20 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<img rects="110 0 40 50" class=f style='height: 50px'>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 40 50" class=f style='overflow: scroll; height: 50px'></div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 100 | 110 0 90 60">ab<br>ab<br>ab<br>)html"
       u8R"html(<img rects="110 0 40 50" class=f style='height: 50px'>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c><p rects="0 0 90 100 | 110 0 90 40">ab<br>ab<br>ab<br>ab<br>)html"
       u8R"html(<span rects="110 0 40 40" class=f style='break-inside: )html"
       u8R"html(avoid'>ab<br>ab</span>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 90 40" style='break-inside: avoid'>)html"
       u8R"html(<p rects="0 0 90 40">ab<br>ab</p><div rects="0 40 40 50" class=f style='height: )html"
       u8R"html(50px'></div></div><p rects="0 40 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 40">ab<br>ab</p><img rects="110 0 40 130" class=f )html"
       u8R"html(style='height: 130px'><p rects="0 40 90 60 | 110 0 90 20">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div>)html"});
    // Nor do those in floats.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c><div rects="0 20 40 50" style='float:left;width:40px;margin:20px 0;)html"
       u8R"html(height:50px'></div><div rects="0 10 90 60 | 110 0 90 0 | 220 0 90 0" style=''>)html"
       u8R"html(<div rects="140 0 60 100 | 250 0 60 20" style='float:right;width:60px;)html"
       u8R"html(break-inside:avoid'><div rects="140 0 20 20" style='float:left;width:20px;)html"
       u8R"html(break-inside:avoid;clear:both'>ab</div><p rects="140 20 60 80 | 250 0 60 20" )html"
       u8R"html(style='clear:both'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 10 90 60 | 110 0 90 0" style='margin:10px 0'>ab<br>)html"
       u8R"html(<span rects="110 0 30 100" style='float:right;width:30px'>ab<br>ab<br>ab<br>ab<br>ab<)html"
       u8R"html(/span>ab<br>ab</p></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: floats' margins, borders and padding in columns",
            "[Layout][ColumnLayout][css-break-3:break-margins]")
  {
    // A top margin stays with its float in the next column.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { float: left;)html"
      u8R"html( width: 40px } .g { float: right; width: 40px })html",
      {u8R"html(<div class=c><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 70 40 30 | 110 0 40 40" class=f style='margin: 10px 0'>)html"
       u8R"html(<p rects="0 70 40 30 | 110 0 40 40">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 80">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 50 40 | 110 0 50 50" class=f style='border: 5px solid;)html"
       u8R"html( padding: 5px 0'><p rects="5 70 40 30 | 115 0 40 40">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 100">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 30 40 10" class=f style='margin-top: 30px; height: 10px'></div>)html"
       u8R"html(<p rects="0 80 90 20 | 110 0 90 60">ab<br>ab<br>ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 20 20 80 | 220 0 20 10" style='float:left;width:20px;margin:20px 0;)html"
       u8R"html(height:90px'></div><div rects="130 0 30 100 | 240 0 30 50" style='float:left;)html"
       u8R"html(width:30px;padding:10px 0;break-inside:avoid'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c><p rects="0 0 90 80" style='margin-bottom:30px'>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 40 20" style='float:left;width:40px;height:20px'></div>)html"
       u8R"html(<p rects="110 0 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 70 40 30 | 110 0 40 40" style='float:left;width:40px;)html"
       u8R"html(margin-top:-10px'>ab<br>ab<br>ab</div><p rects="0 80 90 20 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 40 20 | 110 0 40 20" style='float:left;width:40px;)html"
       u8R"html(margin-bottom:-10px'>ab<br>ab</div><p rects="0 80 90 20 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab</p></div>)html"});
    // A float goes to the next column if only its bottom one has no room.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 })html",
      {u8R"html(<div class=c><div rects="0 0 90 25 | 110 0 90 0" style='padding-top:5px'>)html"
       u8R"html(<div rects="110 10 20 80" style='float:left;width:20px;)html"
       u8R"html(margin:10px 0'>ab<br>ab<br>ab<br>ab</div><p rects="0 5 90 20">ab</p></div>)html"
       u8R"html(<p rects="0 45 90 55 | 110 0 90 40" style='margin:20px 0'>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 60 90 40">ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: several floats in columns", "[Layout][ColumnLayout][css-break-3:parallel-flows]")
  {
    // None is higher than those before it, and what comes after them goes below where nothing fits.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { float: left;)html"
      u8R"html( width: 40px } .g { float: right; width: 40px })html",
      {u8R"html(<div class=c><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 40 40 | 110 0 40 40" class=f><p rects="0 60 40 40 | 110 0 40 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab</p></div><div rects="50 60 40 40" class=g>)html"
       u8R"html(<p rects="50 60 40 40">ab<br>ab</p></div><p rects="0 60 90 40 | 110 0 90 100 | 220 0 )html"
       u8R"html(90 20">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 40 100 | 110 0 40 30" class=f style='height: 130px'>)html"
       u8R"html(</div><div rects="40 0 40 30" class=f style='height: 30px'></div>)html"
       u8R"html(<div rects="40 30 40 30" class=f style='height: 30px'></div>)html"
       u8R"html(<p rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 40 30" class=f style='height: 30px; break-inside: avoid'></div>)html"
       u8R"html(<div rects="160 0 40 10" class=g style='height: 10px'></div>)html"
       u8R"html(<p rects="0 80 90 20 | 110 0 90 50">ab<br>ab<br>ab</p></div>)html"});
    // One that goes on in another column has its place among the floats there.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c><p rects="0 0 90 60">ab<br>ab<br><span rects="70 40 20 40" )html"
       u8R"html(style='float:right;width:20px'>ab<br>ab</span>ab</p>)html"
       u8R"html(<div rects="50 60 20 40 | 180 0 20 50" style='float:right;width:20px;height:90px'>)html"
       u8R"html(</div><div rects="140 10 40 40" style='float:right;width:40px;margin:10px 0;)html"
       u8R"html(break-inside:avoid'>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>)html"
       u8R"html(<span rects="110 0 30 20" style='float:left;width:30px'>ab</span>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><div rects="70 5 20 40" style='float:right;width:20px;)html"
       u8R"html(margin:5px 0'>ab<br>ab</div><div rects="0 0 90 100 | 110 0 90 40" )html"
       u8R"html(style='padding-top:5px'><div rects="50 5 20 95 | 180 0 20 20" style='float:right;)html"
       u8R"html(width:20px'>ab<br>ab<br>ab<br>ab<br>ab</div><p rects="0 5 90 95 | 110 0 90 )html"
       u8R"html(40">ab<br><span rects="0 35 40 40" style='float:left;width:40px;)html"
       u8R"html(margin:10px 0'>ab<br>ab</span>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c><div rects="0 0 30 40" style='float:left;width:30px'>ab<br>ab</div>)html"
       u8R"html(<div rects="30 0 20 100" style='float:left;width:20px'>ab<br>ab<br>ab<br>ab<br>ab</di)html"
       u8R"html(v><div rects="50 20 40 80 | 110 0 40 20" style='float:left;width:40px;)html"
       u8R"html(margin:20px 0'>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<div rects="160 5 40 80" style='float:right;width:40px;margin:5px 0;)html"
       u8R"html(break-inside:avoid'>ab<br>ab<br>ab<br>ab</div></div>)html",
       u8R"html(<div class=c><div rects="0 20 40 60" style='float:left;width:40px;margin:20px 0;)html"
       u8R"html(clear:both'>ab<br>ab<br>ab</div><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="40 40 40 60 | 110 0 40 40" style='float:left;)html"
       u8R"html(width:40px'>ab<br>ab<br>ab<br>ab<br>ab</div></div>)html"});
  }

  TEST_CASE("ColumnLayout: clearing floats in columns", "[Layout][ColumnLayout][css-break-3:possible-breaks]")
  {
    // Columns can break in the gap that clearance leaves.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { float: left;)html"
      u8R"html( width: 40px } .g { float: right; width: 40px })html",
      {u8R"html(<div class=c><div rects="0 0 40 100 | 110 0 40 30" class=f style='height: 130px'>)html"
       u8R"html(</div><p rects="0 0 90 40">ab<br>ab</p><p rects="110 30 90 40" style='clear: )html"
       u8R"html(left'>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 40 40 | 110 0 40 40" class=f><p rects="0 60 40 40 | 110 0 40 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab</p></div><p rects="110 40 90 40" style='clear: )html"
       u8R"html(both'>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 40 40" class=f style='height: 40px; break-inside: avoid'></div>)html"
       u8R"html(<p rects="110 40 90 40" style='clear: both'>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 40 60" class=f style='height: 60px'></div>)html"
       u8R"html(<div rects="0 60 40 40 | 110 0 40 20" class=f style='height: 60px; clear: left'>)html"
       u8R"html(</div><p rects="0 0 90 100 | 110 0 90 40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c><div rects="0 0 20 90" style='float:left;width:20px;height:90px'></div>)html"
       u8R"html(<p rects="110 0 90 20" style='clear:both'>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="0 20 20 70" style='float:left;)html"
       u8R"html(width:20px;height:70px'></div><p rects="110 0 90 40" style='clear:both'>ab<br>ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="0 20 20 70" style='float:left;)html"
       u8R"html(width:20px;height:70px'></div><p rects="0 20 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style='clear:both'>ab</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 20 90" style='float:left;width:20px;height:90px'></div>)html"
       u8R"html(<div rects="110 0 90 20" style='display:flow-root;clear:both'>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20"><div rects="0 60 40 30" style='float:left;)html"
       u8R"html(width:40px;height:30px'></div><p rects="110 0 90 20" style='clear:both'>ab</p></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c><div rects="50 0 40 80" style='float:right;width:40px;)html"
       u8R"html(padding:10px 0'>ab<br>ab<br>ab</div><div rects="0 0 30 70" style='float:left;)html"
       u8R"html(width:30px;padding:5px 0'>ab<br>ab<br>ab</div><div rects="110 10 40 90" )html"
       u8R"html(style='float:left;width:40px;margin:10px 0;padding:5px 0'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<div rects="280 0 30 30" style='float:right;width:30px;clear:both;height:30px'>)html"
       u8R"html(</div></div>)html"});
  }

  TEST_CASE("ColumnLayout: breaks before, after and in floats",
            "[Layout][ColumnLayout][css-break-3:break-between][css-break-3:widows-orphans]")
  {
    // Those before and after them don't break what's around them.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { float: left;)html"
      u8R"html( width: 40px } .g { float: right; width: 40px })html",
      {u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="0 20 40 30" class=f )html"
       u8R"html(style='break-before: column; height: 30px'></div>)html"
       u8R"html(<p rects="0 20 90 60">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div rects="0 20 40 30" class=f )html"
       u8R"html(style='break-after: column; height: 30px'></div>)html"
       u8R"html(<p rects="0 20 90 60">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 40 40" class=f style='break-before: avoid; break-inside: avoid;)html"
       u8R"html( height: 40px'></div><p rects="0 80 90 20 | 110 0 90 20">ab<br>ab</p></div>)html"});
    // Those in them break them.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { float: left;)html"
      u8R"html( width: 40px } .g { float: right; width: 40px })html",
      {u8R"html(<div class=c><div rects="0 0 40 100 | 110 0 40 20" class=f>)html"
       u8R"html(<p rects="0 0 40 20">ab</p><p rects="110 0 40 20" style='break-before: )html"
       u8R"html(column'>ab</p></div><p rects="0 0 90 100 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"});
    // They keep `orphans` and `widows`, which Chrome doesn't if a float has too few lines for both.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { float: left;)html"
      u8R"html( width: 40px } .g { float: right; width: 40px })html",
      {u8R"html(<div class=c><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 40 80" class=f style='orphans: 2; widows: 2'>)html"
       u8R"html(<p rects="110 0 40 80">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 80 90 20 | 110 0 90 80">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 40 60" class=f style='orphans: 2; widows: 2'>)html"
       u8R"html(<p rects="110 0 40 60">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: boxes that avoid breaks go to the next column with their floats",
            "[Layout][ColumnLayout][css-break-3:break-within]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c><p rects="0 0 90 80">ab<br><img rects="0 20 40 70" style='float:left;)html"
       u8R"html(width:40px;height:70px'>ab<br>ab<br>ab</p><div rects="110 0 90 100 | 220 0 90 80" )html"
       u8R"html(style='break-inside:avoid'><img rects="110 0 20 70" style='float:left;width:20px;)html"
       u8R"html(height:70px'><p rects="110 70 90 30 | 220 0 90 80" style='clear:left'>ab<br>)html"
       u8R"html(<span rects="220 10 30 60" style='float:left;width:30px;)html"
       u8R"html(margin:10px 0'>ab<br>ab<br>ab</span>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 80 90 20">ab</p><div rects="330 0 30 40" style='float:left;width:30px;)html"
       u8R"html(clear:both'>ab<br>ab</div></div>)html",
       u8R"html(<div class=c><div rects="0 0 20 30" style='float:left;width:20px;height:30px'></div>)html"
       u8R"html(<p rects="0 0 90 40">ab<br>ab</p><div rects="110 0 90 100 | 220 0 90 100" )html"
       u8R"html(style='break-inside:avoid'><div rects="110 0 20 100" style='float:left;)html"
       u8R"html(width:20px'>ab<br>ab<br>ab<br>ab<br>ab</div><p rects="220 0 90 100" )html"
       u8R"html(style='clear:left'>ab<br>ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c><p rects="0 20 90 40" style='margin:20px 0'>ab<br>ab</p>)html"
       u8R"html(<img rects="110 0 20 30" style='float:left;width:20px;height:30px'>)html"
       u8R"html(<div rects="110 0 90 20 | 220 0 90 0" style='break-inside:avoid'>)html"
       u8R"html(<div rects="130 10 40 90 | 220 0 40 60" style='float:left;width:40px;margin:10px 0'>)html"
       u8R"html(<div rects="140 10 30 60" style='float:right;width:30px'>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="130 10 40 90 | 220 0 40 60">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div></div>)html"});
    // At the end of a column, they do by themselves.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c><p rects="0 0 90 100">ab<br>ab<br>)html"
       u8R"html(<span rects="0 50 40 20" style='float:left;width:40px;)html"
       u8R"html(margin:10px 0'>ab</span>ab<br>ab<br>ab</p><div rects="110 0 90 80" )html"
       u8R"html(style='break-inside:avoid'><div rects="170 0 30 80" style='float:right;)html"
       u8R"html(width:30px'>ab<br>ab<br>ab<br>ab</div><p rects="110 0 90 80">ab<br>ab<br>ab<br>)html"
       u8R"html(<img rects="110 60 30 30" style='float:left;width:30px;height:30px'>ab</p></div>)html"
       u8R"html(</div>)html"});
  }

  TEST_CASE("ColumnLayout: balanced columns are as high as their floats need",
            "[Layout][ColumnLayout][css-multicol-1:cf]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { float: left; width: 40px } .g { float: right;)html"
      u8R"html( width: 40px })html",
      {u8R"html(<div class=c><div rects="0 0 40 60 | 110 0 40 60" class=f>)html"
       u8R"html(<p rects="0 0 40 60 | 110 0 40 60">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 0 90 60 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 40 50 | 110 0 40 50" class=f style='height: 100px'>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 40">ab<br>ab</p><div rects="110 0 40 50" class=f )html"
       u8R"html(style='height: 50px; break-inside: avoid'></div>)html"
       u8R"html(<p rects="0 40 90 20 | 110 0 90 60">ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 40">ab<br>ab</p><img rects="110 0 40 70" class=f )html"
       u8R"html(style='height: 70px'></div>)html",
       u8R"html(<div class=c><div rects="0 0 40 60 | 110 0 40 40" class=f>)html"
       u8R"html(<p rects="0 0 40 60 | 110 0 40 40">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<div rects="50 0 40 60" class=g><p rects="50 0 40 60">ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 60 | 110 0 90 60">ab<br>ab<br>)html"
       u8R"html(<span rects="0 40 40 20 | 110 0 40 40" class=f>ab<br>ab<br>ab</span>ab<br>ab<br>ab<br)html"
       u8R"html(>ab</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 40 40 | 110 0 40 40" class=f>)html"
       u8R"html(<p rects="0 0 40 40 | 110 0 40 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<div rects="0 40 200 20" style='column-span: all; height: 20px'></div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 60 90 20">ab<br>ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 160px; column-fill: auto } p { margin: 0 } .f { float: left;)html"
      u8R"html( width: 40px } .g { float: right; width: 40px })html",
      {u8R"html(<div class=c><div rects="0 0 40 30 | 110 0 40 30" class=f style='height: 60px'>)html"
       u8R"html(</div><p rects="0 0 90 30 | 110 0 90 20">ab<br>ab</p>)html"
       u8R"html(<div rects="0 30 200 20" style='column-span: all; height: 20px'></div>)html"
       u8R"html(<p rects="0 50 90 60">ab<br>ab<br>ab</p></div>)html"});
    // A float's bottom margin has them higher.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 })html",
      {u8R"html(<div class=c><p rects="0 0 90 60">ab<br>ab<br>ab</p><p rects="0 60 90 20">ab</p>)html"
       u8R"html(<div rects="110 10 20 40" style='float:left;width:20px;margin:10px 0;)html"
       u8R"html(break-inside:avoid'>ab<br>ab</div></div>)html"});
  }

  TEST_CASE("ColumnLayout: positioned floats, first letters and other directions in columns",
            "[Layout][ColumnLayout][css-break-3:parallel-flows]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="0 80 90 20 | 110 0 90 60" class=l>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<style>.l::first-letter{float:left;font-size:40px;line-height:40px}</style></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 80" class=l>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<style>.l::first-letter{initial-letter:2}</style></div>)html",
       u8R"html(<div class=c><div dir=rtl rects="0 0 90 100 | 110 0 90 60">)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><div rects="50 60 40 40 | 160 0 40 40" )html"
       u8R"html(style='float:inline-start;width:40px'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="3 65 40 40 | 113 5 40 40" style='float:left;width:40px;position:relative;)html"
       u8R"html(top:5px;left:3px'><p rects="3 65 40 40 | 113 5 40 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 100 | 110 0 90 60">ab<br>ab<br>ab<br>)html"
       u8R"html(<span rects="0 65 40 40 | 110 5 40 40" style='float:left;width:40px;)html"
       u8R"html(position:relative;top:5px'>ab<br>ab<br>ab<br>ab</span>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 40 30 | 110 0 40 0" style='float:left;width:40px;height:30px'>)html"
       u8R"html(<p rects="0 60 40 40 | 110 0 40 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { writing-mode: vertical-lr; columns: 2; height: 200px; column-gap: 20px;)html"
      u8R"html( line-height: 20px; orphans: 1; widows: 1; width: 100px;)html"
      u8R"html( column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c><p rects="0 0 60 90">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="60 0 40 40 | 0 110 40 40" style='float:left;)html"
       u8R"html(height:40px'>ab<br>ab<br>ab<br>ab</div><p rects="60 0 40 90 | 0 110 60 )html"
       u8R"html(90">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: boxes beside floats are as wide in each column",
            "[Layout][ColumnLayout][css-break-3:varying-size-boxes]")
  {
    // Chrome's are wider in a column with no floats.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c><div rects="0 0 20 60" style='float:left;width:20px;height:60px'></div>)html"
       u8R"html(<div rects="20 0 70 100 | 130 0 70 40" style='display:flow-root'>)html"
       u8R"html(<p rects="20 0 70 80">ab<br>ab<br>ab<br>ab</p><div rects="130 0 20 40" )html"
       u8R"html(style='float:left;clear:both;width:20px;height:40px;break-inside:avoid'></div></div>)html"
       u8R"html(</div>)html"});
  }

  TEST_CASE("ColumnLayout: what overflows a column has nothing beside it in the next",
            "[Layout][ColumnLayout][css-break-3:monolithic]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<img rects="110 0 40 130" style='float:left;width:40px;height:130px'>)html"
       u8R"html(<p rects="0 20 90 80 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(100">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab)html"
       u8R"html(</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><img rects="0 0 40 130" style='float:left;)html"
       u8R"html(width:40px;height:130px'><p rects="110 0 90 40" style='clear:both'>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><img rects="0 0 40 130" style='float:left;)html"
       u8R"html(width:40px;height:130px'><p rects="0 0 90 100 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 100 | 110 0 90 80">ab<br>ab<img )html"
       u8R"html(rects="110 0 40 130" style='float:left;width:40px;)html"
       u8R"html(height:130px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 60 0 | 110 0 60 0" )html"
       u8R"html(style='width:60px'><div rects="0 0 60 100 | 110 0 60 50" style='float:left;)html"
       u8R"html(width:60px;height:150px'></div></div><div rects="110 50 50 50 | 220 0 50 80" )html"
       u8R"html(style='float:left;width:50px;height:130px'></div><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(</div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 130"><img rects="0 0 40 130" style='float:left;)html"
       u8R"html(width:40px;height:130px'><p rects="0 0 90 60">ab<br>ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: floats on lines in columns",
            "[Layout][ColumnLayout][css-break-3:parallel-flows][css-break-3:widows-orphans]")
  {
    // They count once their lines have their place, which `widows` may change.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 2;)html"
      u8R"html( widows: 2 } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 80 | 110 0 90 40">ab<br>ab<br>)html"
       u8R"html(<span rects="0 40 40 40 | 110 0 40 80" style='float:left;width:40px;)html"
       u8R"html('>ab<br>ab<br>ab<br>ab<br>ab<br>ab</span>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 80 | 110 0 90 0">)html"
       u8R"html(<span rects="0 0 40 80 | 110 0 40 80" style='float:left;width:40px;)html"
       u8R"html('>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</span>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 45"><p rects="0 0 90 45 | 110 0 90 40">)html"
       u8R"html(<span rects="0 0 40 45 | 110 0 40 45" style='float:left;width:40px;height:90px'>)html"
       u8R"html(</span>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 80 | 110 0 90 40">)html"
       u8R"html(<span rects="0 0 40 80" style='float:left;width:40px;)html"
       u8R"html(break-inside:avoid'>ab<br>ab<br>ab<br>ab</span>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">)html"
       u8R"html(<span rects="0 0 40 100" style='float:left;width:40px;)html"
       u8R"html(break-inside:avoid'>ab<br>ab<br>ab<br>ab<br>ab</span>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 80 | 110 0 90 40">ab<br>ab<br>)html"
       u8R"html(<span rects="110 0 40 80" style='float:left;width:40px;)html"
       u8R"html(break-inside:avoid'>ab<br>ab<br>ab<br>ab</span>ab<br>ab<br>ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 2;)html"
      u8R"html( widows: 2; height: 100px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 80" style='break-inside:avoid'>)html"
       u8R"html(<p rects="0 0 90 80"><span rects="0 0 40 90" style='float:left;width:40px;)html"
       u8R"html(height:90px'></span>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 0 90 80">ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 60" style='break-inside:avoid'><p rects="110 0 90 60">)html"
       u8R"html(<span rects="110 0 40 80" style='float:left;width:40px;)html"
       u8R"html('>ab<br>ab<br>ab<br>ab</span>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 40 | 220 0 90 100">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 0 | 110 0 90 0">)html"
       u8R"html(<span rects="0 0 40 100 | 110 0 40 40" style='float:left;width:40px;)html"
       u8R"html('>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</span></div>)html"
       u8R"html(<p rects="0 0 90 100 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 0 | 110 0 90 0"><span rects="110 0 40 40" style='float:left;)html"
       u8R"html(width:40px;break-inside:avoid'>ab<br>ab</span></div>)html"
       u8R"html(<p rects="0 80 90 20 | 110 0 90 40">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 0 | 110 0 90 0"> <span rects="0 80 40 20 | 110 0 40 20" )html"
       u8R"html(style='float:left;width:40px;'>ab<br>ab</span><span rects="50 80 40 20 | 160 0 40 )html"
       u8R"html(40" style='float:left;width:40px;float:right'>ab<br>ab<br>ab</span> </div>)html"
       u8R"html(<p rects="0 80 90 20 | 110 0 90 80">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 0 | 110 0 90 0">)html"
       u8R"html(<span rects="60 0 0 0"></span><span rects="10 10 40 90 | 120 0 40 60" )html"
       u8R"html(style='float:left;width:40px;margin:10px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</spa)html"
       u8R"html(n></div><p rects="0 0 90 100 | 110 0 90 20">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 0 | 110 0 90 0">)html"
       u8R"html(<span rects="0 0 40 60 | 110 0 40 60" style='float:left;width:40px;)html"
       u8R"html('>ab<br>ab<br>ab<br>ab<br>ab<br>ab</span></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: floats in floats that they overflow",
            "[Layout][ColumnLayout][css-break-3:parallel-flows]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 60 10 | 110 0 60 0" style='float:left;width:60px;height:10px'>)html"
       u8R"html(<div rects="0 60 40 40 | 110 0 40 40" style='float:left;width:40px;)html"
       u8R"html('>ab<br>ab<br>ab<br>ab</div></div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 60 10 | 110 0 60 0" )html"
       u8R"html(style='float:left;width:60px;height:10px'><div rects="0 0 40 60 | 110 0 40 60" )html"
       u8R"html(style='float:left;width:40px;'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 60 10 | 110 0 60 0" style='float:left;width:60px;height:10px'>)html"
       u8R"html(<div rects="0 20 40 60 | 110 0 40 60" style='float:left;width:40px;)html"
       u8R"html('>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: column sets end below the floats in them",
            "[Layout][ColumnLayout][css-multicol-1:column-span]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 75"><div rects="0 0 40 65 | 110 0 40 65" )html"
       u8R"html(style='float:left;width:40px;height:130px'></div>)html"
       u8R"html(<div rects="0 65 200 10" style='column-span:all;height:10px'></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 95"><div rects="0 0 90 0 | 110 0 90 0">)html"
       u8R"html(<div rects="0 0 40 45 | 110 0 40 45" style='float:left;width:40px;height:90px'>)html"
       u8R"html(</div></div><div rects="0 45 200 10" style='column-span:all;height:10px'></div>)html"
       u8R"html(<p rects="0 55 90 40 | 110 55 90 20">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 95"><div rects="0 0 90 10 | 110 0 90 0" )html"
       u8R"html(style='display:flow-root;height:10px'><div rects="0 0 40 45 | 110 0 40 45" )html"
       u8R"html(style='float:left;width:40px;height:90px'></div></div>)html"
       u8R"html(<div rects="0 45 200 10" style='column-span:all;height:10px'></div>)html"
       u8R"html(<p rects="0 55 90 40 | 110 55 90 20">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 95"><div rects="0 0 40 10 | 110 0 40 0" )html"
       u8R"html(style='float:left;width:40px;height:10px'><div rects="0 0 40 45 | 110 0 40 45" )html"
       u8R"html(style='float:left;width:40px;height:90px'></div></div>)html"
       u8R"html(<div rects="0 45 200 10" style='column-span:all;height:10px'></div>)html"
       u8R"html(<p rects="0 55 90 40 | 110 55 90 20">ab<br>ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: floats have no part in columns' baselines",
            "[Layout][ColumnLayout][css-align-3:baseline-export]")
  {
    CheckColumnRects(
      u8R"html(.m { display: inline-block; width: 200px; columns: 2; column-gap: 20px;)html"
      u8R"html( line-height: 20px; orphans: 1; widows: 1 } i { display: inline-block; width: 5px;)html"
      u8R"html( height: 5px } p { margin: 0 })html",
      {u8R"html(<p><i rects="0 8 5 5"></i><span rects="5 0 200 60" class=m>)html"
       u8R"html(<u rects="5 0 40 60 | 115 0 40 40" style='float:left;width:40px'>)html"
       u8R"html(<u rects="5 0 40 60 | 115 0 40 40" style='display:block'>ab<br>ab<br>ab<br>ab<br>ab</)html"
       u8R"html(u></u>ab</span></p>)html",
       u8R"html(<p><i rects="0 8 5 5"></i><span rects="5 0 200 40" class=m>)html"
       u8R"html(<u rects="5 0 40 40 | 115 0 40 40" style='float:left;)html"
       u8R"html(width:40px'>ab<br>ab<br>ab<u rects="115 20 40 20" style='display:flex'>ab</u>)html"
       u8R"html(</u>ab</span></p>)html"});
    CheckColumnRects(
      u8R"html(.m { display: inline-block; width: 200px; columns: 2; column-gap: 20px;)html"
      u8R"html( line-height: 20px; orphans: 1; widows: 1 } .x { display: flex;)html"
      u8R"html( align-items: last baseline } i { display: inline-block; width: 5px;)html"
      u8R"html( height: 5px } p { margin: 0 })html",
      {u8R"html(<div class=x><i rects="0 8 5 5"></i><div rects="5 0 200 60" class=m>)html"
       u8R"html(<div rects="5 0 40 60 | 115 0 40 40" style='float:left;)html"
       u8R"html(width:40px'>ab<br>ab<br>ab<br>ab<br>ab</div>ab</div></div>)html",
       u8R"html(<div class=x><i rects="0 8 5 5"></i><div rects="5 0 200 40" class=m>)html"
       u8R"html(<div rects="5 0 40 40 | 115 0 40 40" style='float:left;)html"
       u8R"html(width:40px'>ab<br>ab<br>ab<div rects="115 20 40 20" style='display:flex'>ab</div>)html"
       u8R"html(</div>ab</div></div>)html"});
  }

  TEST_CASE("ColumnLayout: floats that start where a column ends",
            "[Layout][ColumnLayout][css-break-3:possible-breaks]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 )html"
       u8R"html(100">ab<br>ab<br>ab<br>ab<br>ab</p><div rects="110 0 40 40" style='float:left;)html"
       u8R"html(width:40px;'>ab<br>ab</div><p rects="110 0 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 40 100" style='float:left;)html"
       u8R"html(width:40px;height:100px'></div><div rects="110 0 40 100 | 220 0 40 40" )html"
       u8R"html(style='float:left;clear:left;width:40px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 40 100" style='float:left;)html"
       u8R"html(width:40px;height:100px'></div><div rects="0 100 40 0" style='float:left;clear:left;)html"
       u8R"html(width:40px;height:0'></div><p rects="0 0 90 60">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 40 100 | 110 0 40 50" )html"
       u8R"html(style='float:left;width:40px;height:150px'></div>)html"
       u8R"html(<div rects="110 50 40 30" style='float:left;clear:left;width:40px;height:30px;)html"
       u8R"html(break-inside:avoid'></div><p rects="0 0 90 40">ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: balanced columns are high enough for floats that stay together",
            "[Layout][ColumnLayout][css-multicol-1:cf]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 40 80" style='float:left;width:40px;)html"
       u8R"html(break-inside:avoid'>ab<br>ab<br>ab<br>ab</div></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 20" style='break-inside:avoid'>)html"
       u8R"html(<div rects="110 0 40 80" style='float:left;width:40px;'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: balancing starts from how high floats are, not where they are",
            "[Layout][ColumnLayout][css-multicol-1:cf]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 })html",
      {u8R"html(<div class=c><div rects="70 5 20 60" style='float:right;width:20px;)html"
       u8R"html(margin:5px 0'>ab<br>ab<br>ab</div><img rects="110 0 40 70" style='float:left;)html"
       u8R"html(width:40px;break-inside:avoid;clear:both;height:70px'>)html"
       u8R"html(<p rects="0 0 90 100 | 110 0 90 20">ab<br>ab<br>)html"
       u8R"html(<span rects="150 0 20 100" style='float:left;width:20px'>ab<br>ab<br>ab<br>ab<br>ab</)html"
       u8R"html(span>ab<br>ab<br>ab<br>ab</p><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c><div rects="0 0 90 100" style='display:flow-root'>)html"
       u8R"html(<img rects="0 10 20 70" style='float:left;width:20px;margin:10px 0;height:70px'>)html"
       u8R"html(<p rects="0 0 90 100">ab<br>ab<br><span rects="70 40 20 40" style='float:right;)html"
       u8R"html(width:20px'>ab<br>ab</span>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<div rects="0 100 40 10" style='float:left;width:40px;height:10px'></div>)html"
       u8R"html(<div rects="110 20 30 110" style='float:left;width:30px;margin:20px 0;)html"
       u8R"html(padding:5px 0'>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 100 90 35 | 110 0 90 60">ab<br><span rects="170 0 30 20" )html"
       u8R"html(style='float:right;width:30px;break-inside:avoid'>ab</span>ab<br>ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: the items of a flex row break by themselves",
            "[Layout][ColumnLayout][css-flexbox-1:pagination]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" class=f><p rects="0 60 20 40 | 110 0 20 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab</p><p rects="20 60 20 40 | 130 0 20 40">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 20 | 110 0 90 40" class=f><p rects="0 80 20 20 | 110 0 20 )html"
       u8R"html(40">ab</p><p rects="20 80 20 20 | 130 0 20 40">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 40" class=f>)html"
       u8R"html(<p rects="0 0 20 100 | 110 0 20 40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="20 0 20 100 | 130 0 20 40">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 10" class=f><div rects="0 60 20 40 | 110 0 20 10" )html"
       u8R"html(style='height:50px;width:20px'></div><div rects="20 60 20 30" style='height:30px;)html"
       u8R"html(width:20px'></div></div><p rects="110 10 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 50" class=f style='padding:10px 0'>)html"
       u8R"html(<p rects="0 70 20 30 | 110 0 20 40">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="20 70 20 30 | 130 0 20 40">ab</p></div>)html"
       u8R"html(<p rects="110 50 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 30" class=f style='height:70px'>)html"
       u8R"html(<p rects="0 60 20 40 | 110 0 20 30">ab<br>ab</p>)html"
       u8R"html(<p rects="20 60 20 40 | 130 0 20 30">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 30 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 10" class=f style='height:50px'>)html"
       u8R"html(<p rects="0 60 20 40 | 110 0 20 10">ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="20 60 20 40 | 130 0 20 10">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 10 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" class=f><div rects="0 60 40 40 | 110 0 40 40" )html"
       u8R"html(class=f><p rects="0 60 20 40 | 110 0 20 40">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="20 60 20 40 | 130 0 20 40">ab</p></div>)html"
       u8R"html(<p rects="40 60 20 40 | 150 0 20 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 40 60" class=f style='display:inline-flex'>)html"
       u8R"html(<p rects="110 0 20 60">ab<br>ab<br>ab</p><p rects="130 0 20 60">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" class=f style='flex-direction:row-reverse'>)html"
       u8R"html(<p rects="70 60 20 40 | 180 0 20 40">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="50 60 20 40 | 160 0 20 40">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" class=k><p rects="0 60 90 20">ab</p>)html"
       u8R"html(<div rects="0 80 90 20 | 110 0 90 40" class=f><p rects="0 80 20 20 | 110 0 20 )html"
       u8R"html(40">ab<br>ab<br>ab</p><p rects="20 80 20 20 | 130 0 20 40">ab</p></div></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" class=f><p rects="3 65 20 40 | 113 5 20 20" )html"
       u8R"html(style='position:relative;top:5px;left:3px'>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="20 60 20 40 | 130 0 20 20">ab</p></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 20" class=f><div rects="0 40 40 60 | 110 0 40 20" )html"
       u8R"html(style='width:40px'><div rects="0 40 20 60 | 110 0 20 20" style='float:left;)html"
       u8R"html(width:20px'>ab<br>ab<br>ab<br>ab</div>ab</div><p rects="40 40 20 60 | 150 0 20 )html"
       u8R"html(20">ab</p></div><p rects="110 20 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" class=f><div rects="0 60 20 40 | 110 0 20 60">)html"
       u8R"html(<p rects="0 60 20 20">ab</p><p rects="110 0 20 60" )html"
       u8R"html(style='margin-top:10px'>ab<br>ab<br>ab</p></div></div>)html"
       u8R"html(<p rects="110 60 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" class=f><div rects="0 60 20 40 | 110 0 20 60">)html"
       u8R"html(<div rects="0 60 20 40 | 110 0 20 60" class=g><p rects="0 60 20 40 | 110 0 20 )html"
       u8R"html(20">ab<br>ab<br>ab</p><p rects="110 20 20 40">ab<br>ab</p></div></div>)html"
       u8R"html(<p rects="20 60 20 40 | 130 0 20 60">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div dir=rtl><p rects="0 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab</p><div rects="0 60 90 40 | 110 0 90 40" class=f>)html"
       u8R"html(<p rects="70 60 20 40 | 180 0 20 40">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="50 60 20 40 | 160 0 20 40">ab</p></div>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 40 | 110 0 90 40" class=f><p rects="0 40 20 40 | 110 0 20 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab</p><p rects="20 40 20 40 | 130 0 20 40">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div>)html"});
    // Those that are aligned stay so in their row.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" class=f style='align-items:center'>)html"
       u8R"html(<p rects="0 60 20 40 | 110 0 20 40">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="130 0 20 20">ab</p></div><p rects="110 40 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" class=f style='align-items:flex-end'>)html"
       u8R"html(<p rects="0 60 20 40 | 110 0 20 40">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="130 20 20 20">ab</p></div><p rects="110 40 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" class=f style='align-items:flex-start'>)html"
       u8R"html(<p rects="0 60 20 40 | 110 0 20 20">ab<br>ab<br>ab</p><p rects="20 60 20 20">ab</p>)html"
       u8R"html(</div><p rects="110 20 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 23" class=f style='align-items:baseline'>)html"
       u8R"html(<p rects="0 63 20 37 | 110 0 20 20">ab<br>ab</p>)html"
       u8R"html(<p rects="20 60 26 40 | 130 0 26 23" style='border:3px solid'>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 23 90 40">ab<br>ab</p></div>)html"});
    // With its top padding and its first item, it starts in the column before.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 60" class=k style='padding:10px 0'>)html"
       u8R"html(<p rects="110 10 90 40">ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: flex lines and column items break between each other",
            "[Layout][ColumnLayout][css-flexbox-1:pagination]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" class=f style='flex-wrap:wrap'>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 20" style='width:90px'>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 20 90 40" style='width:90px'>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 70" class=f style='flex-wrap:wrap;row-gap:10px'>)html"
       u8R"html(<p rects="0 40 90 20" style='width:90px'>ab</p>)html"
       u8R"html(<p rects="0 70 90 30 | 110 0 90 20" style='width:90px'>ab<br>ab</p>)html"
       u8R"html(<p rects="110 30 90 40" style='width:90px'>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 70 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" class=f style='flex-wrap:wrap-reverse'>)html"
       u8R"html(<p rects="110 0 90 20" style='width:90px'>ab</p>)html"
       u8R"html(<p rects="0 60 90 40" style='width:90px'>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 20 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 80" class=k><p rects="0 60 90 20">ab</p>)html"
       u8R"html(<p rects="0 80 90 20 | 110 0 90 40">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div><p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" class=k><div rects="0 60 90 30" )html"
       u8R"html(style='height:30px;'></div><div rects="0 90 90 10 | 110 0 90 40" style='height:50px;)html"
       u8R"html('></div></div><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 70" class=k style='row-gap:10px'>)html"
       u8R"html(<p rects="0 40 90 20">ab</p><p rects="0 70 90 30 | 110 0 90 20">ab<br>ab</p>)html"
       u8R"html(<p rects="110 30 90 40">ab<br>ab</p></div><p rects="110 70 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 70" class=k><p rects="0 50 90 20" )html"
       u8R"html(style='margin:10px 0'>ab</p><p rects="110 0 90 60" style='margin:10px )html"
       u8R"html(0'>ab<br>ab<br>ab</p></div><p rects="110 70 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" class=k style='flex-direction:column-reverse'>)html"
       u8R"html(<p rects="110 0 90 40">ab<br>ab</p><p rects="0 60 90 40">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" class=k><p rects="110 0 90 40" )html"
       u8R"html(style='order:2'>ab<br>ab</p><p rects="0 60 90 40">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 20" class=k style='flex-wrap:wrap;height:80px'>)html"
       u8R"html(<p rects="0 40 45 40">ab<br>ab</p><p rects="0 80 45 20 | 110 0 45 20">ab<br>ab</p>)html"
       u8R"html(<p rects="45 40 45 60">ab<br>ab<br>ab</p></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 20" class=k style='flex-wrap:wrap;height:80px'>)html"
       u8R"html(<p rects="0 40 45 60 | 110 0 45 20">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="45 40 45 60">ab<br>ab<br>ab</p></div><p rects="110 20 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 60 | 110 0 90 60" class=f )html"
       u8R"html(style='flex-wrap:wrap'><p rects="0 0 40 40" style='width:40px'>ab<br>ab</p>)html"
       u8R"html(<p rects="40 0 40 40" style='width:40px'>ab<br>ab</p>)html"
       u8R"html(<p rects="0 40 40 20 | 110 0 40 20" style='width:40px'>ab<br>ab</p>)html"
       u8R"html(<p rects="40 40 40 20 | 150 0 40 20" style='width:40px'>ab<br>ab</p>)html"
       u8R"html(<p rects="110 20 40 40" style='width:40px'>ab<br>ab</p>)html"
       u8R"html(<p rects="150 20 40 40" style='width:40px'>ab<br>ab</p></div></div>)html"});
    // What justifies them stays, and gaps end with their column.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" class=k style='height:80px;)html"
       u8R"html(justify-content:center'><p rects="0 70 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 40">ab<br>ab</p></div><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" class=k style='height:100px'>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 10" style='flex:1'>ab</p>)html"
       u8R"html(<p rects="110 10 90 50" style='flex:1'>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 20" class=k style='row-gap:50px'>)html"
       u8R"html(<p rects="0 40 90 20">ab</p><p rects="110 0 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" class=k style='row-gap:10px'>)html"
       u8R"html(<p rects="0 60 90 40">ab<br>ab</p><p rects="110 0 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 50" class=k )html"
       u8R"html(style='height:150px;justify-content:space-between'><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div><p rects="110 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(100 | 330 0 90 100 | 440 0 90 70" class=g style='grid-template-columns:1fr'>)html"
       u8R"html(<div rects="0 0 90 100 | 110 0 90 50" style=''>)html"
       u8R"html(<div rects="0 0 90 100 | 110 0 90 50" class=k style='height:150px;)html"
       u8R"html(justify-content:flex-end'><div rects="110 20 90 30" style='height:30px;'></div>)html"
       u8R"html(</div></div><div rects="220 0 90 100" style=''>)html"
       u8R"html(<div rects="220 0 90 100" class=f style='flex-wrap:wrap;break-inside:avoid'>)html"
       u8R"html(<p rects="220 0 20 20" style='width:20px;align-self:flex-end'>ab</p>)html"
       u8R"html(<p rects="220 20 90 20" style='width:90px'>ab</p>)html"
       u8R"html(<p rects="220 40 20 60" style='width:20px;align-self:flex-end'>ab<br>ab<br>ab</p>)html"
       u8R"html(</div></div><p rects="330 0 90 70" style='padding:5px 0;)html"
       u8R"html(break-before:avoid'>ab<br>ab<br>ab</p><p rects="330 80 90 20 | 440 0 90 60" )html"
       u8R"html(style='margin:10px 0'>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<div rects="440 70 90 30 | 550 0 90 40" class=g style='grid-template-columns:1fr 1fr;)html"
       u8R"html(align-items:flex-start'><p rects="440 70 45 30 | 550 0 45 20" style=''>ab<br>ab</p>)html"
       u8R"html(<p rects="485 70 45 30 | 595 0 45 40" style=''>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="550 40 90 60">ab<br>ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: grid rows break between each other and in their items",
            "[Layout][ColumnLayout][css-grid-2:pagination]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" class=g><p rects="0 60 90 20">ab</p>)html"
       u8R"html(<p rects="0 80 90 20 | 110 0 90 20">ab<br>ab</p><p rects="110 20 90 40">ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" class=g style='grid-template-columns:1fr 1fr'>)html"
       u8R"html(<p rects="0 60 45 40 | 110 0 45 40">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="45 60 45 40 | 155 0 45 40">ab</p></div><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 50" class=g style='row-gap:10px'>)html"
       u8R"html(<p rects="0 40 90 20">ab</p><p rects="0 70 90 30 | 110 0 90 20">ab<br>ab</p>)html"
       u8R"html(<p rects="110 30 90 20">ab</p></div><p rects="110 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" class=g style='grid-template-columns:1fr 1fr'>)html"
       u8R"html(<p rects="0 60 45 40 | 110 0 45 20">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="45 60 45 40 | 155 0 45 20">ab</p><p rects="110 20 45 20">ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 50" class=g style='grid-template-columns:1fr 1fr'>)html"
       u8R"html(<p rects="0 60 45 40 | 110 0 45 40" style='grid-row:1/3'>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="45 60 45 30">ab</p><p rects="155 0 45 50">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 50" class=g style='grid-template-rows:30px 50px'>)html"
       u8R"html(<p rects="0 60 90 30">ab</p><p rects="110 0 90 50">ab</p></div>)html"
       u8R"html(<p rects="110 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" class=g style='height:100px'>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 10">ab</p><p rects="110 10 90 50">ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 70" class=g style='padding:10px 0'>)html"
       u8R"html(<p rects="0 70 90 30 | 110 0 90 20">ab<br>ab</p><p rects="110 20 90 40">ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 70 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" class=g style='grid-template-columns:1fr 1fr;)html"
       u8R"html(align-items:center'><p rects="0 60 45 40 | 110 0 45 20">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="45 80 45 20">ab</p></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" class=g style='grid-auto-flow:column;)html"
       u8R"html(grid-template-rows:auto auto'><p rects="0 60 45 20">ab</p>)html"
       u8R"html(<p rects="0 80 45 20 | 110 0 45 20">ab<br>ab</p><p rects="45 60 45 20">ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" class=g style='row-gap:30px'>)html"
       u8R"html(<p rects="0 60 90 20">ab</p><p rects="110 0 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" class=g><p rects="3 65 90 40 | 113 5 90 20" )html"
       u8R"html(style='position:relative;top:5px;left:3px'>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div><p rects="110 40 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 60 | 110 0 90 40" class=g style='grid-template-columns:1fr 1fr'>)html"
       u8R"html(<p rects="0 20 45 60 | 110 0 45 40">ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="45 20 45 60 | 155 0 45 40">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html"});
    // An item's bottom margin counts where Chrome drops it.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 70" class=g><p rects="0 70 90 30 | 110 0 90 20" )html"
       u8R"html(style='margin:10px 0'>ab<br>ab</p><p rects="110 30 90 40">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 70 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="0 20 90 80">ab<br>ab<br>ab<br>ab</p><div rects="110 0 90 100 | 220 0 90 )html"
       u8R"html(100 | 330 0 90 80" class=g style='grid-template-columns:1fr;row-gap:10px'>)html"
       u8R"html(<p rects="110 0 90 100" style='grid-row:span 2'>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="220 0 90 100" style='break-after:column'>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="330 0 90 80" style='break-inside:avoid;)html"
       u8R"html(align-self:center'>ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 80" class=g style='grid-template-columns:1fr 1fr'>)html"
       u8R"html(<p rects="0 40 45 60 | 110 0 45 20" style='grid-row:span 2'>ab</p>)html"
       u8R"html(<p rects="45 40 45 60 | 155 0 45 20" style='grid-row:span )html"
       u8R"html(2'>ab<br>ab<br>ab<br>ab</p><p rects="110 20 45 60" style=''>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="155 20 45 60" style=''>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 100 | 220 0 90 20" class=g style='grid-template-columns:1fr 1fr;)html"
       u8R"html(align-items:flex-end'><div rects="110 0 45 10" style='height:10px;'></div>)html"
       u8R"html(<div rects="155 0 45 90" style='height:90px;break-inside:avoid;align-self:flex-start;)html"
       u8R"html(grid-row:span 2'></div><p rects="110 60 45 40 | 220 0 45 20" style='grid-row:span )html"
       u8R"html(2'>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 40" class=g )html"
       u8R"html(style='grid-template-columns:1fr 1fr'><p rects="0 0 45 40" )html"
       u8R"html(style='break-inside:avoid'>ab<br>ab</p><p rects="45 10 45 20" )html"
       u8R"html(style='align-self:center'>ab</p><p rects="0 40 45 60 | 110 0 45 40" style=''>ab</p>)html"
       u8R"html(<p rects="45 40 45 60 | 155 0 45 40" style=''>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 60 | 220 0 90 20">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="220 20 90 70" class=g style='grid-template-columns:1fr 1fr;)html"
       u8R"html(padding:10px 0;align-items:flex-start'><p rects="220 30 45 40" style=''>ab<br>ab</p>)html"
       u8R"html(<div rects="265 30 45 50" style='grid-row:span 2'>)html"
       u8R"html(<div rects="265 30 45 50" class=f style=''><div rects="265 30 0 50" )html"
       u8R"html(style='height:50px;'></div></div></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 45" class=g )html"
       u8R"html(style='grid-template-columns:1fr 1fr;padding:5px 0;align-items:flex-start'>)html"
       u8R"html(<p rects="0 5 45 80" style=''>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="45 5 45 80" style='grid-row:span 2'>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 0 45 40" style='grid-row:span 2'>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 45 90 20">ab</p></div>)html"});
  }

  TEST_CASE(
    "ColumnLayout: items that can't break take their row with them",
    "[Layout][ColumnLayout][css-flexbox-1:pagination][css-grid-2:pagination][css-break-3:break-within]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40" class=f><p rects="110 0 20 40" )html"
       u8R"html(style='break-inside:avoid'>ab<br>ab</p><p rects="130 0 20 40">ab</p></div>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40" class=f style='break-inside:avoid'>)html"
       u8R"html(<p rects="110 0 20 40">ab<br>ab</p><p rects="130 0 20 40">ab</p></div>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 60" class=f><img rects="110 0 20 50" style='width:20px;)html"
       u8R"html(height:50px'><p rects="130 0 20 60">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 80" class=f style='flex-wrap:wrap'>)html"
       u8R"html(<p rects="0 60 90 20" style='width:90px'>ab</p>)html"
       u8R"html(<p rects="110 0 90 40" style='width:90px;break-inside:avoid'>ab<br>ab</p>)html"
       u8R"html(<p rects="110 40 90 40" style='width:90px'>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 80" class=k><p rects="0 60 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 40" style='break-inside:avoid'>ab<br>ab</p>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div><p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 80" class=g><p rects="0 60 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 40" style='break-inside:avoid'>ab<br>ab</p>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div><p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 60" class=g style='grid-template-columns:1fr 1fr'>)html"
       u8R"html(<img rects="110 0 20 50" style='width:20px;height:50px'>)html"
       u8R"html(<p rects="155 0 45 60">ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 60" class=g style='break-inside:avoid'>)html"
       u8R"html(<p rects="110 0 90 40">ab<br>ab</p><p rects="110 40 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 80" class=k style='flex-wrap:wrap;height:80px'>)html"
       u8R"html(<p rects="110 0 45 40" style='break-inside:avoid'>ab<br>ab</p>)html"
       u8R"html(<p rects="110 40 45 40" style='break-inside:avoid'>ab<br>ab</p>)html"
       u8R"html(<p rects="155 0 45 80" style='break-inside:avoid'>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 130 | 220 0 90 40" class=k>)html"
       u8R"html(<img rects="110 0 20 130" style='width:20px;height:130px'>)html"
       u8R"html(<p rects="220 0 90 40">ab<br>ab</p></div><p rects="220 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 130 | 110 0 90 40" class=f>)html"
       u8R"html(<img rects="0 0 20 130" style='width:20px;height:130px'>)html"
       u8R"html(<p rects="20 0 20 100 | 130 0 20 40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 60" class=f style='orphans:2;widows:2'>)html"
       u8R"html(<p rects="110 0 20 60">ab<br>ab<br>ab</p><p rects="130 0 20 60">ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 60 90 40">ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 60" class=f><p rects="0 20 20 60" )html"
       u8R"html(style='break-inside:avoid'>ab<br>ab<br>ab</p><p rects="20 20 20 60">ab</p></div>)html"
       u8R"html(<p rects="110 0 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 60 | 110 0 90 60" class=g><p rects="0 20 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 60" style='break-inside:avoid'>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 80 | 110 0 90 40" class=g )html"
       u8R"html(style='grid-template-columns:1fr 1fr'><p rects="0 0 45 40" )html"
       u8R"html(style='break-inside:avoid'>ab<br>ab</p><p rects="45 0 45 40" )html"
       u8R"html(style='break-inside:avoid'>ab<br>ab</p><p rects="0 40 45 40" )html"
       u8R"html(style='break-inside:avoid'>ab<br>ab</p><p rects="45 40 45 40" )html"
       u8R"html(style='break-inside:avoid'>ab<br>ab</p><p rects="110 0 45 40" )html"
       u8R"html(style='break-inside:avoid'>ab<br>ab</p><p rects="155 0 45 40" )html"
       u8R"html(style='break-inside:avoid'>ab<br>ab</p></div></div>)html"});
    // Even if only their row makes them too high.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 40" class=g style='grid-template-columns:1fr 1fr'>)html"
       u8R"html(<p rects="0 40 45 60" style=''>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="45 40 45 60" style='break-inside:avoid'>ab</p>)html"
       u8R"html(<p rects="110 0 45 40" style='align-self:center'>ab<br>ab</p>)html"
       u8R"html(<p rects="155 0 45 40" style='grid-row:span 2'>ab</p></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 40" class=f )html"
       u8R"html(style='flex-wrap:wrap'><p rects="0 0 40 40" style='width:40px;)html"
       u8R"html(align-self:flex-end'>ab<br>ab</p><p rects="40 0 40 40" style='width:40px;)html"
       u8R"html(break-inside:avoid'>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 80" class=f )html"
       u8R"html(style='break-inside:avoid'><p rects="0 0 20 80" style=''>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><div rects="110 0 90 100 | 220 0 90 100 | 330 0 90 30" class=k style=''>)html"
       u8R"html(<p rects="110 0 90 80" style='break-inside:avoid'>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="255 0 20 80" style='margin:10px 0;break-inside:avoid;)html"
       u8R"html(align-self:center'>ab<br>ab<br>ab<br>ab</p><img rects="330 0 20 30" )html"
       u8R"html(style='width:20px;height:30px;break-inside:avoid'></div>)html"
       u8R"html(<div rects="330 30 90 70 | 440 0 90 50" class=f style='align-items:flex-start'>)html"
       u8R"html(<p rects="330 40 20 60 | 440 0 20 40" style='margin:10px )html"
       u8R"html(0'>ab<br>ab<br>ab<br>ab<br>ab</p><p rects="350 30 20 70 | 460 0 20 40" )html"
       u8R"html(style=''>ab<br>ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 80" class=k style=''>)html"
       u8R"html(<div rects="0 0 90 50" style='height:50px;'></div>)html"
       u8R"html(<img rects="0 50 20 30" style='width:20px;height:30px;break-inside:avoid;)html"
       u8R"html(align-self:flex-start'></div><div rects="0 80 90 20 | 110 0 90 60" class=k style=''>)html"
       u8R"html(<p rects="0 80 90 20 | 110 0 90 60" style=''>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 40 | 220 0 90 20">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(60" class=k style=''><p rects="0 0 90 80" style=''>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="180 0 20 60" style='break-inside:avoid;)html"
       u8R"html(align-self:flex-end'>ab<br>ab<br>ab</p><p rects="110 60 20 40 | 220 0 20 60" )html"
       u8R"html(style='align-self:flex-start'>ab<br>ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 20" class=f )html"
       u8R"html(style=''><p rects="0 0 20 100 | 110 0 20 20" style=''>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="20 0 20 100 | 130 0 20 20" style='break-inside:avoid'>ab<br>ab</p>)html"
       u8R"html(<div rects="40 0 20 100 | 150 0 20 20" style='break-inside:avoid'>)html"
       u8R"html(<div rects="40 0 20 100 | 150 0 20 20" class=k style=''>)html"
       u8R"html(<p rects="40 0 20 80" style=''>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="40 80 20 20" style=''>ab</p><p rects="150 0 20 20" style=''>ab</p></div>)html"
       u8R"html(</div><p rects="60 0 20 100 | 170 0 20 20" style='break-inside:avoid'>ab<br>ab<br>ab<)html"
       u8R"html(br>ab<br>ab</p></div></div>)html"});
  }

  TEST_CASE(
    "ColumnLayout: forced breaks between flex and grid items",
    "[Layout][ColumnLayout][css-flexbox-1:pagination][css-grid-2:pagination][css-break-3:break-between]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40" class=f><p rects="110 0 20 40" )html"
       u8R"html(style='break-before:column'>ab</p><p rects="130 0 20 40">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80 | 110 0 90 40" class=f style='flex-wrap:wrap'>)html"
       u8R"html(<p rects="0 20 90 20" style='width:90px'>ab</p>)html"
       u8R"html(<p rects="110 0 90 40" style='width:90px;break-before:column'>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80 | 110 0 90 40" class=f style='flex-wrap:wrap'>)html"
       u8R"html(<p rects="0 20 90 20" style='width:90px;break-after:column'>ab</p>)html"
       u8R"html(<p rects="110 0 90 40" style='width:90px'>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80 | 110 0 90 40" class=k><p rects="0 20 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style='break-before:column'>ab</p>)html"
       u8R"html(<p rects="110 20 90 20" style='break-before:avoid'>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80 | 110 0 90 40" class=g><p rects="0 20 90 20">ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style='break-before:column'>ab</p>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 20" class=g style='grid-template-columns:1fr 1fr'>)html"
       u8R"html(<p rects="0 20 45 20" style='break-after:column'>ab</p><p rects="45 20 45 20">ab</p>)html"
       u8R"html(</div><p rects="110 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 60" class=g )html"
       u8R"html(style='grid-template-columns:1fr;break-inside:avoid'>)html"
       u8R"html(<p rects="0 5 90 20" style='margin:5px 0;break-inside:avoid;)html"
       u8R"html(break-before:column'>ab</p><p rects="0 30 90 60" style=''>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 0 90 60" style=''>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 30" class=g style='grid-template-columns:1fr 1fr'>)html"
       u8R"html(<img rects="110 0 20 30" style='width:20px;height:30px;break-inside:avoid'>)html"
       u8R"html(<div rects="155 0 45 10" style='height:10px;break-before:column'></div></div>)html"
       u8R"html(<div rects="110 30 90 70 | 220 0 90 100 | 330 0 90 60" class=g )html"
       u8R"html(style='grid-template-columns:1fr;align-items:center'>)html"
       u8R"html(<div rects="110 30 90 10" style='height:10px;'></div>)html"
       u8R"html(<p rects="220 0 90 20" style='break-before:column'>ab</p>)html"
       u8R"html(<p rects="220 20 90 80" style=''>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="330 0 90 60" style=''>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 50" class=g )html"
       u8R"html(style='grid-template-columns:1fr 1fr'><p rects="0 0 45 100" )html"
       u8R"html(style=''>ab<br>ab<br>ab<br>ab<br>ab</p><p rects="45 0 45 100 | 155 0 45 20" )html"
       u8R"html(style='grid-row:span 2'>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 0 45 20" style=''>ab</p><div rects="110 20 45 30" style=''>)html"
       u8R"html(<div rects="110 20 45 30" class=g style='grid-template-columns:1fr 1fr;)html"
       u8R"html(grid-auto-rows:30px'><div rects="110 20 22.5 60" style='height:50px;padding:5px 0;)html"
       u8R"html(break-before:column;break-before:avoid'></div></div></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 70" class=k )html"
       u8R"html(style=''><p rects="0 10 90 90 | 110 0 90 20" style='margin:10px )html"
       u8R"html(0'>ab<br>ab<br>ab<br>ab</p><div rects="110 30 90 40" style='break-before:column;)html"
       u8R"html(break-before:avoid'><div rects="110 30 90 40" class=g )html"
       u8R"html(style='grid-template-columns:1fr 1fr'><p rects="110 30 45 40" style=''>ab<br>ab</p>)html"
       u8R"html(</div></div></div><div rects="110 70 90 30 | 220 0 90 20" class=f style='padding:5px )html"
       u8R"html(0'><div rects="110 75 0 25 | 220 0 0 15" style='height:30px;padding:5px 0;)html"
       u8R"html(break-after:column'></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(80" class=k style='align-items:flex-start'><p rects="0 0 20 80" )html"
       u8R"html(style='break-before:column'>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="0 80 20 20 | 110 0 20 80" style='break-after:column;)html"
       u8R"html(align-self:flex-start'>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="220 0 20 40" style=''>ab<br>ab</p><p rects="220 40 20 40" )html"
       u8R"html(style=''>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100" class=f style=''>)html"
       u8R"html(<p rects="0 0 20 100" style='break-after:column'>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div></div>)html"});
  }

  TEST_CASE("ColumnLayout: rows with a height of their own in columns",
            "[Layout][ColumnLayout][css-grid-2:pagination][css-flexbox-1:pagination]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 25px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 75">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 75 90 25 | 110 0 90 95" class=g style='grid-auto-rows:60px'>)html"
       u8R"html(<p rects="0 75 90 25 | 110 0 90 35">ab<br>ab<br>ab</p><p rects="110 35 90 60">ab</p>)html"
       u8R"html(</div><p rects="220 0 90 25">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 75">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 75 90 25 | 110 0 90 100 | 220 0 90 15" class=g )html"
       u8R"html(style='grid-auto-rows:70px'><p rects="0 75 90 25 | 110 0 90 45">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 45 90 55 | 220 0 90 15">ab</p></div><p rects="220 15 90 25">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 75">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 75 90 25 | 110 0 90 100 | 220 0 90 10" class=g )html"
       u8R"html(style='grid-auto-rows:minmax(60px,auto)'><p rects="0 75 90 25 | 110 0 90 )html"
       u8R"html(50">ab<br>ab<br>ab</p><p rects="110 50 90 50 | 220 0 90 10">ab</p></div>)html"
       u8R"html(<p rects="220 10 90 25">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 75">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 75 90 25 | 110 0 90 100 | 220 0 90 25" class=g style='height:150px;)html"
       u8R"html(grid-template-rows:60px 1fr'><p rects="0 75 90 25 | 110 0 90 35">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 35 90 65 | 220 0 90 25">ab</p></div><p rects="220 25 90 25">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 75">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 75 90 25 | 110 0 90 95" class=g style='height:120px;)html"
       u8R"html(grid-template-rows:1fr 1fr'><p rects="0 75 90 25 | 110 0 90 50">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 50 90 45">ab</p></div><p rects="220 0 90 25">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 75">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 75 90 25 | 110 0 90 35" class=f style='height:60px'>)html"
       u8R"html(<p rects="0 75 20 25 | 110 0 20 35">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="20 75 20 25 | 130 0 20 35">ab</p></div><p rects="110 35 90 25">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 75">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 75 90 25 | 110 0 90 55" class=f style='height:80px;flex-wrap:wrap'>)html"
       u8R"html(<p rects="0 75 90 25 | 110 0 90 50" style='width:90px'>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 50 90 25" style='width:90px'>ab</p></div>)html"
       u8R"html(<p rects="110 55 90 25">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 75">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 75 90 25 | 110 0 90 55" class=k style='height:80px'>)html"
       u8R"html(<p rects="0 75 90 25 | 110 0 90 50">ab<br>ab<br>ab</p><p rects="110 50 90 25">ab</p>)html"
       u8R"html(</div><p rects="110 55 90 25">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 75">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 75 90 25 | 110 0 90 60" class=k><p rects="0 75 90 25 | 110 0 90 35" )html"
       u8R"html(style='height:60px'>ab<br>ab<br>ab</p><p rects="110 35 90 25">ab</p></div>)html"
       u8R"html(<p rects="110 60 90 25">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 75">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 75 90 25 | 110 0 90 35" class=f><p rects="0 75 20 25 | 110 0 20 35" )html"
       u8R"html(style='height:60px'>ab<br>ab<br>ab</p><p rects="20 75 20 25 | 130 0 20 35">ab</p>)html"
       u8R"html(</div><p rects="110 35 90 25">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 70" style='height:70px;'></div>)html"
       u8R"html(<div rects="0 70 90 30 | 110 0 90 90" class=g style='grid-auto-rows:60px'>)html"
       u8R"html(<p rects="0 70 90 30 | 110 0 90 30">ab<br>ab<br>ab</p><p rects="110 30 90 60">ab</p>)html"
       u8R"html(</div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 70" style='height:70px;'></div>)html"
       u8R"html(<div rects="0 70 90 30 | 110 0 90 90" class=g style='grid-auto-rows:60px;)html"
       u8R"html(align-items:start'><p rects="0 70 90 30 | 110 0 90 40">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 30 90 20">ab</p></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 70" style='height:70px;'></div>)html"
       u8R"html(<div rects="0 70 90 30 | 110 0 90 90" class=g style='grid-auto-rows:60px;)html"
       u8R"html(align-items:center'><p rects="0 70 90 30 | 110 0 90 40">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 50 90 20">ab</p></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 70" style='height:70px;'></div>)html"
       u8R"html(<div rects="110 0 90 100 | 220 0 90 80" class=g style='grid-auto-rows:80px;)html"
       u8R"html(align-items:end'><p rects="110 20 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="220 60 90 20">ab</p></div><p rects="220 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 70" style='height:70px;'></div>)html"
       u8R"html(<div rects="0 70 90 30 | 110 0 90 90" class=g style='height:120px;)html"
       u8R"html(grid-template-rows:1fr 1fr'><p rects="0 70 90 30 | 110 0 90 40">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 40 90 60">ab</p></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 70" style='height:70px;'></div>)html"
       u8R"html(<div rects="0 70 90 30 | 110 0 90 30" class=f style='height:60px'>)html"
       u8R"html(<p rects="0 70 20 30 | 110 0 20 30">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="20 70 20 30 | 130 0 20 30">ab</p></div><p rects="110 30 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 70" style='height:70px;'></div>)html"
       u8R"html(<div rects="0 70 90 30 | 110 0 90 50" class=k style='height:80px'>)html"
       u8R"html(<p rects="0 70 90 30 | 110 0 90 40">ab<br>ab<br>ab</p><p rects="110 40 90 20">ab</p>)html"
       u8R"html(</div><p rects="110 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 70" style='height:70px;'></div>)html"
       u8R"html(<div rects="0 70 90 30 | 110 0 90 40" class=f><p rects="0 70 20 30 | 110 0 20 40" )html"
       u8R"html(style='height:70px'>ab<br>ab<br>ab</p><p rects="20 70 20 30 | 130 0 20 40">ab</p>)html"
       u8R"html(</div><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 70" style='height:70px;'></div>)html"
       u8R"html(<div rects="0 70 90 30 | 110 0 90 40" class=f style='height:70px;)html"
       u8R"html(align-items:center'><p rects="0 75 20 25 | 110 0 20 40">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="130 0 20 20">ab</p></div><p rects="110 40 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: balanced columns are as high as flex and grid items need",
            "[Layout][ColumnLayout][css-multicol-1:cf]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 60 | 110 0 90 60" class=k>)html"
       u8R"html(<p rects="0 0 90 40">ab<br>ab</p><p rects="0 40 90 20 | 110 0 90 20">ab<br>ab</p>)html"
       u8R"html(<p rects="110 20 90 40">ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 60 | 110 0 90 60" class=f>)html"
       u8R"html(<p rects="0 0 20 60 | 110 0 20 60">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="20 0 20 60 | 130 0 20 60">ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 70"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 50 | 110 0 90 40" class=k><div rects="0 20 90 50" )html"
       u8R"html(style='height:50px;break-inside:avoid'></div><p rects="110 0 90 40">ab<br>ab</p>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 60 | 110 0 90 60" class=g>)html"
       u8R"html(<p rects="0 0 90 40">ab<br>ab</p><p rects="0 40 90 20 | 110 0 90 20">ab<br>ab</p>)html"
       u8R"html(<p rects="110 20 90 40">ab<br>ab</p></div></div>)html"});
    // Forced breaks in items leave no use in higher columns.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 280"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 240 | 110 0 90 20" class=g style='grid-template-columns:1fr;)html"
       u8R"html(align-items:flex-start'><p rects="0 40 90 80" style=''>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="0 120 90 40" style='grid-row:span 2'>ab<br>ab</p>)html"
       u8R"html(<p rects="0 180 90 30" style='margin:20px 0;padding:5px 0;break-after:column'>ab</p>)html"
       u8R"html(<p rects="110 0 90 20" style='align-self:flex-start'>ab</p></div>)html"
       u8R"html(<div rects="110 20 90 260 | 220 0 90 30" class=g style='grid-template-columns:1fr'>)html"
       u8R"html(<p rects="110 20 90 70" style='padding:5px 0'>ab<br>ab<br>ab</p>)html"
       u8R"html(<img rects="110 110 20 50" style='width:20px;height:30px;margin:20px 0;)html"
       u8R"html(padding:10px 0;break-inside:avoid'><div rects="110 180 90 100 | 220 0 90 30" )html"
       u8R"html(style='grid-row:span 2'><div rects="110 180 90 100 | 220 0 90 30" class=k style=''>)html"
       u8R"html(<p rects="110 180 90 100" style='break-inside:avoid'>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<img rects="220 0 20 30" style='width:20px;height:30px;break-before:column'></div>)html"
       u8R"html(</div></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 90"><div rects="0 0 90 90 | 110 0 90 20" class=k )html"
       u8R"html(style='row-gap:30px'><p rects="0 0 90 20" style='break-before:column;)html"
       u8R"html(break-before:avoid'>ab</p><p rects="0 50 90 40 | 110 0 90 20" )html"
       u8R"html(style=''>ab<br>ab<br>ab</p></div><div rects="110 20 90 20" class=k style=''>)html"
       u8R"html(<p rects="110 20 90 20" style=''>ab</p></div><p rects="110 40 90 40">ab<br>ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><div rects="0 0 90 40 | 110 0 90 20" class=f )html"
       u8R"html(style=''><p rects="0 0 20 40 | 110 0 20 20" style=''>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="20 0 20 40 | 130 0 20 20" style='align-self:flex-end'>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="40 0 20 40 | 150 0 20 20" style=''>ab</p>)html"
       u8R"html(<p rects="60 0 20 40 | 170 0 20 20" style=''>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 90" class=k style='height:90px;)html"
       u8R"html(justify-content:space-between'><p rects="0 0 90 60" style='break-inside:avoid;)html"
       u8R"html(break-before:column'>ab<br>ab<br>ab</p></div><div rects="110 0 90 100" class=f )html"
       u8R"html(style='flex-wrap:wrap;align-items:flex-start'><p rects="110 0 40 100" )html"
       u8R"html(style='width:40px'>ab<br>ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 105"><div rects="0 0 90 105 | 110 0 90 25" class=k )html"
       u8R"html(style='padding:5px 0;align-items:flex-start'><p rects="0 5 20 20" style=''>ab</p>)html"
       u8R"html(<p rects="0 25 20 80 | 110 0 20 20" style=''>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 25 90 40">ab<br>ab</p><div rects="110 65 90 40" class=f style=''>)html"
       u8R"html(<p rects="110 65 20 40" style='padding:10px 0'>ab</p></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: table rows break between each other and in their cells",
            "[Layout][ColumnLayout][css-tables-3:fragmentation]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 20"><tr rects="0 60 20 20">)html"
       u8R"html(<td rects="0 60 20 20">ab<tr rects="0 80 20 20">)html"
       u8R"html(<td rects="0 80 20 20">ab<tr rects="110 0 20 20"><td rects="110 0 20 20">ab</table>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 40"><tr rects="0 60 20 20">)html"
       u8R"html(<td rects="0 60 20 20">ab<tr rects="0 80 20 20 | 110 0 20 20">)html"
       u8R"html(<td rects="0 80 20 20 | 110 0 20 20">ab<br>ab<tr rects="110 20 20 20">)html"
       u8R"html(<td rects="110 20 20 20">ab</table><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 40 40 | 110 0 40 80"><tr rects="0 60 40 40 | 110 0 40 40">)html"
       u8R"html(<td rects="0 60 20 40 | 110 0 20 40">ab<br>ab<br>ab<br>ab<td rects="20 60 20 40 | )html"
       u8R"html(130 0 20 40">ab<tr rects="110 40 40 40"><td rects="110 40 20 40">ab<td rects="130 40 )html"
       u8R"html(20 40">ab<br>ab</table><p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<table rects="0 40 20 60 | 110 0 20 20"><thead rects="0 40 20 20">)html"
       u8R"html(<tr rects="0 40 20 20"><td rects="0 40 20 20">ab<tbody rects="0 60 20 40 | 110 0 20 )html"
       u8R"html(20"><tr rects="0 60 20 20"><td rects="0 60 20 20">ab<tr rects="0 80 20 20">)html"
       u8R"html(<td rects="0 80 20 20">ab<tr rects="110 0 20 20"><td rects="110 0 20 20">ab</table>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 40 40 | 110 0 40 30"><tr rects="0 60 40 40 | 110 0 40 30">)html"
       u8R"html(<td rects="0 60 20 40 | 110 0 20 30" style="padding:10px 0">ab<br>ab<td rects="20 60 )html"
       u8R"html(20 40 | 130 0 20 30">ab</table><p rects="110 30 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 28 40 | 110 0 28 46" style='border-collapse:collapse'>)html"
       u8R"html(<tr rects="2 62 24 24"><td rects="2 62 24 24" style="border:4px solid">ab<tr )html"
       u8R"html(rects="112 0 24 44"><td rects="112 0 24 44" style="border:4px )html"
       u8R"html(solid">ab<br>ab</table><p rects="110 46 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 40" style='height:80px'><tr rects="0 60 20 40">)html"
       u8R"html(<td rects="0 60 20 40">ab<tr rects="110 0 20 40"><td rects="110 0 20 40">ab</table>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 40 50" style=''>)html"
       u8R"html(<tr rects="0 0 40 50"><td rects="0 0 20 50"><img rects="0 0 20 50" style='width:20px;)html"
       u8R"html(height:50px;display:block'><td rects="20 0 20 50">ab</table>)html"
       u8R"html(<table rects="0 50 30 30" style='border-spacing:5px'><tr>)html"
       u8R"html(<td rects="5 55 20 20">ab</table><p rects="0 80 90 20 | 110 0 90 20">ab<br>ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 40 80" style=''>)html"
       u8R"html(<tr rects="0 0 40 80"><td rects="0 0 20 80" style="height:50px">ab<br>ab<br>ab<br>ab<)html"
       u8R"html(td rects="20 0 20 80">ab<br>ab</table><p rects="0 80 90 20 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab</p><table rects="110 60 55 40 | 220 0 55 100 | 330 0 55 100 )html"
       u8R"html(| 440 0 55 100 | 550 0 55 65" style='border-spacing:5px'><tr>)html"
       u8R"html(<td rects="115 65 20 35 | 225 0 20 90" rowspan=2>ab<br>ab<td rects="140 65 20 35 | )html"
       u8R"html(250 0 20 40">ab<br>ab<br>ab<tr><td rects="250 45 20 55 | 360 0 20 )html"
       u8R"html(20">ab<br>ab<br>ab<tr style='break-after:column'>)html"
       u8R"html(<td rects="335 25 20 75 | 445 0 20 20">ab<br>ab<br>ab<td rects="360 25 20 75 | 470 0 )html"
       u8R"html(20 20">ab<br>ab<br>ab<br>ab<tr><td rects="555 0 20 60" )html"
       u8R"html(style="vertical-align:top">ab<br>ab<br>ab<td rects="580 0 20 60">ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 40 100 | 110 0 40 100 | 220 0 40 )html"
       u8R"html(40" style=''><tr rects="0 0 40 70"><td rects="0 0 20 70">ab<br>ab<td rects="20 0 20 )html"
       u8R"html(70" style="padding:5px 0">ab<br>ab<br>ab<tr rects="0 70 40 30 | 110 0 40 60">)html"
       u8R"html(<td rects="0 70 20 30 | 110 0 20 60">ab<br>ab<br>ab<br>ab<td rects="20 70 20 30 | )html"
       u8R"html(130 0 20 60"><div rects="20 70 20 30" style='height:30px'></div>)html"
       u8R"html(<tr rects="110 60 40 40 | 220 0 40 40"><td rects="110 60 20 40 | 220 0 20 40" )html"
       u8R"html(style="height:50px">ab<br>ab<br>ab<br>ab<td rects="130 60 20 40 | 240 0 20 )html"
       u8R"html(40">ab<br>ab<br>ab</table><table rects="220 40 40 60 | 330 0 40 20" style=''>)html"
       u8R"html(<tr rects="220 40 40 20"><td rects="220 40 40 20">ab<tr rects="220 60 40 40 | 330 0 )html"
       u8R"html(40 20"><td rects="220 60 40 40 | 330 0 40 20"><div rects="220 60 20 40 | 330 0 20 )html"
       u8R"html(20" style='float:left;width:20px'>ab<br>ab<br>ab</div>ab</table></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 60"><table rects="0 0 40 60 | 110 0 40 60">)html"
       u8R"html(<tr rects="0 0 40 60 | 110 0 40 60"><td rects="0 0 20 60 | 110 0 20 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<td rects="20 0 20 60 | 130 0 20 )html"
       u8R"html(60">ab<br>ab</table></div>)html"});
    // A row starts past the spacing at its sides in Chrome.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 30 40 | 110 0 30 45" style='border-spacing:5px'>)html"
       u8R"html(<tr rects="0 65 30 20"><td rects="5 65 20 20">ab<tr rects="110 0 30 40">)html"
       u8R"html(<td rects="115 0 20 40">ab<br>ab</table><p rects="110 45 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: cells that columns break have their content at the top",
            "[Layout][ColumnLayout][css-tables-3:fragmentation][CSS2:propdef-vertical-align]")
  {
    // Others are aligned in their row.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 40 40 | 110 0 40 20"><tr rects="0 60 40 40 | 110 0 40 20">)html"
       u8R"html(<td rects="0 60 20 40 | 110 0 20 20">ab<br>ab<br>ab<td rects="20 60 20 40 | 130 0 20 )html"
       u8R"html(20" style="vertical-align:middle">ab</table><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 40 40 | 110 0 40 20"><tr rects="0 60 40 40 | 110 0 40 20">)html"
       u8R"html(<td rects="0 60 20 40 | 110 0 20 20">ab<br>ab<br>ab<td rects="20 60 20 40 | 130 0 20 )html"
       u8R"html(20" style="vertical-align:bottom">ab</table><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="0 20 40 60"><tr rects="0 20 40 60">)html"
       u8R"html(<td rects="0 20 20 60" style='vertical-align:middle;)html"
       u8R"html(padding:0 0'>ab<br>ab<br>ab<td rects="20 20 20 60" )html"
       u8R"html(style='vertical-align:middle'>ab</table><p rects="0 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="0 20 40 60"><tr rects="0 20 40 60">)html"
       u8R"html(<td rects="0 20 20 60" style='vertical-align:bottom;)html"
       u8R"html(padding:0 0'>ab<br>ab<br>ab<td rects="20 20 20 60" )html"
       u8R"html(style='vertical-align:bottom'>ab</table><p rects="0 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="0 20 40 80"><tr rects="0 20 40 80">)html"
       u8R"html(<td rects="0 20 20 80" style='vertical-align:baseline;)html"
       u8R"html(padding:10px 0'>ab<br>ab<br>ab<td rects="20 20 20 80" )html"
       u8R"html(style='vertical-align:baseline'>ab</table><p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 40 40 | 110 0 40 20"><tr rects="0 60 40 40 | 110 0 40 20">)html"
       u8R"html(<td rects="0 60 20 40 | 110 0 20 20" style='vertical-align:middle;)html"
       u8R"html(padding:0 0'>ab<br>ab<br>ab<td rects="20 60 20 40 | 130 0 20 20" )html"
       u8R"html(style='vertical-align:middle'>ab</table><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 40 40 | 110 0 40 20"><tr rects="0 60 40 40 | 110 0 40 20">)html"
       u8R"html(<td rects="0 60 20 40 | 110 0 20 20" style='vertical-align:bottom;)html"
       u8R"html(padding:0 0'>ab<br>ab<br>ab<td rects="20 60 20 40 | 130 0 20 20" )html"
       u8R"html(style='vertical-align:bottom'>ab</table><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 40 40 | 110 0 40 50"><tr rects="0 60 40 40 | 110 0 40 50">)html"
       u8R"html(<td rects="0 60 20 40 | 110 0 20 50" style='vertical-align:baseline;)html"
       u8R"html(padding:10px 0'>ab<br>ab<br>ab<td rects="20 60 20 40 | 130 0 20 50" )html"
       u8R"html(style='vertical-align:baseline'>ab</table><p rects="110 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 80 40 20 | 110 0 40 40"><tr rects="0 80 40 20 | 110 0 40 40">)html"
       u8R"html(<td rects="0 80 20 20 | 110 0 20 40" style='vertical-align:middle;)html"
       u8R"html(padding:0 0'>ab<br>ab<br>ab<td rects="20 80 20 20 | 130 0 20 40" )html"
       u8R"html(style='vertical-align:middle'>ab</table><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 80 40 20 | 110 0 40 40"><tr rects="0 80 40 20 | 110 0 40 40">)html"
       u8R"html(<td rects="0 80 20 20 | 110 0 20 40" style='vertical-align:bottom;)html"
       u8R"html(padding:0 0'>ab<br>ab<br>ab<td rects="20 80 20 20 | 130 0 20 40" )html"
       u8R"html(style='vertical-align:bottom'>ab</table><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="110 0 40 80"><tr rects="110 0 40 80">)html"
       u8R"html(<td rects="110 0 20 80" style='vertical-align:baseline;)html"
       u8R"html(padding:10px 0'>ab<br>ab<br>ab<td rects="130 0 20 80" )html"
       u8R"html(style='vertical-align:baseline'>ab</table><p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 40 40 | 110 0 40 60"><tr rects="0 60 40 40 | 110 0 40 0">)html"
       u8R"html(<td rects="0 60 20 40 | 110 0 20 60" rowspan=2 style='vertical-align:middle'>ab<td )html"
       u8R"html(rects="20 60 20 40" style='vertical-align:middle'>ab<br>ab<tr rects="110 0 40 60">)html"
       u8R"html(<td rects="130 0 20 60" style='vertical-align:middle'>ab<br>ab<br>ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 40 40 | 110 0 40 60"><tr rects="0 60 40 40 | 110 0 40 0">)html"
       u8R"html(<td rects="0 60 20 40 | 110 0 20 60" rowspan=2 style='vertical-align:baseline'>ab<td )html"
       u8R"html(rects="20 60 20 40" style='vertical-align:baseline'>ab<br>ab<tr rects="110 0 40 60">)html"
       u8R"html(<td rects="130 0 20 60" style='vertical-align:baseline'>ab<br>ab<br>ab</table></div>)html"});
  }

  TEST_CASE(
    "ColumnLayout: breaks avoided and forced at table rows",
    "[Layout][ColumnLayout][css-tables-3:fragmentation][css-break-3:break-between][css-break-3:break-within]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 40"><tr rects="0 60 20 20">)html"
       u8R"html(<td rects="0 60 20 20">ab<tr rects="110 0 20 40" style='break-inside:avoid'>)html"
       u8R"html(<td rects="110 0 20 40">ab<br>ab</table><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="110 0 20 40" style='break-inside:avoid'><tr rects="110 0 20 20">)html"
       u8R"html(<td rects="110 0 20 20">ab<tr rects="110 20 20 20">)html"
       u8R"html(<td rects="110 20 20 20">ab</table><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 20"><tr rects="0 60 20 20">)html"
       u8R"html(<td rects="0 60 20 20">ab<tr rects="110 0 20 20" style='break-before:column'>)html"
       u8R"html(<td rects="110 0 20 20">ab</table><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="110 0 40 60"><tr rects="110 0 40 60"><td rects="110 0 20 60">)html"
       u8R"html(<img rects="110 5 20 50" style='width:20px;height:50px;display:block'>)html"
       u8R"html(<td rects="130 0 20 60">ab<br>ab<br>ab</table><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 20 100 | 110 0 20 100 | 220 0 20 )html"
       u8R"html(60" style='border-collapse:collapse;break-inside:avoid'><tr rects="0 0 20 80">)html"
       u8R"html(<td rects="0 0 20 80">ab<br>ab<br>ab<br>ab<tr rects="110 0 20 20" )html"
       u8R"html(style='break-before:column'><td rects="110 0 20 20">ab<tr rects="110 20 20 70">)html"
       u8R"html(<td rects="110 20 20 70" style="padding:5px 0">ab<br>ab<br>ab<tr rects="220 0 20 )html"
       u8R"html(60"><td rects="220 0 20 60">ab<br>ab<br>ab</table>)html"
       u8R"html(<table rects="220 60 30 40 | 330 0 30 100 | 440 0 30 45" style='border-spacing:5px'>)html"
       u8R"html(<tr><td rects="225 65 20 35 | 335 0 20 55"><div rects="225 65 20 35 | 335 0 20 55" )html"
       u8R"html(style='height:90px'></div><tr><td rects="335 60 20 20" )html"
       u8R"html(style="vertical-align:bottom">ab<tr><td rects="445 0 20 40">ab<br>ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="0 80 90 20">ab</p><table rects="110 0 20 100 | 220 0 20 60" )html"
       u8R"html(style='break-inside:avoid'><tr rects="110 0 20 20">)html"
       u8R"html(<td rects="110 0 20 20">ab<tr rects="110 20 20 50"><td rects="110 20 20 50">)html"
       u8R"html(<img rects="110 20 20 50" style='width:20px;height:50px;display:block'>)html"
       u8R"html(<tr rects="110 70 20 20"><td rects="110 70 20 20">ab<tr rects="220 0 20 60" )html"
       u8R"html(style='break-before:column'><td rects="220 0 20 60">ab<br>ab<br>ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 30 100 | 110 0 30 100 | 220 0 30 )html"
       u8R"html(25" style='border-spacing:5px'><tr style='break-before:avoid'><td rects="5 5 20 50">)html"
       u8R"html(<img rects="5 5 20 50" style='width:20px;height:50px;display:block'><tr>)html"
       u8R"html(<td rects="115 0 20 50"><img rects="115 0 20 50" style='width:20px;height:50px;)html"
       u8R"html(display:block'><tr><td rects="115 55 20 45 | 225 0 20 20">ab<br>ab<br>ab</table>)html"
       u8R"html(<p rects="220 25 90 60">ab<br>ab<br>ab</p><table rects="330 0 40 100 | 440 0 40 100 )html"
       u8R"html(| 550 0 40 70" style=''><tr rects="330 0 40 40">)html"
       u8R"html(<td rects="330 0 20 40">ab<br>ab<td rects="350 0 20 40">ab<tr rects="440 0 40 80" )html"
       u8R"html(style='break-before:column'><td rects="440 0 20 80">ab<br>ab<br>ab<br>ab<td )html"
       u8R"html(rects="460 0 20 80">ab<br>ab<br>ab<br>ab<tr rects="440 80 40 20 | 550 0 40 70">)html"
       u8R"html(<td rects="440 80 20 20 | 550 0 20 70" style="height:50px">ab<br>ab<br>ab<td )html"
       u8R"html(rects="460 80 20 20 | 570 0 20 70"><div rects="460 80 20 20 | 570 0 20 70" )html"
       u8R"html(style='height:90px'></div></table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 70" style=''>)html"
       u8R"html(<tr rects="0 60 20 40 | 110 0 20 20"><td rects="0 60 0 40 | 110 0 0 70" rowspan=2>)html"
       u8R"html(<div rects="0 60 0 40 | 110 0 0 50" style='height:90px'></div>)html"
       u8R"html(<td rects="0 60 20 40 | 110 0 20 20">ab<br>ab<br>ab<tr rects="110 20 20 50" )html"
       u8R"html(style='break-after:column'><td rects="110 20 20 50" style="padding:5px )html"
       u8R"html(0">ab<br>ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 20 100 | 110 0 20 100 | 220 0 20 )html"
       u8R"html(100 | 330 0 20 50" style=''><tr rects="0 0 20 40" style='break-after:column'>)html"
       u8R"html(<td rects="0 0 20 40" style="vertical-align:middle">ab<br>ab<tr rects="110 0 20 80">)html"
       u8R"html(<td rects="110 0 20 80" style="vertical-align:bottom">ab<br>ab<br>ab<br>ab<tr )html"
       u8R"html(rects="110 80 20 20 | 220 0 20 60"><td rects="110 80 20 20 | 220 0 20 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<tr rects="220 60 20 40 | 330 0 20 50">)html"
       u8R"html(<td rects="220 60 20 40 | 330 0 20 50"><div rects="220 60 20 40 | 330 0 20 50" )html"
       u8R"html(style='height:90px'></div></table><table rects="330 50 60 50 | 440 0 60 100 | 550 0 )html"
       u8R"html(60 60" style=''><tr rects="330 50 60 50 | 440 0 60 40">)html"
       u8R"html(<td rects="330 50 20 50 | 440 0 20 90" rowspan=2>)html"
       u8R"html(<div rects="330 50 20 50 | 440 0 20 40" style='height:90px'></div>)html"
       u8R"html(<td rects="350 50 40 50 | 460 0 40 40">ab<br>ab<br>ab<br>ab<tr rects="440 40 60 60">)html"
       u8R"html(<td rects="460 40 40 60"><div rects="460 40 20 60" style='float:left;)html"
       u8R"html(width:20px'>ab<br>ab<br>ab</div>ab<tr rects="550 0 60 60">)html"
       u8R"html(<td rects="550 0 20 60" style="vertical-align:middle">ab<br>ab<br>ab<td rects="570 0 )html"
       u8R"html(40 60">ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 40 40" )html"
       u8R"html(style='border-collapse:collapse'><tr rects="0 0 40 40">)html"
       u8R"html(<td rects="0 0 20 40">ab<br>ab<td rects="20 0 20 40">ab</table>)html"
       u8R"html(<table rects="0 40 70 60 | 110 0 70 90" style='border-spacing:10px;height:150px'>)html"
       u8R"html(<tr style='break-after:column'><td rects="10 50 20 40">ab<br>ab<td rects="40 50 20 )html"
       u8R"html(40">ab<br>ab<tr style='break-after:column'><td rects="120 0 20 80">)html"
       u8R"html(<div rects="120 15 20 50" style='height:50px'></div>)html"
       u8R"html(<td rects="150 0 20 80" style="vertical-align:middle">ab<br>ab<br>ab<br>ab</table>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="0 20 90 20">ab</p><table rects="0 40 55 60 | 110 0 55 70" )html"
       u8R"html(style='border-spacing:5px'><tr style='break-before:avoid'>)html"
       u8R"html(<td rects="5 45 20 55 | 115 0 20 50" rowspan=2>ab<td rects="30 45 20 55 | 140 0 20 )html"
       u8R"html(20">ab<br>ab<br>ab<tr style='break-inside:avoid'>)html"
       u8R"html(<td rects="140 25 20 40">ab<br>ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 60 100 | 110 0 60 100 | 220 0 60 )html"
       u8R"html(40" style=''><tr rects="0 0 60 60"><td rects="0 0 20 60" style="vertical-align:top">)html"
       u8R"html(<img rects="0 0 20 50" style='width:20px;height:50px;display:block'>)html"
       u8R"html(<td rects="20 0 40 60"><div rects="20 0 20 60" style='float:left;)html"
       u8R"html(width:20px'>ab<br>ab<br>ab</div>ab<tr rects="110 0 60 50" )html"
       u8R"html(style='break-before:avoid'><td rects="110 0 20 50">)html"
       u8R"html(<img rects="110 0 20 50" style='width:20px;height:50px;display:block'>)html"
       u8R"html(<td rects="130 0 40 50">ab<br>ab<tr rects="110 50 60 50 | 220 0 60 40">)html"
       u8R"html(<td rects="110 50 20 50 | 220 0 20 40">ab<br>ab<br>ab<br>ab<td rects="130 50 40 50 | )html"
       u8R"html(240 0 40 40" style="height:50px"><div rects="130 50 40 50 | 240 0 40 40" )html"
       u8R"html(style='height:90px'></div></table></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="0 20 20 60 | 110 0 20 60"><tr rects="0 20 20 20">)html"
       u8R"html(<td rects="0 20 20 20">ab<tr rects="110 0 20 60" style='break-inside:avoid'>)html"
       u8R"html(<td rects="110 0 20 60">ab<br>ab<br>ab</table><p rects="110 60 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: cells that span rows, captions and borders in columns",
            "[Layout][ColumnLayout][css-tables-3:fragmentation]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 20"><caption rects="0 60 20 20">ab<tr rects="0 )html"
       u8R"html(80 20 20"><td rects="0 80 20 20">ab<tr rects="110 0 20 20">)html"
       u8R"html(<td rects="110 0 20 20">ab</table><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 80 20 20 | 110 0 20 40"><caption rects="0 80 20 20 | 110 0 20 )html"
       u8R"html(20">ab<br>ab<tr rects="110 20 20 20"><td rects="110 20 20 20">ab</table>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 20"><caption rects="0 80 20 20 | 110 0 20 20" )html"
       u8R"html(style="caption-side:bottom">ab<br>ab<tr rects="0 60 20 20">)html"
       u8R"html(<td rects="0 60 20 20">ab</table><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 40 40 | 110 0 40 53.344"><tr rects="0 60 40 26.656 | 110 0 40 0">)html"
       u8R"html(<td rects="0 60 20 40 | 110 0 20 40" rowspan=2>ab<br>ab<br>ab<br>ab<td rects="20 60 )html"
       u8R"html(20 26.656">ab<tr rects="110 0 40 53.344"><td rects="130 0 20 )html"
       u8R"html(53.344">ab<br>ab</table><p rects="110 53.344 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40" style=''><tr rects="0 60 20 40">)html"
       u8R"html(<td rects="0 60 20 40">ab<br>ab</table><table rects="110 0 40 100 | 220 0 40 100 | )html"
       u8R"html(330 0 40 20" style='border-spacing:5px;border-collapse:collapse'>)html"
       u8R"html(<tr style='break-before:column'><td rects="110 0 20 60" style="vertical-align:top" )html"
       u8R"html(rowspan=2>ab<br>ab<td rects="130 0 20 30"><div rects="130 0 20 30" )html"
       u8R"html(style='height:30px'></div><tr><td rects="130 30 20 30" style="padding:5px 0">ab<tr>)html"
       u8R"html(<td rects="220 0 20 60" style="height:50px">ab<br>ab<br>ab<td rects="240 0 20 60">)html"
       u8R"html(<img rects="240 5 20 50" style='width:20px;height:50px;display:block'><tr>)html"
       u8R"html(<td rects="220 60 20 40 | 330 0 20 20">ab<br>ab<br>ab<td rects="240 60 20 40 | 350 0 )html"
       u8R"html(20 20" style="vertical-align:middle">ab<br>ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 40 100 | 110 0 40 60" style=''>)html"
       u8R"html(<tr rects="0 0 40 40"><td rects="0 0 20 40">ab<td rects="20 0 20 40">ab<br>ab<tr )html"
       u8R"html(rects="0 40 40 20"><td rects="0 40 20 40" rowspan=2>ab<br>ab<td rects="20 40 20 )html"
       u8R"html(20">ab<tr rects="0 60 40 20"><td rects="20 60 20 20">ab<tr rects="0 80 40 20 | 110 0 )html"
       u8R"html(40 60"><td rects="0 80 20 20 | 110 0 20 60">ab<td rects="20 80 20 20 | 130 0 20 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 100 | 220 0 20 40" style=''>)html"
       u8R"html(<tr rects="0 60 20 40 | 110 0 20 45 | 220 0 20 0">)html"
       u8R"html(<td rects="0 60 0 40 | 110 0 0 100 | 220 0 0 10" style="height:50px" rowspan=2>)html"
       u8R"html(<div rects="0 60 0 30" style='height:30px'></div>)html"
       u8R"html(<td rects="0 60 20 40 | 110 0 20 45" style="padding:5px 0">ab<br>ab<br>ab<tr )html"
       u8R"html(rects="110 45 20 55 | 220 0 20 40"><td rects="110 45 20 55 | 220 0 20 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="110 0 40 100 | 220 0 40 100 | 330 0 40 80" style='break-inside:avoid'>)html"
       u8R"html(<tr rects="110 0 40 60" style='break-before:column'>)html"
       u8R"html(<td rects="110 0 20 60">ab<br>ab<br>ab<td rects="130 0 20 60">)html"
       u8R"html(<div rects="130 15 20 30" style='height:30px'></div>)html"
       u8R"html(<tr rects="110 60 40 40 | 220 0 40 20" style='break-after:column'>)html"
       u8R"html(<td rects="110 60 20 40 | 220 0 20 100" style="vertical-align:middle" )html"
       u8R"html(rowspan=2>ab<br>ab<br>ab<td rects="130 60 20 40 | 240 0 20 20" )html"
       u8R"html(style="vertical-align:top">ab<br>ab<br>ab<tr rects="330 0 40 80">)html"
       u8R"html(<td rects="350 0 20 80">ab<br>ab<br>ab<br>ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 20 100 | 110 0 20 100 | 220 0 20 )html"
       u8R"html(80" style='break-inside:avoid'><caption rects="220 20 20 60" )html"
       u8R"html(style='caption-side:bottom'>ab<br>ab<br>ab</caption><tr rects="0 0 20 20">)html"
       u8R"html(<td rects="0 0 20 20">ab<tr rects="0 20 20 20">)html"
       u8R"html(<td rects="0 20 20 20" style="vertical-align:bottom">ab<tr rects="110 0 20 80" )html"
       u8R"html(style='break-inside:avoid'><td rects="110 0 20 80">ab<br>ab<br>ab<br>ab<tr )html"
       u8R"html(rects="110 80 20 20 | 220 0 20 20"><td rects="110 80 20 20 | 220 0 20 20" )html"
       u8R"html(style="vertical-align:middle">ab<br>ab</table><p rects="220 80 90 20 | 330 0 90 )html"
       u8R"html(20">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 46 100 | 110 0 46 73" )html"
       u8R"html(style='border:3px solid'><caption rects="110 53 46 20" )html"
       u8R"html(style='caption-side:bottom'>ab</caption><tr rects="3 3 40 20">)html"
       u8R"html(<td rects="3 3 20 80" rowspan=2>ab<br>ab<br>ab<td rects="23 3 20 20">ab<tr rects="3 )html"
       u8R"html(23 40 60"><td rects="23 23 20 60">ab<br>ab<br>ab<tr rects="113 0 40 50">)html"
       u8R"html(<td rects="113 0 20 50">ab<br>ab<td rects="133 0 20 50" )html"
       u8R"html(style="height:50px">ab<br>ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 40 90" style=''>)html"
       u8R"html(<tr rects="0 0 40 90"><td rects="0 0 20 90">ab<br>ab<td rects="20 0 20 90" )html"
       u8R"html(style="padding:5px 0">ab<br>ab<br>ab<br>ab</table>)html"
       u8R"html(<table rects="0 90 20 10 | 110 0 20 100" style=''>)html"
       u8R"html(<caption rects="110 40 20 60" style='caption-side:bottom'>ab<br>ab<br>ab</caption>)html"
       u8R"html(<tr rects="0 90 20 10 | 110 0 20 20"><td rects="0 90 20 10 | 110 0 20 20">)html"
       u8R"html(<div rects="0 90 20 10 | 110 0 20 20" style='height:30px'></div>)html"
       u8R"html(<tr rects="110 20 20 20"><td rects="110 20 20 20">ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 40 100 | 110 0 40 100 | 220 0 40 )html"
       u8R"html(100 | 330 0 40 100 | 440 0 40 20" style=''><caption rects="0 0 40 )html"
       u8R"html(60">ab<br>ab<br>ab</caption><tr rects="0 60 40 40 | 110 0 40 40">)html"
       u8R"html(<td rects="0 60 20 40 | 110 0 20 40">ab<br>ab<br>ab<br>ab<td rects="20 60 20 40 | )html"
       u8R"html(130 0 20 40" style="vertical-align:top">ab<br>ab<br>ab<br>ab<tr rects="220 0 40 50">)html"
       u8R"html(<td rects="220 0 20 50"><img rects="220 0 20 50" style='width:20px;height:50px;)html"
       u8R"html(display:block'><td rects="240 0 20 50">ab<br>ab<tr rects="220 50 40 50 | 330 0 40 )html"
       u8R"html(25" style='break-before:avoid'><td rects="220 50 20 50 | 330 0 20 25" )html"
       u8R"html(style="padding:5px 0">ab<br>ab<br>ab<td rects="240 50 20 50 | 350 0 20 25">ab<tr )html"
       u8R"html(rects="330 25 40 75 | 440 0 40 20"><td rects="330 25 20 75 | 440 0 20 20" )html"
       u8R"html(style="vertical-align:top">ab<br>ab<br>ab<br>ab<td rects="350 25 20 75 | 460 0 20 )html"
       u8R"html(20" style="height:50px">ab<br>ab<br>ab</table><p rects="440 20 90 40">ab<br>ab</p>)html"
       u8R"html(<p rects="440 60 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 46 56" style='border:3px solid'>)html"
       u8R"html(<tr rects="3 3 40 50"><td rects="3 3 20 50"><img rects="3 3 20 50" style='width:20px;)html"
       u8R"html(height:50px;display:block'><td rects="23 3 20 50" style="height:50px">ab</table>)html"
       u8R"html(<table rects="0 56 40 44 | 110 0 40 100 | 220 0 40 100 | 330 0 40 80" style=''>)html"
       u8R"html(<tr rects="0 56 40 44 | 110 0 40 40"><td rects="0 56 20 44 | 110 0 20 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<td rects="20 56 20 44 | 130 0 20 40" )html"
       u8R"html(style="vertical-align:bottom">ab<br>ab<br>ab<tr rects="110 40 40 60 | 220 0 40 20">)html"
       u8R"html(<td rects="110 40 20 60 | 220 0 20 20">ab<br>ab<td rects="130 40 20 60 | 240 0 20 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<tr rects="220 20 40 80">)html"
       u8R"html(<td rects="220 20 20 80">ab<br>ab<br>ab<br>ab<td rects="240 20 20 80">ab<br>ab<tr )html"
       u8R"html(rects="330 0 40 80"><td rects="330 0 20 80">ab<br>ab<br>ab<br>ab<td rects="350 0 20 )html"
       u8R"html(80"><div rects="350 15 20 50" style='height:50px'></div></table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 100 | 220 0 20 10" style='height:150px'>)html"
       u8R"html(<tr rects="0 60 20 40 | 110 0 20 100 | 220 0 20 10">)html"
       u8R"html(<td rects="0 60 20 40 | 110 0 20 100 | 220 0 20 10" )html"
       u8R"html(style="vertical-align:middle">ab<br>ab<br>ab<br>ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 26 76" style='border:3px solid'>)html"
       u8R"html(<tr rects="3 3 20 70"><td rects="3 3 20 70" style="padding:5px )html"
       u8R"html(0">ab<br>ab<br>ab</table><p rects="0 76 90 24 | 110 0 90 40">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="110 0 46 100 | 220 0 46 100 | 330 0 46 43" style='border:3px solid;)html"
       u8R"html(break-inside:avoid;height:90px'><tr rects="113 3 40 60">)html"
       u8R"html(<td rects="113 3 20 60">ab<br>ab<br>ab<td rects="133 3 20 60">ab<br>ab<tr rects="113 )html"
       u8R"html(63 40 37 | 223 0 40 60"><td rects="113 63 20 37 | 223 0 20 60">)html"
       u8R"html(<div rects="113 63 20 37 | 223 0 20 53" style='height:90px'></div>)html"
       u8R"html(<td rects="133 63 20 37 | 243 0 20 60">ab<br>ab<br>ab<br>ab<tr rects="223 60 40 40 | )html"
       u8R"html(333 0 40 40"><td rects="223 60 20 40 | 333 0 20 40">ab<br>ab<td rects="243 60 20 40 )html"
       u8R"html(| 353 0 20 40">ab<br>ab<br>ab<br>ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="110 0 26 100 | 220 0 26 76" style='border:3px solid'>)html"
       u8R"html(<tr rects="113 3 20 60"><td rects="113 3 20 60">ab<br>ab<br>ab<tr rects="113 63 20 )html"
       u8R"html(37 | 223 0 20 13" style='height:50px'><td rects="113 63 20 37 | 223 0 20 13">ab<tr )html"
       u8R"html(rects="223 13 20 60"><td rects="223 13 20 60">ab<br>ab<br>ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 20 100 | 110 0 20 60" )html"
       u8R"html(style='border-spacing:10px;border-collapse:collapse'><tr>)html"
       u8R"html(<td rects="0 0 20 50" style="vertical-align:middle">)html"
       u8R"html(<div rects="0 0 20 50" style='height:50px'></div><tr>)html"
       u8R"html(<td rects="0 50 20 50 | 110 0 20 40">ab<br>ab<br>ab<br>ab<tr>)html"
       u8R"html(<td rects="110 40 20 20">ab</table><p rects="110 60 90 40 | 220 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab</p><table rects="330 0 40 100 | 440 0 40 100 | 550 0 40 50" )html"
       u8R"html(style='border-spacing:10px;break-inside:avoid'><tr>)html"
       u8R"html(<td rects="340 10 20 80">ab<br>ab<br>ab<br>ab<tr>)html"
       u8R"html(<td rects="450 0 20 40">ab<br>ab<tr><td rects="450 50 20 20" )html"
       u8R"html(style="vertical-align:bottom">ab<tr><td rects="450 80 20 20 | 560 0 20 )html"
       u8R"html(40">ab<br>ab<br>ab</table></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 30 100" )html"
       u8R"html(style='border-spacing:5px'><tr><td rects="5 5 20 20">ab<tr>)html"
       u8R"html(<td rects="5 30 20 20">ab<tr><td rects="5 55 20 20">ab<tr>)html"
       u8R"html(<td rects="5 80 20 20">ab</table><table rects="110 0 40 100 | 220 0 40 100" )html"
       u8R"html(style='border-spacing:10px;border-collapse:collapse'><tr><td rects="110 0 40 60">)html"
       u8R"html(<div rects="110 0 20 60" style='float:left;width:20px'>ab<br>ab<br>ab</div>ab<tr>)html"
       u8R"html(<td rects="110 60 40 40 | 220 0 40 20"><div rects="110 60 20 40 | 220 0 20 20" )html"
       u8R"html(style='float:left;width:20px'>ab<br>ab<br>ab</div>ab<tr>)html"
       u8R"html(<td rects="220 20 40 80">ab<br>ab<br>ab<br>ab</table></div>)html"});
  }

  TEST_CASE(
    "ColumnLayout: forced breaks at row groups and captions",
    "[Layout][ColumnLayout][css-tables-3:fragmentation][css-break-3:break-between][css-break-3:break-within]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="110 0 20 40" style=''><caption rects="110 20 20 20" )html"
       u8R"html(style='caption-side:bottom'>ab</caption><tr rects="110 0 20 20" )html"
       u8R"html(style='break-before:column'><td rects="110 0 20 20" style=''>ab</table>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40" style=''><caption rects="0 60 20 20" style=''>ab</caption>)html"
       u8R"html(<tr rects="0 80 20 20" style='break-after:column'>)html"
       u8R"html(<td rects="0 80 20 20" style=''>ab</table><p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="0 20 20 80 | 110 0 20 20" style=''><tbody rects="0 20 20 20">)html"
       u8R"html(<tr rects="0 20 20 20" style=''><td rects="0 20 20 20" style=''>ab<tbody rects="110 )html"
       u8R"html(0 20 20" style="break-before:column"><tr rects="110 0 20 20" style=''>)html"
       u8R"html(<td rects="110 0 20 20" style=''>ab</table><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="0 20 20 80 | 110 0 20 20" style=''>)html"
       u8R"html(<tbody rects="0 20 20 20" style="break-after:column">)html"
       u8R"html(<tr rects="0 20 20 20" style=''><td rects="0 20 20 20" style=''>ab<tbody rects="110 )html"
       u8R"html(0 20 20"><tr rects="110 0 20 20" style=''><td rects="110 0 20 20" )html"
       u8R"html(style=''>ab</table><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="110 0 20 100" style=''><tbody rects="110 0 20 60" )html"
       u8R"html(style="break-after:avoid"><tr rects="110 0 20 60" style=''>)html"
       u8R"html(<td rects="110 0 20 60" style=''>ab<br>ab<br>ab<tbody rects="110 60 20 40">)html"
       u8R"html(<tr rects="110 60 20 40" style='break-inside:avoid'>)html"
       u8R"html(<td rects="110 60 20 40" style=''>ab<br>ab</table><p rects="220 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 20 | 110 0 20 20" style=''>)html"
       u8R"html(<caption rects="0 60 20 20" style=''>ab</caption>)html"
       u8R"html(<tr rects="110 0 20 20" style='break-before:column'>)html"
       u8R"html(<td rects="110 0 20 20" style=''>ab</table><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 20 | 110 0 20 20" style=''>)html"
       u8R"html(<caption rects="110 0 20 20" style='caption-side:bottom'>ab</caption>)html"
       u8R"html(<tr rects="0 60 20 20" style='break-after:column'>)html"
       u8R"html(<td rects="0 60 20 20" style=''>ab</table><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="0 20 20 20 | 110 0 20 20" style=''>)html"
       u8R"html(<tbody rects="0 20 20 20" style="break-after:column">)html"
       u8R"html(<tr rects="0 20 20 20" style=''><td rects="0 20 20 20" style=''>ab<tbody rects="110 )html"
       u8R"html(0 20 20"><tr rects="110 0 20 20" style=''><td rects="110 0 20 20" )html"
       u8R"html(style=''>ab</table><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 120"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="0 20 20 100" style=''><tbody rects="0 20 20 60" )html"
       u8R"html(style="break-after:avoid"><tr rects="0 20 20 60" style=''>)html"
       u8R"html(<td rects="0 20 20 60" style=''>ab<br>ab<br>ab<tbody rects="0 80 20 40">)html"
       u8R"html(<tr rects="0 80 20 40" style='break-inside:avoid'>)html"
       u8R"html(<td rects="0 80 20 40" style=''>ab<br>ab</table><p rects="110 0 90 20">ab</p></div>)html"});
    // The table fills its column before the break, where Chrome ends it with its caption or row.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 20" style=''>)html"
       u8R"html(<caption rects="0 60 20 20" style=''>ab</caption>)html"
       u8R"html(<tr rects="110 0 20 20" style='break-before:column'>)html"
       u8R"html(<td rects="110 0 20 20" style=''>ab</table><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 20" style=''>)html"
       u8R"html(<caption rects="110 0 20 20" style='caption-side:bottom'>ab</caption>)html"
       u8R"html(<tr rects="0 60 20 20" style='break-after:column'>)html"
       u8R"html(<td rects="0 60 20 20" style=''>ab</table><p rects="110 20 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: captions, and a table's borders below its last row",
            "[Layout][ColumnLayout][css-tables-3:fragmentation]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40" style=''><caption rects="3 65 20 20" )html"
       u8R"html(style='position:relative;top:5px;left:3px'>ab</caption>)html"
       u8R"html(<tr rects="0 80 20 20" style=''><td rects="0 80 20 20" style=''>ab</table>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 40" style=''>)html"
       u8R"html(<caption rects="0 65 20 40 | 110 5 20 20" style='position:relative;)html"
       u8R"html(top:5px'>ab<br>ab<br>ab</caption><tr rects="110 20 20 20" style=''>)html"
       u8R"html(<td rects="110 20 20 20" style=''>ab</table><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="110 0 50 50" style='border:15px solid'>)html"
       u8R"html(<tr rects="125 15 20 20" style=''><td rects="125 15 20 20" style=''>ab</table>)html"
       u8R"html(<p rects="110 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 60" style=''>)html"
       u8R"html(<caption rects="0 60 20 40" style=''>ab<br>ab</caption>)html"
       u8R"html(<tr rects="110 0 20 60" style='break-inside:avoid'>)html"
       u8R"html(<td rects="110 0 20 60" style=''>ab<br>ab<br>ab</table>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 80" style=''>)html"
       u8R"html(<caption rects="0 60 20 40" style='break-inside:avoid'>ab<br>ab</caption>)html"
       u8R"html(<caption rects="110 0 20 20" style=''>ab</caption><tr rects="110 20 20 60" style=''>)html"
       u8R"html(<td rects="110 20 20 60" style=''>ab<br>ab<br>ab</table>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="110 0 20 100" style=''><caption rects="110 10 20 20" )html"
       u8R"html(style='margin:10px 0'>ab</caption><tr rects="110 40 20 60" style=''>)html"
       u8R"html(<td rects="110 40 20 60" style=''>ab<br>ab<br>ab</table>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 30 40 | 110 0 30 40" style='height:80px;width:30px;)html"
       u8R"html(border:5px solid'></table><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 30 40 | 110 0 30 25" style='border:5px solid'>)html"
       u8R"html(<tr rects="5 65 20 35 | 115 0 20 20" style=''><td rects="5 65 20 35 | 115 0 20 20" )html"
       u8R"html(style=''>ab<br>ab</table><p rects="110 25 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="110 0 50 50" style='border:15px solid'>)html"
       u8R"html(<tr rects="125 15 20 20" style=''><td rects="125 15 20 20" style=''>ab</table>)html"
       u8R"html(<p rects="110 50 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="110 0 20 40" style=''><caption rects="113 5 20 20" )html"
       u8R"html(style='position:relative;top:5px;left:3px'>ab</caption>)html"
       u8R"html(<tr rects="110 20 20 20" style=''><td rects="110 20 20 20" style=''>ab</table>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 20 | 110 0 20 60" style=''>)html"
       u8R"html(<caption rects="0 65 20 20 | 110 5 20 40" style='position:relative;)html"
       u8R"html(top:5px'>ab<br>ab<br>ab</caption><tr rects="110 40 20 20" style=''>)html"
       u8R"html(<td rects="110 40 20 20" style=''>ab</table><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 80" style=''>)html"
       u8R"html(<caption rects="0 60 20 40" style='break-inside:avoid'>ab<br>ab</caption>)html"
       u8R"html(<caption rects="110 0 20 20" style=''>ab</caption><tr rects="110 20 20 60" style=''>)html"
       u8R"html(<td rects="110 20 20 60" style=''>ab<br>ab<br>ab</table>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html"});
    // A break can come between a caption and the borders below it.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 80 80 20 | 110 0 80 80" style='border:30px solid'>)html"
       u8R"html(<caption rects="0 80 80 20">ab</caption><tr rects="140 30 20 20">)html"
       u8R"html(<td rects="140 30 20 20">ab</table><p rects="110 80 90 20">ab</p></div>)html"});
    // Those at the end stay with the last row, and take it with them if only they have no room.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="110 0 44 64" style='border:12px solid'>)html"
       u8R"html(<tr rects="122 12 20 20" style=''><td rects="122 12 20 20" style=''>ab<caption )html"
       u8R"html(rects="110 44 44 20" style='caption-side:bottom'>ab</caption></table>)html"
       u8R"html(<p rects="110 64 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: the margins of items at a column's end",
            "[Layout][ColumnLayout][css-flexbox-1:pagination][css-grid-2:pagination]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 100 | 220 0 90 10" class=g style='height:150px;)html"
       u8R"html(align-content:end'><p rects="110 80 90 20" style='margin:10px 0'>ab</p></div>)html"
       u8R"html(<p rects="220 10 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 100 | 220 0 90 10" class=k style='height:150px;)html"
       u8R"html(justify-content:center'><p rects="110 30 90 20" style='margin-top:10px'>ab</p></div>)html"
       u8R"html(<p rects="220 10 90 20">ab</p></div>)html"});
    // A flex line that only its items' bottom margins don't fit in ends with its column, where Chrome has it
    // go to the next; a grid's goes on there.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 30" class=g><p rects="0 60 90 40" )html"
       u8R"html(style='margin-bottom:10px'>ab<br>ab</p><p rects="110 10 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 30 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40" class=f><p rects="0 60 20 40" )html"
       u8R"html(style='margin-bottom:10px'>ab<br>ab</p></div><p rects="110 0 90 20">ab</p></div>)html"});
    // The margin above a flex item goes on in the next column.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 20 | 110 0 90 30" class=k><p rects="110 10 90 20" )html"
       u8R"html(style='margin-top:30px'>ab</p></div><p rects="110 30 90 20">ab</p></div>)html"});
    // An item that justification leaves no room for goes to the next column whole.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 100 | 220 0 90 10" class=k style='height:150px;)html"
       u8R"html(justify-content:flex-end'><p rects="220 0 90 20">ab</p></div>)html"
       u8R"html(<p rects="220 10 90 20">ab</p></div>)html"});
    // One that overflows its row upwards doesn't start above its column.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80 | 110 0 90 60" class=g style='grid-template-columns:1fr 1fr;)html"
       u8R"html(grid-auto-rows:50px;row-gap:5px;padding:10px 0;align-items:center'>)html"
       u8R"html(<div rects="0 50 45 10" style='height:10px;'></div>)html"
       u8R"html(<p rects="45 0 45 80" style='align-self:flex-end'>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 0 45 60" style='padding:10px 0'>ab<br>ab</p>)html"
       u8R"html(<p rects="155 0 45 100" style='break-inside:avoid'>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div></div>)html"});
  }

  TEST_CASE("ColumnLayout: items that can't break and are as high as their row",
            "[Layout][ColumnLayout][css-flexbox-1:pagination][css-grid-2:pagination][css-break-3:monolithic]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 60" class=g style='grid-template-columns:1fr 1fr'>)html"
       u8R"html(<p rects="110 0 45 60">ab<br>ab<br>ab</p><div rects="155 0 45 60" )html"
       u8R"html(style='overflow:scroll'>ab</div></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 60" class=f><p rects="110 0 20 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="130 0 20 60" style='contain:size;width:20px'>ab</div></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 60" class=g style='grid-template-columns:1fr 1fr'>)html"
       u8R"html(<p rects="110 0 45 60">ab<br>ab<br>ab</p><div rects="155 0 20 60" )html"
       u8R"html(style='contain:size;width:20px'>ab</div></div><p rects="110 60 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 60" class=g style='grid-template-columns:1fr 1fr'>)html"
       u8R"html(<p rects="110 0 45 60">ab<br>ab<br>ab</p><div rects="155 0 45 60" )html"
       u8R"html(style='overflow:scroll'>ab</div></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 60" class=f><p rects="110 0 20 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="130 0 20 60" style='contain:size;width:20px'>ab</div></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 60" class=g style='grid-template-columns:1fr 1fr'>)html"
       u8R"html(<p rects="110 0 45 60">ab<br>ab<br>ab</p><div rects="155 0 20 60" )html"
       u8R"html(style='contain:size;width:20px'>ab</div></div><p rects="110 60 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: a box with more content than its height, at the end of a column",
            "[Layout][ColumnLayout][css-break-3:break-between]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 55" style='height:55px;'></div>)html"
       u8R"html(<p rects="0 55 90 40 | 110 0 90 0" style='padding:5px 0;)html"
       u8R"html(height:30px'>ab<br>ab<br>ab<br>ab<br>ab</p><p rects="110 0 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 55" style='height:55px;'></div>)html"
       u8R"html(<div rects="0 55 90 45 | 110 0 90 5" style='padding:5px 0;height:40px'>)html"
       u8R"html(<p rects="0 60 90 40">ab<br>ab</p><p rects="110 0 90 60">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 5 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 0" )html"
       u8R"html(style='padding:5px 0;height:90px'><p rects="0 5 90 95 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 0 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 0" )html"
       u8R"html(style='padding:5px 0;height:90px'><div rects="0 5 90 95 | 110 0 90 95" )html"
       u8R"html(style='height:190px;'></div></div><p rects="110 0 90 40">ab<br>ab</p></div>)html"});
    // It goes to the next column with its bottom padding; Chrome breaks it.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 55" style='height:55px;'></div>)html"
       u8R"html(<p rects="110 0 90 50 | 220 0 90 0" style='padding:5px 0;)html"
       u8R"html(height:40px'>ab<br>ab<br>ab<br>ab<br>ab</p><p rects="110 50 90 40">ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: forced breaks in floats below each other, in balanced columns",
            "[Layout][ColumnLayout][css-multicol-1:cf]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 40"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 20 20 | 110 0 20 20" style='float:left;clear:left;width:20px'>)html"
       u8R"html(<p rects="0 20 20 20">ab</p><p rects="110 0 20 20" )html"
       u8R"html(style='break-before:column'>ab</p></div><div rects="110 20 20 20 | 220 0 20 20" )html"
       u8R"html(style='float:left;clear:left;width:20px'><p rects="110 20 20 20">ab</p>)html"
       u8R"html(<p rects="220 0 20 20" style='break-before:column'>ab</p></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: absolutely positioned boxes break by themselves",
            "[Layout][ColumnLayout][css-break-3:parallel-flows][css-position-3]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 60 20 40 | 130 0 20 40" style='position:absolute;left:20px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="130 20 20 80" style='position:absolute;left:20px;)html"
       u8R"html(top:60px'>ab<br>ab<br>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="130 20 20 40" style='position:absolute;left:20px;)html"
       u8R"html(bottom:0'>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 70 20 30 | 130 0 20 60" style='position:absolute;left:20px;)html"
       u8R"html(bottom:10px'>ab<br>ab<br>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 60 20 40 | 130 0 20 60" style='position:absolute;left:20px;top:0;)html"
       u8R"html(bottom:0'>ab</div><p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 80" style='position:relative;'>)html"
       u8R"html(<p rects="0 60 90 20">ab</p><div rects="20 80 20 20 | 130 0 20 60" )html"
       u8R"html(style='position:absolute;left:20px'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 80 90 20 | 110 0 90 80">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 60 10 40 | 130 0 10 60" style='position:absolute;left:20px;top:0;)html"
       u8R"html(width:10px;height:100%'></div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 60 20 40 | 130 0 20 40" style='position:absolute;left:20px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="130 20 20 80" style='position:absolute;left:20px;)html"
       u8R"html(top:60px'>ab<br>ab<br>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="130 20 20 40" style='position:absolute;left:20px;)html"
       u8R"html(bottom:0'>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 70 20 30 | 130 0 20 60" style='position:absolute;left:20px;)html"
       u8R"html(bottom:10px'>ab<br>ab<br>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 60 20 40 | 130 0 20 60" style='position:absolute;left:20px;top:0;)html"
       u8R"html(bottom:0'>ab</div><p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 80" style='position:relative;'>)html"
       u8R"html(<p rects="0 60 90 20">ab</p><div rects="20 80 20 20 | 130 0 20 60" )html"
       u8R"html(style='position:absolute;left:20px'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 80 90 20 | 110 0 90 80">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html"});
    // What holds them has an empty part in each column that only they go on in.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 20 | 110 0 90 0 | 220 0 90 0" style='position:relative;'>)html"
       u8R"html(<div rects="20 20 20 80 | 130 0 20 100 | 240 0 20 100" style='position:absolute;)html"
       u8R"html(left:20px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab)html"
       u8R"html(<br>ab<br>ab</div><p rects="0 20 90 20">ab</p></div><p rects="0 40 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 0 | 220 0 90 0" style='position:relative;'>)html"
       u8R"html(<div rects="130 60 20 40 | 240 0 20 20" style='position:absolute;left:20px;)html"
       u8R"html(top:100px'>ab<br>ab<br>ab</div><p rects="0 60 90 20">ab</p></div>)html"
       u8R"html(<p rects="0 80 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: what breaks in absolutely positioned boxes",
            "[Layout][ColumnLayout][css-break-3:parallel-flows][css-position-3]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 60 20 40 | 130 0 20 20" style='position:absolute;left:20px;top:0;)html"
       u8R"html(break-inside:avoid'>ab<br>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 70 20 30 | 130 0 20 50" style='position:absolute;left:20px;top:10px'>)html"
       u8R"html(<img rects="130 0 20 50" style='width:20px;height:50px;display:block'></div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 70 20 30 | 130 0 20 50" style='position:absolute;left:20px;top:10px'>)html"
       u8R"html(<p rects="20 70 20 20">ab</p><div rects="130 0 20 30" style='height:30px;)html"
       u8R"html(break-before:column'></div><p rects="130 30 20 20">ab</p></div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 70 26 30 | 130 0 26 73" style='position:absolute;left:20px;top:10px;)html"
       u8R"html(padding:10px 0;border:3px solid'>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 40 20 60" style='position:absolute;left:20px;)html"
       u8R"html(top:-20px'>ab<br>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 90 20 10 | 130 0 20 10" style='position:absolute;left:20px;top:30px;)html"
       u8R"html(height:20px'>ab<br>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 60 20 40 | 130 0 20 20" style='position:absolute;left:20px;top:0'>)html"
       u8R"html(<div rects="25 70 20 30 | 135 0 20 40" style='position:absolute;left:5px;)html"
       u8R"html(top:10px'>ab<br>ab<br>ab</div><p rects="20 60 20 40 | 130 0 20 )html"
       u8R"html(20">ab<br>ab<br>ab</p></div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 70 20 30 | 130 0 20 40" style='position:absolute;left:20px;top:0;)html"
       u8R"html(margin:10px 0'>ab<br>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 70 40 30 | 130 0 40 40" style='position:absolute;left:20px;top:10px;)html"
       u8R"html(display:flex'><p rects="20 70 20 30 | 130 0 20 40">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="40 70 20 30 | 150 0 20 40">ab</p></div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" style='position:relative'>)html"
       u8R"html(<img rects="20 70 20 50" style='position:absolute;left:20px;top:10px;width:20px;)html"
       u8R"html(height:50px'><p rects="0 60 90 40 | 110 0 90 20">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" style='position:relative'>)html"
       u8R"html(<table rects="20 70 20 30 | 130 0 20 60" style='position:absolute;left:20px;)html"
       u8R"html(top:10px'><tr><td rects="20 70 20 30 | 130 0 20 20">ab<br>ab<tr>)html"
       u8R"html(<td rects="130 20 20 40">ab<br>ab</table><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab</p></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" style='position:relative'>)html"
       u8R"html(<div rects="20 70 40 30 | 130 0 40 60" class=f style='position:absolute;left:20px;)html"
       u8R"html(top:10px'><p rects="20 70 20 30 | 130 0 20 60">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="40 70 20 30 | 150 0 20 60">ab</p></div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 20">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" style='position:relative'>)html"
       u8R"html(<div rects="20 60 40 20" style='position:absolute;left:20px;top:0;)html"
       u8R"html(writing-mode:vertical-rl'>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab</p></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" style='position:relative'>)html"
       u8R"html(<div rects="20 60 20 40 | 130 0 20 60" style='position:absolute;left:20px;top:0;)html"
       u8R"html(orphans:2;widows:2'>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 20">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" style='position:relative'>)html"
       u8R"html(<div rects="20 60 40 40 | 130 0 40 40" style='position:absolute;left:20px;top:0'>)html"
       u8R"html(<div rects="20 60 20 40 | 130 0 20 40" style='float:left'>ab<br>ab<br>ab<br>ab</div>a)html"
       u8R"html(b<br>ab</div><p rects="0 60 90 40 | 110 0 90 20">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html"});
    // An auto height leaves clipped content breaking too, unlike in Chrome.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 60 20 40 | 130 0 20 40" style='position:absolute;left:20px;top:0;)html"
       u8R"html(overflow:hidden'>ab<br>ab<br>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: absolutely positioned boxes above their container start in the column before it",
            "[Layout][ColumnLayout][css-break-3:parallel-flows][css-position-3]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="20 -20 20 60" style='position:absolute;left:20px;)html"
       u8R"html(top:-80px'>ab<br>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html"});
    // What holds them has an empty part there.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 0 | 110 0 90 20" style='position:relative;break-inside:avoid'>)html"
       u8R"html(<div rects="0 40 40 40 | 110 0 40 20" style='position:absolute;left:0px;bottom:0'>)html"
       u8R"html(<div rects="0 40 40 40 | 110 0 40 20" class=f><p rects="0 40 20 40 | 110 0 20 )html"
       u8R"html(20">ab<br>ab<br>ab</p><p rects="20 40 20 40 | 130 0 20 20">ab</p></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div><p rects="110 20 90 40">ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 100 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p><div rects="0 100 90 0 | 110 20 90 70" )html"
       u8R"html(style='position:relative;break-inside:avoid'><div rects="110 20 90 30" )html"
       u8R"html(style='height:30px;'></div><div rects="0 14 26 86 | 110 0 26 83" )html"
       u8R"html(style='position:absolute;left:0px;bottom:10px;border:3px solid'>)html"
       u8R"html(<p rects="3 17 20 80">ab<br>ab<br>ab<br>ab</p><p rects="113 0 20 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab</p></div><p rects="110 50 90 40">ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 0 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 )html"
       u8R"html(100">ab<br>ab<br>ab<br>ab<br>ab</p><div rects="0 100 90 0 | 110 0 90 80" )html"
       u8R"html(style='position:relative;height:80px'><div rects="40 90 20 10 | 150 0 20 80" )html"
       u8R"html(style='position:absolute;left:40px;bottom:0'><div rects="40 90 20 10 | 150 0 20 40" )html"
       u8R"html(style='height:50px;'></div><p rects="150 40 20 40">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 0 90 40">ab<br>ab</p></div><p rects="110 80 90 20 | 220 0 90 )html"
       u8R"html(20">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 )html"
       u8R"html(100">ab<br>ab<br>ab<br>ab<br>ab</p><div rects="0 100 90 0 | 110 0 90 60" )html"
       u8R"html(style='position:relative'><div rects="20 60 20 40" style='position:absolute;)html"
       u8R"html(left:20px;bottom:100%'>ab<br>ab</div><p rects="110 0 90 60">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: absolutely positioned boxes in items, cells, inline boxes and grid areas",
            "[Layout][ColumnLayout][css-break-3:parallel-flows][css-position-3]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 70" style='position:relative;'>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 10" style='height:50px'>)html"
       u8R"html(<div rects="20 60 20 40 | 130 0 20 20" style='position:absolute;)html"
       u8R"html(left:20px'>ab<br>ab<br>ab</div></div><p rects="110 10 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 70 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 30" style='position:relative;height:70px'>)html"
       u8R"html(<div rects="20 60 20 40" style='position:absolute;left:20px;top:0'>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 90 40">ab<br>ab</p></div><p rects="110 30 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 20"><span rects="0 65 20 10 | 0 85 20 10 | 110 5 20 )html"
       u8R"html(10" style='position:relative'>ab<br>ab<br>ab<b rects="20 65 20 35 | 130 0 20 40" )html"
       u8R"html(style='position:absolute;left:20px;top:0'>ab<br>ab<br>ab</b></span></p>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" class=f><p rects="0 60 20 40 | 110 0 20 20" )html"
       u8R"html(style='position:relative'>ab<br>ab<br>ab<b rects="5 60 20 40 | 115 0 20 40" )html"
       u8R"html(style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab<br>ab</b></p>)html"
       u8R"html(<p rects="20 60 20 40 | 130 0 20 20">ab</p></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 20"><tr rects="0 60 20 40 | 110 0 20 20">)html"
       u8R"html(<td rects="0 60 20 40 | 110 0 20 20" style='position:relative'>)html"
       u8R"html(<div rects="5 70 20 30 | 115 0 20 40" style='position:absolute;left:5px;)html"
       u8R"html(top:10px'>ab<br>ab<br>ab</div>ab<br>ab<br>ab</table><p rects="110 20 90 20">ab</p>)html"
       u8R"html(</div>)html"});
    // They're placed where their grid area is once columns break it.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 50" class=g style='position:relative;)html"
       u8R"html(grid-template-rows:30px 60px;grid-template-columns:1fr'>)html"
       u8R"html(<div rects="20 90 20 10 | 130 0 20 80" style='position:absolute;grid-row:2/3;top:0;)html"
       u8R"html(left:20px'>ab<br>ab<br>ab<br>ab</div><p rects="0 60 90 30">ab</p></div>)html"
       u8R"html(<p rects="110 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 50" class=g style='position:relative;)html"
       u8R"html(grid-template-rows:30px 60px;grid-template-columns:1fr'>)html"
       u8R"html(<div rects="130 10 20 40" style='position:absolute;grid-row:2/3;align-self:end;)html"
       u8R"html(left:20px'>ab<br>ab</div><p rects="0 60 90 30">ab</p></div>)html"
       u8R"html(<p rects="110 50 90 20">ab</p></div>)html"});
  }

  TEST_CASE(
    "ColumnLayout: absolutely positioned boxes with their containing block around the columns don't break",
    "[Layout][ColumnLayout][css-break-3:parallel-flows][css-position-3]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100" style='position:relative'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><div rects="20 0 20 80" )html"
       u8R"html(style='position:absolute;left:20px;top:0'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100" style='position:relative'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><div rects="20 60 20 80" )html"
       u8R"html(style='position:absolute;left:20px'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100" style='position:relative'>)html"
       u8R"html(<p rects="0 0 90 100 | 110 0 90 40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="20 40 20 80" style='position:absolute;)html"
       u8R"html(left:20px'>ab<br>ab<br>ab<br>ab</div><p rects="110 40 90 60 | 220 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100" style='position:relative'>)html"
       u8R"html(<p rects="0 0 90 100 | 110 0 90 40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 40 20 40" style='position:absolute;'>ab<br>ab</div>)html"
       u8R"html(<p rects="110 40 90 60 | 220 0 90 40">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100" style='position:relative'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><div rects="180 60 20 40" )html"
       u8R"html(style='position:absolute;right:0;bottom:0'>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="20 0 20 80" style='position:absolute;left:20px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="20 60 20 80" style='position:absolute;)html"
       u8R"html(left:20px'>ab<br>ab<br>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 100 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p><div rects="20 40 20 80" )html"
       u8R"html(style='position:absolute;left:20px'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="110 40 90 60 | 220 0 90 40">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 100 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p><div rects="110 40 20 40" )html"
       u8R"html(style='position:absolute;'>ab<br>ab</div><p rects="110 40 90 60 | 220 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="780 560 20 40" style='position:absolute;right:0;bottom:0'>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 100 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p><div rects="110 40 90 20" class=f>)html"
       u8R"html(<p rects="110 40 20 20">ab</p><div rects="110 40 20 40" style='position:absolute;)html"
       u8R"html('>ab<br>ab</div></div><p rects="110 60 90 40 | 220 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 100 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p><p rects="110 40 90 20">ab<b )html"
       u8R"html(rects="130 40 20 40" style='position:absolute'>ab<br>ab</b></p>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 0" style='opacity:.5'><div rects="5 5 20 60" )html"
       u8R"html(style='position:absolute;position:fixed;left:5px;top:5px'>ab<br>ab<br>ab</div></div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p><div rects="0 80 200 20" )html"
       u8R"html(style='column-span:all'><div rects="0 80 20 40" style='position:absolute;)html"
       u8R"html('>ab<br>ab</div>ab</div><p rects="0 100 90 20 | 110 100 90 20 | 220 100 90 20 | 330 )html"
       u8R"html(100 90 20 | 440 100 90 20">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p><div rects="0 80 200 20" )html"
       u8R"html(style='column-span:all;position:relative'><div rects="5 85 20 40" )html"
       u8R"html(style='position:absolute;top:5px;left:5px'>ab<br>ab</div>ab</div>)html"
       u8R"html(<p rects="0 100 90 20 | 110 100 90 20 | 220 100 90 20 | 330 100 90 20 | 440 100 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 140"><p rects="0 0 90 )html"
       u8R"html(140">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p><div rects="110 0 90 20">)html"
       u8R"html(<p rects="110 0 90 20">ab</p><div rects="110 20 20 40" style='position:absolute;)html"
       u8R"html('>ab<br>ab</div></div><p rects="110 20 90 100">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"});
    // Their static position is in the next column if that comes at the end of one.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100" style='position:relative'>)html"
       u8R"html(<p rects="0 0 90 100">ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 100 20 60" style='position:absolute;'>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="110 0 90 100">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: absolutely positioned boxes and column spanners",
            "[Layout][ColumnLayout][css-break-3:parallel-flows][css-position-3][css-multicol-1:column-span]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 110"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 200 10" style='column-span:all;height:10px'></div>)html"
       u8R"html(<p rects="0 30 90 60">ab<br>ab<br>ab</p><div rects="0 90 90 20 | 110 30 90 40" )html"
       u8R"html(style='position:relative'><div rects="20 90 20 20 | 130 30 20 60" )html"
       u8R"html(style='position:absolute;left:20px;top:0'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 90 90 20 | 110 30 90 40">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 70 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 200 10" style='column-span:all;height:10px'></div>)html"
       u8R"html(<p rects="0 30 90 60">ab<br>ab<br>ab</p><div rects="110 30 90 60 | 220 30 90 0" )html"
       u8R"html(style='position:relative'><div rects="130 30 20 70 | 240 30 20 20" )html"
       u8R"html(style='position:absolute;left:20px;top:0'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="110 30 90 60">ab<br>ab<br>ab</p></div><p rects="220 30 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab</p><div rects="0 60 200 10" style='column-span:all;)html"
       u8R"html(height:10px'></div><div rects="110 60 90 0 | 0 70 90 30 | 110 70 90 30 | 220 70 90 )html"
       u8R"html(20" style='position:relative'><div rects="130 0 20 40" style='position:absolute;)html"
       u8R"html(left:20px;bottom:100%'>ab<br>ab</div><p rects="0 70 90 30 | 110 70 90 30 | 220 70 90 )html"
       u8R"html(20">ab<br>ab<br>ab</p></div><p rects="330 70 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: absolutely positioned boxes of all kinds in columns",
            "[Layout][ColumnLayout][css-break-3:parallel-flows][css-position-3]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 80 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab</p><div rects="110 20 90 20" style='position:relative;)html"
       u8R"html('><div rects="150 30 20 50" style='position:absolute;left:40px;top:10px;)html"
       u8R"html(height:50px'>ab</div><p rects="110 20 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 75"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 15 | 110 0 90 35" style='position:relative;'>)html"
       u8R"html(<div rects="0 60 90 15 | 110 0 90 15" style='height:30px;'></div>)html"
       u8R"html(<div rects="0 -20 20 95 | 110 0 20 40" style='position:absolute;left:0px;)html"
       u8R"html(bottom:10px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div><p rects="110 15 90 20">ab</p>)html"
       u8R"html(</div><p rects="110 35 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 120"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 40 | 110 0 90 80" style='position:relative;'>)html"
       u8R"html(<div rects="40 90 20 30 | 150 0 20 60" style='position:absolute;left:40px;top:0;)html"
       u8R"html(margin:10px 0'><div rects="40 90 20 30 | 150 0 20 20" style='height:50px;'></div>)html"
       u8R"html(<p rects="150 20 20 40">ab<br>ab</p></div><p rects="0 80 90 40 | 110 0 90 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 80 90 40">ab<br>ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 120"><p rects="0 0 90 )html"
       u8R"html(100">ab<br>ab<br>ab<br>ab<br>ab</p><div rects="0 100 90 20 | 110 0 90 60" )html"
       u8R"html(style='position:relative;height:80px'><p rects="0 100 90 20">ab</p>)html"
       u8R"html(<div rects="20 100 20 20 | 130 0 20 60" style='position:absolute;left:20px;top:0;)html"
       u8R"html(bottom:0'>ab<br>ab</div><p rects="110 0 90 60">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 140"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 60 | 110 0 90 80" style='position:relative;'>)html"
       u8R"html(<p rects="0 80 90 20">ab</p><div rects="0 80 20 20" style='position:absolute;)html"
       u8R"html(left:0px;top:0'>ab</div><p rects="0 100 90 40 | 110 0 90 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 80 90 40">ab<br>ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" style='position:relative;height:80px'>)html"
       u8R"html(<p rects="0 60 90 20">ab</p><div rects="20 80 20 20 | 130 0 20 30" )html"
       u8R"html(style='position:absolute;left:20px;;height:50px'>ab<br>ab</div>)html"
       u8R"html(<p rects="0 80 90 20 | 110 0 90 100">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 90" style='position:relative;padding:10px 0'>)html"
       u8R"html(<p rects="0 70 90 20">ab</p><div rects="110 50 20 40" style='position:absolute;)html"
       u8R"html(left:0px;bottom:0'>ab<br>ab</div><p rects="110 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="220 0 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 )html"
       u8R"html(100">ab<br>ab<br>ab<br>ab<br>ab</p><div rects="110 0 90 100 | 220 0 90 20" )html"
       u8R"html(style='position:relative;'><div rects="110 0 20 80" style='position:absolute;)html"
       u8R"html(left:0px;top:0;break-inside:avoid'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="110 0 90 100 | 220 0 90 20">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 20 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 100 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p><div rects="110 20 90 80 | 220 0 90 20" )html"
       u8R"html(style='position:relative;'><div rects="150 20 20 80 | 260 0 20 20" )html"
       u8R"html(style='position:absolute;left:40px;top:0;bottom:0'>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="110 20 90 80 | 220 0 90 20">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 20 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" style='position:relative;height:80px'>)html"
       u8R"html(<div rects="0 60 90 30" style='height:30px;'></div>)html"
       u8R"html(<div rects="20 64 26 36 | 130 0 26 43" style='position:absolute;left:20px;)html"
       u8R"html(bottom:10px;border:3px solid'>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="110 0 90 40">ab<br>ab</p></div><p rects="110 40 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80 | 110 0 90 0" style='position:relative;height:80px'>)html"
       u8R"html(<div rects="0 20 90 30" style='height:30px;'></div>)html"
       u8R"html(<div rects="0 80 20 20 | 110 0 20 30" style='position:absolute;left:0px;top:60px;)html"
       u8R"html(height:50px'>ab<br>ab<br>ab<br>ab<br>ab</div><p rects="0 50 90 50 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab</p></div><p rects="110 0 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80 | 110 0 90 50" style='position:relative;padding:10px 0'>)html"
       u8R"html(<div rects="0 30 90 30" style='height:30px;'></div>)html"
       u8R"html(<div rects="20 20 26 80 | 130 0 26 50" style='position:absolute;left:20px;top:0;)html"
       u8R"html(bottom:0;border:3px solid'><p rects="23 23 20 77 | 133 0 20 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab</p><p rects="133 20 20 40">ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 50 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 100 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p><div rects="110 20 90 50" )html"
       u8R"html(style='position:relative;'><div rects="110 20 90 30" style='height:30px;'></div>)html"
       u8R"html(<div rects="150 20 26 50" style='position:absolute;left:40px;top:0;bottom:0;)html"
       u8R"html(border:3px solid'>ab<br>ab</div><p rects="110 50 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 70 90 30 | 220 0 90 20">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 20 | 110 0 90 100" style='position:relative;'>)html"
       u8R"html(<div rects="0 80 20 20 | 110 0 20 40" style='position:absolute;left:0px;)html"
       u8R"html('>ab<br>ab<br>ab</div><p rects="0 80 90 20 | 110 0 90 )html"
       u8R"html(100">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="220 0 90 40">ab<br>ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 20 | 110 0 90 50" style='position:relative;'>)html"
       u8R"html(<div rects="0 80 90 20 | 110 0 90 10" style='height:30px;'></div>)html"
       u8R"html(<div rects="40 80 20 20 | 150 0 20 50" style='position:absolute;left:40px;top:0;)html"
       u8R"html(bottom:0'><p rects="40 80 20 20 | 150 0 20 20">ab<br>ab</p>)html"
       u8R"html(<p rects="150 20 20 20">ab</p></div><p rects="110 10 90 40">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 50 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 100 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p><div rects="110 20 90 80 | 220 0 90 80" )html"
       u8R"html(style='position:relative;'><p rects="110 20 90 20">ab</p>)html"
       u8R"html(<div rects="150 40 20 60 | 260 0 20 40" style='position:absolute;left:40px;;)html"
       u8R"html(break-inside:avoid'><div rects="150 40 20 50" style='height:50px;'></div>)html"
       u8R"html(<p rects="260 0 20 40">ab<br>ab</p></div><p rects="110 40 90 60 | 220 0 90 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 80 90 20 | 330 0 90 20">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80 | 110 0 90 60" style='position:relative;'>)html"
       u8R"html(<div rects="40 70 20 30 | 150 0 20 60" style='position:absolute;left:40px;bottom:0'>)html"
       u8R"html(<div rects="40 70 20 30 | 150 0 20 20" style='height:50px;'></div>)html"
       u8R"html(<p rects="150 20 20 40">ab<br>ab</p></div><p rects="0 20 90 80 | 110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 30" style='position:relative;padding:10px 0'>)html"
       u8R"html(<p rects="0 70 90 20">ab</p><div rects="130 0 20 90" style='position:absolute;)html"
       u8R"html(left:20px;;margin:10px 0'><div rects="130 0 20 50" style='height:50px;'></div>)html"
       u8R"html(<p rects="130 50 20 40">ab<br>ab</p></div><p rects="110 0 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 30 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 )html"
       u8R"html(100">ab<br>ab<br>ab<br>ab<br>ab</p><div rects="110 0 90 80" style='position:relative;)html"
       u8R"html(padding:10px 0'><p rects="110 10 90 20">ab</p><div rects="130 10 20 20" )html"
       u8R"html(style='position:absolute;left:20px;bottom:50px'>ab</div>)html"
       u8R"html(<p rects="110 30 90 40">ab<br>ab</p></div><p rects="110 80 90 20 | 220 0 90 )html"
       u8R"html(20">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 100 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p><div rects="110 20 90 80 | 220 0 90 0" )html"
       u8R"html(style='position:relative;height:80px'><div rects="110 20 90 30" style='height:30px;)html"
       u8R"html('></div><div rects="110 20 20 80 | 220 0 20 0" style='position:absolute;left:0px;)html"
       u8R"html(top:0;bottom:0'><div rects="110 20 20 50" style='height:50px;'></div>)html"
       u8R"html(<p rects="110 70 20 30 | 220 0 20 20">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 50 90 50 | 220 0 90 100">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="220 0 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 )html"
       u8R"html(100">ab<br>ab<br>ab<br>ab<br>ab</p><div rects="110 0 90 100 | 220 0 90 80" )html"
       u8R"html(style='position:relative;break-inside:avoid'><div rects="110 0 90 30" )html"
       u8R"html(style='height:30px;'></div><div rects="110 0 26 66" style='position:absolute;)html"
       u8R"html(left:0px;top:0;border:3px solid'>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="110 30 90 70 | 220 0 90 80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="220 80 90 20 | 330 0 90 20">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40" style='position:relative;'><p rects="0 60 90 20">ab</p>)html"
       u8R"html(<div rects="20 80 20 20" style='position:absolute;left:20px;'>ab</div>)html"
       u8R"html(<p rects="0 80 90 20">ab</p></div><p rects="110 0 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 50" style='position:relative;padding:10px 0'>)html"
       u8R"html(<div rects="0 50 90 30" style='height:30px;'></div>)html"
       u8R"html(<div rects="40 40 40 60 | 150 0 40 50" style='position:absolute;left:40px;top:0;)html"
       u8R"html(bottom:0;break-inside:avoid'><div rects="40 40 40 60" class=f>)html"
       u8R"html(<p rects="40 40 20 60">ab<br>ab<br>ab</p><p rects="60 40 20 60">ab</p></div></div>)html"
       u8R"html(<p rects="0 80 90 20 | 110 0 90 40">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 50 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 20 | 110 0 90 60" style='position:relative;height:80px'>)html"
       u8R"html(<p rects="0 80 90 20">ab</p><div rects="130 0 20 80" style='position:absolute;)html"
       u8R"html(left:20px;'>ab<br>ab<br>ab<br>ab</div><p rects="110 0 90 )html"
       u8R"html(100">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 40">ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: absolutely positioned boxes stay at their place whatever they start with",
            "[Layout][ColumnLayout][css-break-3:parallel-flows][css-position-3]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" style='position:relative'>)html"
       u8R"html(<div rects="20 80 20 40 | 130 0 20 40" style='position:absolute;left:20px;top:20px;)html"
       u8R"html(padding-top:40px'>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" style='position:relative'>)html"
       u8R"html(<div rects="20 80 20 40 | 130 0 20 40" style='position:absolute;left:20px;top:20px;)html"
       u8R"html(border-top:40px solid'>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" style='position:relative'>)html"
       u8R"html(<div rects="20 60 20 40 | 130 0 20 40" style='position:absolute;left:20px;top:0;)html"
       u8R"html(padding-top:35px'>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" style='position:relative'>)html"
       u8R"html(<div rects="20 80 20 20 | 130 0 20 40" style='position:absolute;left:20px;top:20px;)html"
       u8R"html(padding-top:15px'>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" style='position:relative'>)html"
       u8R"html(<div rects="20 80 20 40 | 130 0 20 80" style='position:absolute;left:20px;top:20px;)html"
       u8R"html(padding:40px 0;break-inside:avoid'>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" style='position:relative'>)html"
       u8R"html(<div rects="20 60 20 40 | 130 0 20 40" style='position:absolute;left:20px;bottom:0;)html"
       u8R"html(padding-top:40px'>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" style='position:relative'>)html"
       u8R"html(<div rects="20 80 20 140 | 130 0 20 40" style='position:absolute;left:20px;top:20px;)html"
       u8R"html(padding-top:140px'>ab<br>ab</div><p rects="0 60 90 40 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab</p></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: content after absolutely positioned boxes, and their limited heights",
            "[Layout][ColumnLayout][css-break-3:parallel-flows][css-position-3]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" style='position:relative'>)html"
       u8R"html(<div rects="20 60 20 40 | 130 0 20 40" style='position:absolute;left:20px;top:0;)html"
       u8R"html(height:30px;min-height:min-content'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 20">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" style='position:relative'>)html"
       u8R"html(<div rects="20 60 20 40 | 130 0 20 40" style='position:absolute;left:20px;top:0;)html"
       u8R"html(height:120px;max-height:max-content'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 20">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" style='position:relative'>)html"
       u8R"html(<div rects="20 60 20 40 | 130 0 20 60" style='position:absolute;left:20px;top:0;)html"
       u8R"html(bottom:0;min-height:min-content'>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 20">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 100" class=f>)html"
       u8R"html(<div rects="0 60 20 40 | 110 0 20 100"><div rects="0 60 20 40 | 110 0 20 20" )html"
       u8R"html(style='position:relative'><div rects="20 60 20 40 | 130 0 20 40" )html"
       u8R"html(style='position:absolute;left:20px;top:0'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 20 40 | 110 0 20 20">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<div rects="110 20 20 80" style='position:relative'>)html"
       u8R"html(<div rects="130 20 20 80" style='position:absolute;left:20px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab</div><p rects="110 20 20 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div></div><p rects="20 60 20 40 | 130 0 20 100">ab</p></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 40 60 | 110 0 40 40" style='position:relative;float:left;)html"
       u8R"html(width:40px'><div rects="20 40 20 60 | 130 0 20 40" style='position:absolute;)html"
       u8R"html(left:20px;top:0'>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 40 40 60 | 110 0 40 40">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 40 90 60 | 110 0 90 20">ab<br>ab<br>ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 20 | 110 0 20 50"><caption rects="0 60 20 20">ab</caption>)html"
       u8R"html(<tr rects="110 0 20 50"><td rects="110 0 20 50">)html"
       u8R"html(<img rects="110 0 20 50" style='width:20px;height:50px;display:block'></table>)html"
       u8R"html(<p rects="110 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<table rects="0 40 20 40 | 110 0 20 60"><caption rects="0 40 20 )html"
       u8R"html(40">ab<br>ab</caption><tr rects="110 0 20 60" style='break-inside:avoid'>)html"
       u8R"html(<td rects="110 0 20 60">ab<br>ab<br>ab</table><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 40" style='position:relative'>)html"
       u8R"html(<div rects="20 60 20 20 | 130 0 20 60" style='position:absolute;left:20px;top:0;)html"
       u8R"html(height:30px;min-height:min-content'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 90 20 | 110 0 90 40">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 40" style='position:relative'>)html"
       u8R"html(<div rects="20 60 20 20 | 130 0 20 60" style='position:absolute;left:20px;top:0;)html"
       u8R"html(height:120px;max-height:max-content'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 90 20 | 110 0 90 40">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 40" style='position:relative'>)html"
       u8R"html(<div rects="20 60 20 20 | 130 0 20 80" style='position:absolute;left:20px;top:0;)html"
       u8R"html(bottom:0;min-height:min-content'>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 60 90 20 | 110 0 90 40">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 40 40 | 110 0 40 60" style='position:relative;float:left;)html"
       u8R"html(width:40px'><div rects="20 40 20 40 | 130 0 20 60" style='position:absolute;)html"
       u8R"html(left:20px;top:0'>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 40 40 40 | 110 0 40 60">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 40 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"});
    // With columns of their own.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 0" style='position:relative'>)html"
       u8R"html(<div rects="20 40 50 60 | 130 0 50 60" style='position:absolute;left:20px;top:0;)html"
       u8R"html(columns:2;width:50px;column-gap:10px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br)html"
       u8R"html(>ab<br>ab<br>ab<br>ab</div><p rects="0 40 90 60">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html"});
    // What holds them has an empty part in each column that only they go on in.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 120"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 60 | 110 0 90 80" class=f><div rects="0 60 20 60 | 110 0 20 80">)html"
       u8R"html(<div rects="0 60 20 60 | 110 0 20 0" style='position:relative'>)html"
       u8R"html(<div rects="20 60 20 60 | 130 0 20 20" style='position:absolute;left:20px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab</div><p rects="0 60 20 60">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<div rects="110 0 20 80" style='position:relative'>)html"
       u8R"html(<div rects="130 0 20 80" style='position:absolute;left:20px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab</div><p rects="110 0 20 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div></div><p rects="20 60 20 60 | 130 0 20 80">ab</p></div>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: a table row that doesn't fit below a caption",
            "[Layout][ColumnLayout][css-tables-3:fragmentation]")
  {
    // The caption stays. The table fills its column, where Chrome ends it with that.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 20 40 | 110 0 20 50"><caption rects="0 60 20 20">ab</caption>)html"
       u8R"html(<tr rects="110 0 20 50"><td rects="110 0 20 50">)html"
       u8R"html(<img rects="110 0 20 50" style='width:20px;height:50px;display:block'></table>)html"
       u8R"html(<p rects="110 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<table rects="0 40 20 60 | 110 0 20 60"><caption rects="0 40 20 )html"
       u8R"html(40">ab<br>ab</caption><tr rects="110 0 20 60" style='break-inside:avoid'>)html"
       u8R"html(<td rects="110 0 20 60">ab<br>ab<br>ab</table><p rects="110 60 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: floats after a line break, with inline blocks in them",
            "[Layout][ColumnLayout][css-break-3:parallel-flows]")
  {
    CheckColumnRects(
      u8R"html(.multicol { width: 300px; columns: 100px auto; max-height: 160px;)html"
      u8R"html( border: 3px solid pink; } .container { display: flex;)html"
      u8R"html( } .weird-flex-item { border: 4px solid teal; outline: 4px solid blue;)html"
      u8R"html( } .tallFloat { float: left; border: 3px solid black; height: 500px; width: 100px;)html"
      u8R"html( background: yellow; } .float { float: left; background: cyan; width: 100px;)html"
      u8R"html( } .inside-float { height: 30px; width: 30px; background: purple;)html"
      u8R"html( display: inline-block; })html",
      {u8R"html(<div class="multicol" rects="0 0 306 166"><div class="container" rects="3 3 145 160 )html"
       u8R"html(| 158 3 145 160 | 313 3 145 160 | 468 3 145 66">)html"
       u8R"html(<div class="weird-flex-item" rects="3 3 114 160 | 158 3 114 160 | 313 3 114 160 | )html"
       u8R"html(468 3 114 66"><div class="tallFloat" rects="7 7 106 156 | 162 3 106 160 | 317 3 106 )html"
       u8R"html(160 | 472 3 106 30"></div><br><div class="float" rects="472 33 100 32">)html"
       u8R"html(<div class="inside-float" rects="472 33 30 30"></div></div></div></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c{width:300px;columns:100px auto;max-height:160px}.f{display:flex})html",
      {u8R"html(<div rects="0 0 300 160" class=c><div rects="0 0 145 10 | 155 0 145 0 | 310 0 145 0 )html"
       u8R"html(| 465 0 145 0"><div rects="0 0 100 160 | 155 0 100 160 | 310 0 100 160 | 465 0 100 )html"
       u8R"html(20" style='float:left;width:100px;height:500px'></div><br>)html"
       u8R"html(<div rects="465 20 100 32" style='float:left;width:100px;'>)html"
       u8R"html(<div style='height:30px;width:30px;display:inline-block'></div></div></div></div>)html",
       u8R"html(<div rects="0 0 300 160" class=c><div style='display:grid'>)html"
       u8R"html(<div rects="0 0 145 160 | 155 0 145 160 | 310 0 145 160 | 465 0 145 52">)html"
       u8R"html(<div rects="0 0 100 160 | 155 0 100 160 | 310 0 100 160 | 465 0 100 20" )html"
       u8R"html(style='float:left;width:100px;height:500px'></div><br>)html"
       u8R"html(<div rects="465 20 100 32" style='float:left;width:100px;'>)html"
       u8R"html(<div style='height:30px;width:30px;display:inline-block'></div></div></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div rects="0 0 300 116" class=c><div rects="0 0 145 116 | 155 0 145 116" class=f>)html"
       u8R"html(<div rects="0 0 100 116 | 155 0 100 116"><div rects="0 0 100 116 | 155 0 100 84" )html"
       u8R"html(style='float:left;width:100px;height:200px'></div><br>)html"
       u8R"html(<div rects="155 84 100 32" style='float:left;width:100px;'>)html"
       u8R"html(<div style='height:30px;width:30px;display:inline-block'></div></div></div></div>)html"
       u8R"html(</div>)html"});
    CheckColumnRects(
      u8R"html(.c{width:300px;columns:100px auto;height:160px;column-fill:auto}.f{display:flex})html",
      {u8R"html(<div rects="0 0 300 160" class=c><div rects="0 0 145 160 | 155 0 145 160 | 310 0 145 )html"
       u8R"html(160 | 465 0 145 52" class=f><div rects="0 0 100 160 | 155 0 100 160 | 310 0 100 160 )html"
       u8R"html(| 465 0 100 52"><div rects="0 0 100 160 | 155 0 100 160 | 310 0 100 160 | 465 0 100 )html"
       u8R"html(20" style='float:left;width:100px;height:500px'></div><br>)html"
       u8R"html(<div rects="465 20 100 32" style='float:left;width:100px;'>)html"
       u8R"html(<div style='height:30px;width:30px;display:inline-block'></div></div></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div rects="0 0 300 160" class=c><div rects="0 0 145 10 | 155 0 145 0 | 310 0 145 0 )html"
       u8R"html(| 465 0 145 0"><div rects="0 0 100 160 | 155 0 100 160 | 310 0 100 160 | 465 0 100 )html"
       u8R"html(20" style='float:left;width:100px;height:500px'></div><br>)html"
       u8R"html(<div rects="465 20 100 32" style='float:left;width:100px;'>)html"
       u8R"html(<div style='height:30px;width:30px;display:inline-block'></div></div></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c{width:300px;columns:100px auto;height:60px;column-fill:auto})html",
      {u8R"html(<div rects="0 0 300 60" class=c><div rects="0 0 145 10 | 155 0 145 0 | 310 0 145 0">)html"
       u8R"html(<br><div rects="0 10 90 12" style='float:left;clear:left'>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span></div>)html"
       u8R"html(<div rects="0 22 90 12" style='float:left;clear:left'>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span></div>)html"
       u8R"html(<div rects="0 34 90 12" style='float:left;clear:left'>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span></div>)html"
       u8R"html(<div rects="0 46 90 12" style='float:left;clear:left'>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span></div>)html"
       u8R"html(<div rects="155 0 90 12" style='float:left;clear:left'>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span></div>)html"
       u8R"html(<div rects="155 12 90 12" style='float:left;clear:left'>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span></div>)html"
       u8R"html(<div rects="155 24 90 12" style='float:left;clear:left'>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span></div>)html"
       u8R"html(<div rects="155 36 90 12" style='float:left;clear:left'>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span></div>)html"
       u8R"html(<div rects="155 48 90 12" style='float:left;clear:left'>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span></div>)html"
       u8R"html(<div rects="310 0 90 12" style='float:left;clear:left'>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span></div>)html"
       u8R"html(<div rects="310 12 90 12" style='float:left;clear:left'>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span></div>)html"
       u8R"html(<div rects="310 24 90 12" style='float:left;clear:left'>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span>)html"
       u8R"html(<span style='display:inline-block;width:10px;height:10px'></span></div></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: nested columns go on in another row in the next outer column",
            "[Layout][ColumnLayout][css-multicol-1:pagination-and-overflow-outside-multicol]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 60 40 40 | 50 60 40 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 60 40 40 | 50 60 40 40 | 110 0 40 40 | 160 0 40 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 100 | 220 0 90 60" style='columns:2;)html"
       u8R"html(column-gap:10px;'><p rects="0 60 40 40 | 50 60 40 40 | 110 0 40 100 | 160 0 40 100 | )html"
       u8R"html(220 0 40 60 | 270 0 40 60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<b)html"
       u8R"html(r>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 40" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 40 40 60 | 50 40 40 20">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="50 60 40 40 | 110 0 40 40 | 160 0 40 20">ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 )html"
       u8R"html(100">ab<br>ab<br>ab<br>ab<br>ab</p><div rects="110 0 90 60" style='columns:2;)html"
       u8R"html(column-gap:10px;'><p rects="110 0 40 60 | 160 0 40 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 90" style='columns:2;column-gap:10px;)html"
       u8R"html(padding:10px 0'><p rects="0 70 40 30 | 50 70 40 30 | 110 0 40 80 | 160 0 40 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 66" style='columns:2;column-gap:10px;padding:10px 0;)html"
       u8R"html(border:3px solid'><p rects="113 13 37 40 | 160 13 37 40">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 66 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 90" style='height:90px;'></div>)html"
       u8R"html(<div rects="110 0 90 40" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="110 0 40 40 | 160 0 40 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 90" style='height:90px;'></div>)html"
       u8R"html(<div rects="110 0 90 45" style='columns:2;column-gap:10px;border-top:5px solid'>)html"
       u8R"html(<p rects="110 5 40 40 | 160 5 40 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 45 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 50" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<div rects="110 0 40 50" style='height:50px;break-inside:avoid'></div>)html"
       u8R"html(<p rects="160 0 40 40">ab<br>ab</p></div><p rects="110 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 80" style='columns:2;column-gap:10px;)html"
       u8R"html(column-fill:auto'><p rects="0 60 40 40 | 50 60 40 40 | 110 0 40 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40" style='columns:2;column-gap:10px;column-fill:auto'>)html"
       u8R"html(<p rects="0 60 40 40">ab<br>ab</p></div><p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" style='columns:2;column-gap:10px;height:60px'>)html"
       u8R"html(<p rects="0 60 40 40 | 50 60 40 40 | 110 0 40 20 | 160 0 40 20 | 210 0 40 20 | 260 0 )html"
       u8R"html(40 20">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='columns:2;column-gap:10px;height:100px;)html"
       u8R"html(column-fill:auto'><p rects="0 60 40 40 | 50 60 40 40 | 110 0 40 60 | 160 0 40 60 | )html"
       u8R"html(210 0 40 40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='columns:2;column-gap:10px;)html"
       u8R"html(height:100px'><p rects="0 60 40 40 | 50 60 40 40 | 110 0 40 60 | 160 0 40 60 | 210 0 )html"
       u8R"html(40 40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 60 40 20">ab</p><p rects="50 60 40 20" )html"
       u8R"html(style='break-before:column'>ab</p><p rects="110 0 40 20" )html"
       u8R"html(style='break-before:column'>ab</p></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80 | 110 0 90 40" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 20 40 20">ab</p><p rects="50 20 40 20" )html"
       u8R"html(style='break-before:column'>ab</p><p rects="110 0 40 20" )html"
       u8R"html(style='break-before:column'>ab</p><p rects="110 20 40 20 | 160 0 40 )html"
       u8R"html(40">ab<br>ab<br>ab</p></div><p rects="110 40 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: spanners, floats, items and more columns in nested columns",
            "[Layout][ColumnLayout][css-multicol-1:pagination-and-overflow-outside-multicol]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 60" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 40 40 40 | 50 40 40 20">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 20" style='column-span:all'>ab</div>)html"
       u8R"html(<p rects="110 0 40 60 | 160 0 40 60">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 20 | 110 0 90 80" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 80 40 20">ab</p><div rects="110 0 90 40" )html"
       u8R"html(style='column-span:all'>ab<br>ab</div><p rects="110 40 40 40 | 160 40 40 )html"
       u8R"html(20">ab<br>ab<br>ab</p></div><p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<div rects="0 60 40 40 | 50 60 40 40 | 110 0 40 20 | 160 0 40 20" style='columns:2;)html"
       u8R"html(column-gap:10px;column-gap:4px'><p rects="0 60 18 40 | 22 60 18 40 | 50 60 18 40 | )html"
       u8R"html(72 60 18 40 | 110 0 18 20 | 132 0 18 20 | 160 0 18 20 | 182 0 18 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(</div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 60 40 40">ab<br>ab</p><div rects="50 60 40 40 | 110 0 40 60" )html"
       u8R"html(style='columns:2;column-gap:10px;column-gap:4px'>)html"
       u8R"html(<p rects="50 60 18 40 | 72 60 18 40 | 110 0 18 60 | 132 0 18 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="160 0 40 40">ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 80" style='columns:2;column-gap:10px;break-inside:avoid'>)html"
       u8R"html(<p rects="110 0 40 80 | 160 0 40 80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<div rects="0 60 10 40 | 50 60 10 40 | 110 0 10 20" style='float:left;)html"
       u8R"html(width:10px'>ab<br>ab<br>ab<br>ab<br>ab</div><p rects="0 60 40 40 | 50 60 40 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab</p></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 50 40 | 110 0 50 40" style='float:left;width:50px'>)html"
       u8R"html(<div rects="0 60 50 40 | 110 0 50 40" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 60 20 40 | 30 60 20 40 | 110 0 20 40 | 140 0 20 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div></div>)html"
       u8R"html(<p rects="0 60 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" class=f><div rects="0 60 50 40 | 110 0 50 40" )html"
       u8R"html(style='columns:2;column-gap:10px;width:50px'><p rects="0 60 20 40 | 30 60 20 40 | )html"
       u8R"html(110 0 20 40 | 140 0 20 40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="50 60 20 40 | 160 0 20 40">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 40" style='columns:2;column-gap:10px;)html"
       u8R"html('>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div><p rects="110 40 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 70" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<img rects="110 0 10 70" style='width:10px;height:70px;display:block'>)html"
       u8R"html(<p rects="160 0 40 40">ab<br>ab</p></div><p rects="110 70 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<div rects="0 20 40 80 | 50 20 40 60" class=f><p rects="0 20 20 80 | 50 20 20 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p><p rects="20 20 20 80 | 70 20 20 )html"
       u8R"html(60">ab<br>ab</p></div></div><p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 100" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 60 40 40 | 50 60 40 20">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 80" style='column-span:all'>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="110 80 40 20 | 160 80 40 20">ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 90" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<div rects="110 0 90 70" style='column-span:all;padding:5px 0'>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="110 70 40 20 | 160 70 40 20">ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 80" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 60 40 20">ab</p><div rects="110 0 90 60" style='column-span:all;)html"
       u8R"html(break-inside:avoid'>ab<br>ab<br>ab</div><p rects="110 60 40 20 | 160 60 40 )html"
       u8R"html(20">ab<br>ab</p></div><p rects="110 80 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 120"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 60 | 110 0 90 80" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 60 40 40 | 50 60 40 20">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 100 90 20 | 110 0 90 60" style='column-span:all'>ab<br>ab<br>ab<br>ab</)html"
       u8R"html(div><p rects="110 60 40 20 | 160 60 40 20">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 105"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 25 | 110 0 90 65" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<div rects="0 80 90 25 | 110 0 90 45" style='column-span:all;)html"
       u8R"html(padding:5px 0'>ab<br>ab<br>ab</div><p rects="110 45 40 20 | 160 45 40 )html"
       u8R"html(20">ab<br>ab</p></div><p rects="110 65 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 80" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 60 40 20">ab</p><div rects="110 0 90 60" style='column-span:all;)html"
       u8R"html(break-inside:avoid'>ab<br>ab<br>ab</div><p rects="110 60 40 20 | 160 60 40 )html"
       u8R"html(20">ab<br>ab</p></div><p rects="110 80 90 20">ab</p></div>)html"});
    // Lines that would leave too few in the next row have it all go there, where Chrome leaves them.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 60" style='columns:2;column-gap:10px;orphans:2;widows:2'>)html"
       u8R"html(<p rects="110 0 40 60 | 160 0 40 40">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html"});
    // What holds an absolutely positioned box has an empty part in each column that only that goes on in.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<div rects="0 60 40 40 | 50 60 40 40 | 100 60 40 0 | 150 60 40 0" )html"
       u8R"html(style='position:relative'><div rects="5 60 20 40 | 55 60 20 40 | 105 60 20 40 | 155 )html"
       u8R"html(60 20 20" style='position:absolute;top:0;left:5px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<b)html"
       u8R"html(r>ab</div><p rects="0 60 40 40 | 50 60 40 40">ab<br>ab<br>ab<br>ab</p></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 0" style='position:relative'>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 0" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 60 40 40 | 50 60 40 40">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="5 80 20 20 | 115 0 20 100" style='position:absolute;left:5px;)html"
       u8R"html(top:20px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html"});
  }

  TEST_CASE(
    "ColumnLayout: balanced columns around nested ones",
    "[Layout][ColumnLayout][css-multicol-1:pagination-and-overflow-outside-multicol][css-multicol-1:cf]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="110 0 40 40 | 160 0 40 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 60" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 60 40 20 | 50 60 40 20 | 110 0 40 60 | 160 0 40 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 140"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 80 | 110 0 90 120" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 60 40 80 | 50 60 40 80 | 110 0 40 120 | 160 0 40 )html"
       u8R"html(120">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab)html"
       u8R"html(<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 120 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 40 | 110 0 90 60" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 40 40 40 | 50 40 40 40">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 0 40 60 | 160 0 40 40">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 )html"
       u8R"html(100">ab<br>ab<br>ab<br>ab<br>ab</p><div rects="110 0 90 60" style='columns:2;)html"
       u8R"html(column-gap:10px;'><p rects="110 0 40 60 | 160 0 40 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 50 | 110 0 90 70" style='columns:2;column-gap:10px;)html"
       u8R"html(padding:10px 0'><p rects="0 70 40 40 | 50 70 40 40 | 110 0 40 60 | 160 0 40 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 70 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 86"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 66" style='columns:2;column-gap:10px;padding:10px 0;)html"
       u8R"html(border:3px solid'><p rects="113 13 37 40 | 160 13 37 40">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 66 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 75"><div rects="0 0 90 75 | 110 0 90 15" )html"
       u8R"html(style='height:90px;'></div><div rects="110 15 90 40" style='columns:2;)html"
       u8R"html(column-gap:10px;'><p rects="110 15 40 40 | 160 15 40 40">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 55 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 77.5"><div rects="0 0 90 77.5 | 110 0 90 12.5" )html"
       u8R"html(style='height:90px;'></div><div rects="110 12.5 90 45" style='columns:2;)html"
       u8R"html(column-gap:10px;border-top:5px solid'><p rects="110 17.5 40 40 | 160 17.5 40 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab</p></div><p rects="110 57.5 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 70"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 50" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<div rects="110 0 40 50" style='height:50px;break-inside:avoid'></div>)html"
       u8R"html(<p rects="160 0 40 40">ab<br>ab</p></div><p rects="110 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 80" style='columns:2;column-gap:10px;)html"
       u8R"html(column-fill:auto'><p rects="0 60 40 40 | 50 60 40 40 | 110 0 40 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40" style='columns:2;column-gap:10px;column-fill:auto'>)html"
       u8R"html(<p rects="110 0 40 40">ab<br>ab</p></div><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 40" style='columns:2;column-gap:10px;height:60px'>)html"
       u8R"html(<p rects="0 60 40 20 | 50 60 40 20 | 110 0 40 40 | 160 0 40 40 | 210 0 40 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 90"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 30 | 110 0 90 70" style='columns:2;column-gap:10px;height:100px;)html"
       u8R"html(column-fill:auto'><p rects="0 60 40 30 | 50 60 40 30 | 110 0 40 70 | 160 0 40 70 | )html"
       u8R"html(210 0 40 70 | 260 0 40 20">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<b)html"
       u8R"html(r>ab<br>ab</p></div><p rects="110 70 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 90"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 30 | 110 0 90 70" style='columns:2;column-gap:10px;)html"
       u8R"html(height:100px'><p rects="0 60 40 30 | 50 60 40 30 | 110 0 40 70 | 160 0 40 70 | 210 0 )html"
       u8R"html(40 70 | 260 0 40 20">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<b)html"
       u8R"html(r>ab</p></div><p rects="110 70 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 20" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 60 40 20">ab</p><p rects="50 60 40 20" )html"
       u8R"html(style='break-before:column'>ab</p><p rects="110 0 40 20" )html"
       u8R"html(style='break-before:column'>ab</p></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 40 | 110 0 90 40" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 20 40 20">ab</p><p rects="50 20 40 20" )html"
       u8R"html(style='break-before:column'>ab</p><p rects="110 0 40 20" )html"
       u8R"html(style='break-before:column'>ab</p><p rects="110 20 40 20 | 160 0 40 )html"
       u8R"html(40">ab<br>ab<br>ab</p></div><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 20 | 110 0 90 80" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 80 40 20">ab</p><div rects="110 0 90 40" )html"
       u8R"html(style='column-span:all'>ab<br>ab</div><p rects="110 40 40 40 | 160 40 40 )html"
       u8R"html(20">ab<br>ab<br>ab</p></div><p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 60" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 60 40 40">ab<br>ab</p><div rects="50 60 40 40 | 110 0 40 60" )html"
       u8R"html(style='columns:2;column-gap:10px;column-gap:4px'>)html"
       u8R"html(<p rects="50 60 18 40 | 72 60 18 40 | 110 0 18 60 | 132 0 18 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="160 0 40 40">ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 80" style='columns:2;column-gap:10px;break-inside:avoid'>)html"
       u8R"html(<p rects="110 0 40 80 | 160 0 40 80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 60" style='columns:2;column-gap:10px;orphans:2;widows:2'>)html"
       u8R"html(<p rects="110 0 40 60 | 160 0 40 40">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 40" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<div rects="0 60 10 20 | 50 60 10 20 | 110 0 10 40 | 160 0 10 20" style='float:left;)html"
       u8R"html(width:10px'>ab<br>ab<br>ab<br>ab<br>ab</div><p rects="0 60 40 20 | 50 60 40 20 | 110 )html"
       u8R"html(0 40 40">ab<br>ab<br>ab<br>ab</p></div><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 50 20 | 110 0 50 60" style='float:left;width:50px'>)html"
       u8R"html(<div rects="0 60 50 20 | 110 0 50 60" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<p rects="0 60 20 20 | 30 60 20 20 | 110 0 20 60 | 140 0 20 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div></div>)html"
       u8R"html(<p rects="0 60 90 20 | 110 0 90 60">ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 60" class=f><div rects="0 60 50 20 | 110 0 50 60" )html"
       u8R"html(style='columns:2;column-gap:10px;width:50px'><p rects="0 60 20 20 | 30 60 20 20 | )html"
       u8R"html(110 0 20 60 | 140 0 20 60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="50 60 20 20 | 160 0 20 60">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 60" style='columns:2;column-gap:10px;)html"
       u8R"html('>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div><p rects="110 60 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 90"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 70" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<img rects="110 0 10 70" style='width:10px;height:70px;display:block'>)html"
       u8R"html(<p rects="160 0 40 40">ab<br>ab</p></div><p rects="110 70 90 20">ab</p></div>)html"});
    // Chrome's are higher than they need to be.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 70"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 10 | 110 0 90 40" style='columns:2;column-gap:10px;'>)html"
       u8R"html(<div rects="0 60 40 10 | 50 60 40 10 | 110 0 40 40 | 160 0 40 40" style='columns:2;)html"
       u8R"html(column-gap:10px;column-gap:4px'><p rects="0 60 18 20 | 22 60 18 20 | 50 60 18 20 | )html"
       u8R"html(72 60 18 20 | 110 0 18 40 | 132 0 18 40 | 160 0 18 40 | 182 0 18 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(</div><p rects="110 40 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: what a table cell asks for breaks its row",
            "[Layout][ColumnLayout][css-break-3:break-between]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="0 20 20 80 | 110 0 20 20"><tr rects="0 20 20 20">)html"
       u8R"html(<td rects="0 20 20 20" style='break-after:column'>ab<tr rects="110 0 20 20">)html"
       u8R"html(<td rects="110 0 20 20">ab</table><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="0 20 20 80 | 110 0 20 20"><tr rects="0 20 20 20">)html"
       u8R"html(<td rects="0 20 20 20">ab<tr rects="110 0 20 20"><td rects="110 0 20 20">)html"
       u8R"html(<div rects="110 0 20 20" style='break-before:column'>ab</div></table>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="110 0 20 20"><tr rects="110 0 20 20">)html"
       u8R"html(<td rects="110 0 20 20" style='break-before:column'>ab</table>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="0 20 20 20"><tr rects="0 20 20 20"><td rects="0 20 20 20">)html"
       u8R"html(<div rects="0 20 20 20" style='break-after:column'>ab</div></table>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 40"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="0 20 20 20 | 110 0 20 20"><tr rects="0 20 20 20">)html"
       u8R"html(<td rects="0 20 20 20" style='break-after:column'>ab<tr rects="110 0 20 20">)html"
       u8R"html(<td rects="110 0 20 20">ab</table><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="0 20 20 20 | 110 0 20 20"><tr rects="0 20 20 20">)html"
       u8R"html(<td rects="0 20 20 20">ab<tr rects="110 0 20 20"><td rects="110 0 20 20">)html"
       u8R"html(<div rects="110 0 20 20" style='break-before:column'>ab</div></table>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="110 0 20 20"><tr rects="110 0 20 20">)html"
       u8R"html(<td rects="110 0 20 20" style='break-before:column'>ab</table>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<table rects="0 20 20 20"><tr rects="0 20 20 20"><td rects="0 20 20 20">)html"
       u8R"html(<div rects="0 20 20 20" style='break-after:column'>ab</div></table>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: columns break the height of what has nothing in it",
            "[Layout][ColumnLayout][css-break-3:break-within]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 30 40 | 110 0 30 100 | 220 0 30 10" style='height:150px;)html"
       u8R"html(width:30px'></table><p rects="220 10 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 100 | 220 0 90 10" class=g style='height:150px'>)html"
       u8R"html(</div><p rects="220 10 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 100 | 220 0 90 10" class=f style='height:150px'>)html"
       u8R"html(</div><p rects="220 10 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 115"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<table rects="0 60 30 55 | 110 0 30 95" style='height:150px;width:30px'></table>)html"
       u8R"html(<p rects="110 95 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 115"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 55 | 110 0 90 95" class=g style='height:150px'></div>)html"
       u8R"html(<p rects="110 95 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 115"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 55 | 110 0 90 95" class=f style='height:150px'></div>)html"
       u8R"html(<p rects="110 95 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: columns fill up to a maximum height", "[Layout][ColumnLayout][css-multicol-1:cf]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; column-fill: auto; max-height: 60px } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 60 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><p rects="0 0 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 0 90 60 | 220 0 90 40">ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; column-fill: auto; max-height: 60px; min-height: 50px } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 50"><p rects="0 0 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: intrinsic widths of columns with spanners",
            "[Layout][ColumnLayout][css-multicol-1:intrinsic-size]")
  {
    CheckColumnRects(
      u8R"html(.c { width: 300px; line-height: 20px } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 300 60"><div rects="0 0 150 60" style='width:max-content;)html"
       u8R"html(columns:2;column-gap:10px'><p rects="0 0 70 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 150 20" style='column-span:all;width:150px'>ab</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 60"><div rects="0 0 50 60" style='width:max-content;)html"
       u8R"html(columns:2;column-gap:10px'><p rects="0 0 20 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 15 20" style='column-span:all;width:15px'>ab</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 60"><div rects="0 0 150 60" style='width:max-content;)html"
       u8R"html(columns:2 30px;column-gap:10px'><p rects="0 0 70 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 150 20" style='column-span:all;width:150px'>ab</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 300 60"><div rects="0 0 70 60" style='width:max-content;)html"
       u8R"html(columns:2 30px;column-gap:10px'><p rects="0 0 30 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 15 20" style='column-span:all;width:15px'>ab</div></div></div>)html"});
    // A spanner's margins count, unlike in Chrome.
    CheckColumnRects(
      u8R"html(.c { width: 300px; line-height: 20px } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 300 60"><div rects="0 0 160 60" style='width:min-content;)html"
       u8R"html(columns:2;column-gap:10px'><p rects="0 0 75 40">ab<br>ab</p><div>)html"
       u8R"html(<div rects="5 40 150 20" style='column-span:all;width:150px;margin:0 5px'>ab</div>)html"
       u8R"html(</div></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: a float that only its bottom margin doesn't fit goes to the next column",
            "[Layout][ColumnLayout][css-break-3:break-margins]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c><div rects="0 0 90 80 | 110 0 90 0" style='break-inside:avoid'>)html"
       u8R"html(<div rects="70 20 20 80 | 180 0 20 20" style='float:right;width:20px;margin:20px 0;)html"
       u8R"html(padding:5px 0;height:90px'></div><p rects="0 0 90 80">ab<br>ab<br>ab<br>)html"
       u8R"html(<span rects="0 60 20 30" style='float:left;width:20px;break-inside:avoid;)html"
       u8R"html(height:30px'></span>ab</p></div><p rects="0 80 90 20 | 110 0 90 40 | 220 0 90 0 | )html"
       u8R"html(330 0 90 0">ab<br>ab<br><span rects="270 20 40 80 | 380 0 40 20" style='float:right;)html"
       u8R"html(width:40px;margin:20px 0;break-inside:avoid;clear:both'>ab<br>ab<br>ab<br>ab<br>ab</s)html"
       u8R"html(pan>ab</p><p rects="110 40 90 60 | 220 0 90 20">ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 100">ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 0 90 100 | 220 0 90 0 | 330 0 90 0">ab<br>ab<br>ab<br>)html"
       u8R"html(<span rects="220 5 20 95 | 330 0 20 35" style='float:left;width:20px;margin:5px 0;)html"
       u8R"html(break-inside:avoid;height:130px'></span>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><img rects="0 5 40 50" style='float:left;width:40px;margin:5px 0;)html"
       u8R"html(break-inside:avoid;height:50px'><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<p rects="0 20 90 20">ab</p><p rects="0 40 90 40">ab<br>ab</p></div>)html",
       u8R"html(<div class=c><div rects="70 0 20 100" style='float:right;width:20px;)html"
       u8R"html(clear:both'>ab<br>ab<br>ab<br>ab<br>ab</div><div rects="0 0 30 30" style='float:left;)html"
       u8R"html(width:30px;height:30px'></div><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 100">ab<br>ab<br>ab<br>)html"
       u8R"html(<span rects="0 60 30 10" style='float:left;width:30px;height:10px'>)html"
       u8R"html(</span>ab<br>ab</p><p rects="110 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 60 90 40 | 220 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c><img rects="0 0 40 70" style='float:left;width:40px;break-inside:avoid;)html"
       u8R"html(height:70px'><div rects="110 0 40 90" style='float:left;width:40px;)html"
       u8R"html(break-inside:avoid;clear:both;height:90px'></div><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="40 40 50 60 | 150 0 50 80" style='display:flow-root'>)html"
       u8R"html(<div rects="50 45 40 40" style='float:right;width:40px;margin:5px 0;)html"
       u8R"html(clear:both'>ab<br>ab</div><p rects="40 40 50 60 | 150 0 50 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c><div rects="0 20 40 50" style='float:left;width:40px;margin:20px 0;)html"
       u8R"html(height:50px'></div><div rects="0 10 90 60 | 110 0 90 0 | 220 0 90 0" style=''>)html"
       u8R"html(<div rects="140 0 60 100 | 250 0 60 20" style='float:right;width:60px;)html"
       u8R"html(break-inside:avoid'><div rects="140 0 20 20" style='float:left;width:20px;)html"
       u8R"html(break-inside:avoid;clear:both'>ab</div><p rects="140 20 60 80 | 250 0 60 20" )html"
       u8R"html(style='clear:both'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 10 90 60 | 110 0 90 0" style='margin:10px 0'>ab<br>)html"
       u8R"html(<span rects="110 0 30 100" style='float:right;width:30px'>ab<br>ab<br>ab<br>ab<br>ab<)html"
       u8R"html(/span>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c><div rects="0 0 90 100 | 110 0 90 20" style='display:flow-root'>)html"
       u8R"html(<div rects="0 0 30 100 | 110 0 30 20" style='float:left;width:30px;)html"
       u8R"html(break-inside:avoid'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p></div><p rects="110 20 90 60" )html"
       u8R"html(style='clear:left'>ab<br>ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: balanced columns are as high as absolutely positioned boxes need",
            "[Layout][ColumnLayout][css-multicol-1:cf][css-break-3:parallel-flows]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 80 | 110 0 90 80" )html"
       u8R"html(style='position:relative'><p rects="0 0 90 80 | 110 0 90 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 20 80" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 80 | 110 0 90 80" )html"
       u8R"html(style='position:relative'><p rects="0 0 90 80 | 110 0 90 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 20 80 | 115 0 20 60" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 120"><div rects="0 0 90 120 | 110 0 90 40" )html"
       u8R"html(style='position:relative'><p rects="0 0 90 120 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 20 120 | 115 0 20 120" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c rects="0 0 200 120"><div rects="0 0 90 60 | 110 0 90 40" )html"
       u8R"html(style='position:relative'><p rects="0 0 90 60 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab</p><div rects="5 0 20 60 | 115 0 20 40" )html"
       u8R"html(style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab</div></div>)html"
       u8R"html(<div rects="0 60 200 20" style='column-span:all;'>ab</div>)html"
       u8R"html(<p rects="0 80 90 40 | 110 80 90 20">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 40 | 110 0 90 20 | 0 60 90 0" )html"
       u8R"html(style='position:relative'><p rects="0 0 90 40 | 110 0 90 20">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 200 20" style='column-span:all;)html"
       u8R"html('>ab<div rects="5 0 20 40" style='position:absolute;left:5px;top:0'>ab<br>ab</div>)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 40 | 110 0 90 20 | 0 60 90 0" )html"
       u8R"html(style='position:relative'><p rects="0 0 90 40 | 110 0 90 20">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 200 20" style='column-span:all;)html"
       u8R"html(position:relative'>ab<div rects="5 40 20 40" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab</div></div></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { position: relative } .c { columns: 2; width: 200px; column-gap: 20px;)html"
      u8R"html( line-height: 20px; orphans: 1; widows: 1; } p { margin: 0 } .f { display: flex } .k )html"
      u8R"html({ display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40 | 0 60 90 20 | 110 60 90 20" style='position:relative'>)html"
       u8R"html(<p rects="110 0 90 40">ab<br>ab</p><div rects="0 40 200 20" style='column-span:all;)html"
       u8R"html('>ab<div rects="5 60 20 20" style='position:absolute;left:5px;bottom:0'>ab</div>)html"
       u8R"html(</div><p rects="0 60 90 20 | 110 60 90 20">ab<br>ab</p></div></div>)html"});
    // A box has an empty part in each column that only what's positioned in it goes on in.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 40"><div rects="0 0 90 0 | 110 0 90 0" )html"
       u8R"html(style='position:relative'><div rects="5 0 20 40 | 115 0 20 40" )html"
       u8R"html(style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab<br>ab</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><div rects="0 0 90 40 | 110 0 90 0" )html"
       u8R"html(style='position:relative'><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 20 40 | 115 0 20 40" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 0" style='position:relative'>)html"
       u8R"html(<p rects="0 60 90 20">ab</p><div rects="115 0 20 80" style='position:absolute;)html"
       u8R"html(left:5px;top:20px'>ab<br>ab<br>ab<br>ab</div></div><p rects="110 0 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 0 | 110 0 90 0" )html"
       u8R"html(style='position:relative'><div rects="5 0 20 80 | 115 0 20 60" )html"
       u8R"html(style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 40 | 110 0 90 0" )html"
       u8R"html(style='position:relative'><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 20 80 | 115 0 20 60" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 120"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 0" style='position:relative'>)html"
       u8R"html(<p rects="0 60 90 20">ab</p><div rects="5 80 20 40 | 115 0 20 100" )html"
       u8R"html(style='position:absolute;left:5px;top:20px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</d)html"
       u8R"html(iv></div><p rects="0 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 120"><div rects="0 0 90 0 | 110 0 90 0" )html"
       u8R"html(style='position:relative'><div rects="5 0 20 120 | 115 0 20 120" )html"
       u8R"html(style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab)html"
       u8R"html(<br>ab<br>ab<br>ab<br>ab</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 120"><div rects="0 0 90 40 | 110 0 90 0" )html"
       u8R"html(style='position:relative'><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 20 120 | 115 0 20 120" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c rects="0 0 200 160"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 0" style='position:relative'>)html"
       u8R"html(<p rects="0 60 90 20">ab</p><div rects="5 80 20 80 | 115 0 20 160" )html"
       u8R"html(style='position:absolute;left:5px;top:20px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br)html"
       u8R"html(>ab<br>ab<br>ab<br>ab<br>ab</div></div><p rects="0 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 0 | 110 0 90 0" )html"
       u8R"html(style='position:relative'><div rects="0 0 20 100 | 110 0 20 100" )html"
       u8R"html(style='position:absolute;height:200px;width:20px'></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 40 | 110 0 90 0" )html"
       u8R"html(style='position:relative'><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 20 80 | 115 0 20 80" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<div rects="115 0 20 80" style='break-inside:avoid'>ab<br>ab<br>ab<br>ab</di)html"
       u8R"html(v></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 160"><p rects="0 0 90 40 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab</p><div rects="0 40 200 20" style='column-span:all;'>ab</div>)html"
       u8R"html(<div rects="0 60 90 60 | 110 60 90 0" style='position:relative'>)html"
       u8R"html(<p rects="0 60 90 60">ab<br>ab<br>ab</p><div rects="5 60 20 100 | 115 60 20 80" )html"
       u8R"html(style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab)html"
       u8R"html(<br>ab</div></div><p rects="0 120 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 120"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='position:relative'>)html"
       u8R"html(<div rects="5 40 20 80 | 115 0 20 100" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<div rects="5 40 20 80" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab</div><p rects="0 40 90 20">ab</p></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 0 | 110 0 90 0" style='position:relative;'>)html"
       u8R"html(<div rects="5 40 0 0 | 115 0 0 0" style='position:absolute;left:5px;top:0'>)html"
       u8R"html(<div rects="10 40 20 60 | 120 0 20 80" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html"
       u8R"html(<p rects="0 40 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: `break-inside: avoid` doesn't apply to absolutely positioned boxes",
            "[Layout][ColumnLayout][css-break-3:break-within]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 40 | 110 0 90 0" )html"
       u8R"html(style='position:relative'><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 20 60 | 115 0 20 60" style='position:absolute;left:5px;top:0;)html"
       u8R"html(break-inside:avoid'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: absolutely positioned boxes in spanners",
            "[Layout][ColumnLayout][css-multicol-1:column-span]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 40 | 110 0 90 20 | 0 60 90 0" )html"
       u8R"html(style='position:relative'><p rects="0 0 90 40 | 110 0 90 20">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 200 20" style='column-span:all;)html"
       u8R"html('>ab<div rects="5 0 20 40" style='position:absolute;left:5px;top:0'>ab<br>ab</div>)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><div rects="0 0 90 40 | 110 0 90 20 | 0 60 90 0" )html"
       u8R"html(style='position:relative'><p rects="0 0 90 40 | 110 0 90 20">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 200 20" style='column-span:all;)html"
       u8R"html(position:relative'>ab<div rects="5 40 20 40" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab</div></div></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { position: relative } .c { columns: 2; width: 200px; column-gap: 20px;)html"
      u8R"html( line-height: 20px; orphans: 1; widows: 1; } p { margin: 0 } .f { display: flex } .k )html"
      u8R"html({ display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40 | 0 60 90 20 | 110 60 90 20" style='position:relative'>)html"
       u8R"html(<p rects="110 0 90 40">ab<br>ab</p><div rects="0 40 200 20" style='column-span:all;)html"
       u8R"html('>ab<div rects="5 60 20 20" style='position:absolute;left:5px;bottom:0'>ab</div>)html"
       u8R"html(</div><p rects="0 60 90 20 | 110 60 90 20">ab<br>ab</p></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: forced breaks around spanners break the outer columns",
            "[Layout][ColumnLayout][css-multicol-1:column-span][css-break-3:break-between]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80 | 110 0 90 40" style='columns:2;column-gap:10px'>)html"
       u8R"html(<p rects="0 20 40 40 | 50 20 40 20">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 20" style='column-span:all;break-before:column'>ab</div>)html"
       u8R"html(<p rects="110 20 40 20 | 160 20 40 20">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 40" style='columns:2;column-gap:10px'>)html"
       u8R"html(<div rects="110 0 90 20" style='column-span:all;break-before:column'>ab</div>)html"
       u8R"html(<p rects="110 20 40 20 | 160 20 40 20">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 40" style='columns:2;column-gap:10px'>)html"
       u8R"html(<p rects="0 20 40 20 | 50 20 40 20">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20" style='column-span:all;break-after:column'>ab</div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80 | 110 0 90 40" style='columns:2;column-gap:10px'>)html"
       u8R"html(<p rects="0 20 40 20 | 50 20 40 20">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20" style='column-span:all;break-after:column'>ab</div>)html"
       u8R"html(<div rects="110 0 90 20" style='column-span:all'>ab</div>)html"
       u8R"html(<p rects="110 20 40 20 | 160 20 40 20">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 40" style='columns:2;column-gap:10px'>)html"
       u8R"html(<div style='break-before:column'><p rects="0 20 40 40">ab<br>ab</p></div>)html"
       u8R"html(<p rects="50 20 40 40">ab<br>ab</p></div><p rects="0 60 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 40 | 110 0 90 40" style='columns:2;column-gap:10px'>)html"
       u8R"html(<p rects="0 20 40 40 | 50 20 40 20">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 20" style='column-span:all;break-before:column'>ab</div>)html"
       u8R"html(<p rects="110 20 40 20 | 160 20 40 20">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="110 0 90 40" style='columns:2;column-gap:10px'>)html"
       u8R"html(<div rects="110 0 90 20" style='column-span:all;break-before:column'>ab</div>)html"
       u8R"html(<p rects="110 20 40 20 | 160 20 40 20">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 40 | 110 0 90 20" style='columns:2;column-gap:10px'>)html"
       u8R"html(<p rects="0 20 40 20 | 50 20 40 20">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20" style='column-span:all;break-after:column'>ab</div>)html"
       u8R"html(<p rects="110 0 40 20 | 160 0 40 20">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 40" style='columns:2;column-gap:10px'>)html"
       u8R"html(<p rects="0 20 40 20 | 50 20 40 20">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20" style='column-span:all;break-after:column'>ab</div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 40 | 110 0 90 40" style='columns:2;column-gap:10px'>)html"
       u8R"html(<p rects="0 20 40 20 | 50 20 40 20">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20" style='column-span:all;break-after:column'>ab</div>)html"
       u8R"html(<div rects="110 0 90 20" style='column-span:all'>ab</div>)html"
       u8R"html(<p rects="110 20 40 20 | 160 20 40 20">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 20 | 110 0 90 20" style='columns:2;column-gap:10px'>)html"
       u8R"html(<div style='break-before:column'><p rects="0 20 40 20 | 50 20 40 20">ab<br>ab</p>)html"
       u8R"html(</div><p rects="110 0 40 20 | 160 0 40 20">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html"});
    // Chrome ignores `break-after` on a spanner here.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80 | 110 0 90 20" style='columns:2;column-gap:10px'>)html"
       u8R"html(<p rects="0 20 40 20 | 50 20 40 20">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20" style='column-span:all;break-after:column'>ab</div>)html"
       u8R"html(<p rects="110 0 40 20 | 160 0 40 20">ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: relative positioning moves absolutely positioned boxes once they break",
            "[Layout][ColumnLayout][css-break-3:transforms]")
  {
    // A box has an empty part in each column that only what's positioned in it goes on in.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 0" style='position:relative;'>)html"
       u8R"html(<div rects="0 55 90 20 | 110 15 90 0" style='position:relative;top:15px'>)html"
       u8R"html(<p rects="0 55 90 20">ab</p><div rects="5 75 20 40 | 115 15 20 60" )html"
       u8R"html(style='position:absolute;left:5px;'>ab<br>ab<br>ab<br>ab<br>ab</div></div>)html"
       u8R"html(<p rects="0 60 90 40">ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 0" style='position:relative;'>)html"
       u8R"html(<div rects="0 55 90 20 | 110 15 90 0" style='position:relative;top:15px'>)html"
       u8R"html(<p rects="0 55 90 20">ab</p><div rects="5 55 20 60 | 115 15 20 40" )html"
       u8R"html(style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab</div></div>)html"
       u8R"html(<p rects="0 60 90 40">ab<br>ab</p></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 40 | 110 0 90 20" style='position:relative;'>)html"
       u8R"html(<div rects="0 55 90 20 | 110 15 90 0" style='position:relative;top:15px'>)html"
       u8R"html(<p rects="0 55 90 20">ab</p><div rects="5 75 20 20 | 115 15 20 80" )html"
       u8R"html(style='position:absolute;left:5px;'>ab<br>ab<br>ab<br>ab<br>ab</div></div>)html"
       u8R"html(<p rects="0 60 90 20 | 110 0 90 20">ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 40 | 110 0 90 20" style='position:relative;'>)html"
       u8R"html(<div rects="0 55 90 20 | 110 15 90 0" style='position:relative;top:15px'>)html"
       u8R"html(<p rects="0 55 90 20">ab</p><div rects="5 55 20 40 | 115 15 20 60" )html"
       u8R"html(style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab</div></div>)html"
       u8R"html(<p rects="0 60 90 20 | 110 0 90 20">ab<br>ab</p></div></div>)html"});
    CheckColumnRects(
      u8R"html(.w { position: relative } .c { columns: 2; width: 200px; column-gap: 20px;)html"
      u8R"html( line-height: 20px; orphans: 1; widows: 1; height: 100px;)html"
      u8R"html( column-fill: auto } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="0 60 90 40">ab<br>ab</p><div rects="0 100 90 0">)html"
       u8R"html(<div rects="0 100 20 20" style='position:absolute'>ab</div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(body { position: relative } .c { columns: 2; width: 200px; column-gap: 20px;)html"
      u8R"html( line-height: 20px; orphans: 1; widows: 1; height: 100px;)html"
      u8R"html( column-fill: auto } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 )html"
       u8R"html(100">ab<br>ab<br>ab<br>ab<br>ab</p><div rects="0 100 20 40" )html"
       u8R"html(style='position:absolute'>ab<br>ab</div><p rects="110 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(</div>)html"});
    CheckColumnRects(
      u8R"html(.w { position: relative } .c { columns: 2; width: 200px; column-gap: 20px;)html"
      u8R"html( line-height: 20px; orphans: 1; widows: 1; } p { margin: 0 } .f { display: flex } .k )html"
      u8R"html({ display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 0 90 40">ab<br>ab</p><div rects="110 40 90 0">)html"
       u8R"html(<div rects="110 40 20 20" style='position:absolute'>ab</div></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(body { position: relative } .c { columns: 2; width: 200px; column-gap: 20px;)html"
      u8R"html( line-height: 20px; orphans: 1; widows: 1; } p { margin: 0 } .f { display: flex } .k )html"
      u8R"html({ display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 80 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab</p><div rects="110 20 20 40" )html"
       u8R"html(style='position:absolute'>ab<br>ab</div><p rects="110 20 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(</div>)html"});
  }

  TEST_CASE("ColumnLayout: absolutely positioned boxes go on beside nested columns",
            "[Layout][ColumnLayout][css-multicol-1:pagination-and-overflow-outside-multicol]")
  {
    // A box has an empty part in each column that only what's positioned in it goes on in.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 0" style='columns:2;column-gap:10px;column-fill:auto'>)html"
       u8R"html(<div rects="0 40 40 0 | 50 40 40 0 | 100 40 40 0" style='position:relative;'>)html"
       u8R"html(<div rects="5 40 20 60 | 55 40 20 60 | 105 40 20 60" style='position:absolute;)html"
       u8R"html(left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60" style='columns:2;column-gap:10px;column-fill:auto'>)html"
       u8R"html(<div rects="0 40 40 60 | 50 40 40 0 | 100 40 40 0" style='position:relative;'>)html"
       u8R"html(<p rects="0 40 40 60">ab<br>ab<br>ab</p><div rects="5 40 20 60 | 55 40 20 60 | 105 )html"
       u8R"html(40 20 60" style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<b)html"
       u8R"html(r>ab<br>ab<br>ab</div></div></div><p rects="110 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 70"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 0" style='columns:2;column-gap:10px;column-fill:auto'>)html"
       u8R"html(<div rects="0 40 40 0 | 50 40 40 0 | 100 40 40 0 | 150 40 40 0 | 200 40 40 0 | 250 )html"
       u8R"html(40 40 0 | 300 40 40 0 | 350 40 40 0 | 400 40 40 0" style='position:relative;'>)html"
       u8R"html(<div rects="5 40 20 30 | 55 40 20 30 | 105 40 20 30 | 155 40 20 30 | 205 40 20 30 | )html"
       u8R"html(255 40 20 30 | 305 40 20 30 | 355 40 20 30 | 405 40 20 20" style='position:absolute;)html"
       u8R"html(left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 40" style='columns:2;column-gap:10px;column-fill:auto'>)html"
       u8R"html(<div rects="0 40 40 40 | 50 40 40 20 | 100 40 40 0 | 150 40 40 0 | 200 40 40 0" )html"
       u8R"html(style='position:relative;'><p rects="0 40 40 40 | 50 40 40 20">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="5 40 20 40 | 55 40 20 40 | 105 40 20 40 | 155 40 20 40 | 205 40 20 20" )html"
       u8R"html(style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab)html"
       u8R"html(<br>ab</div></div></div><p rects="110 0 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: balanced columns with content that has to stay together",
            "[Layout][ColumnLayout][css-multicol-1:cf][css-break-3:break-between]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 25" style='height:25px;'></div>)html"
       u8R"html(<div rects="0 25 90 50" style='height:50px;'></div>)html"
       u8R"html(<div rects="0 75 90 25" style='height:25px;break-before:avoid'></div>)html"
       u8R"html(<div rects="110 0 90 50" style='height:50px;'></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 20" style='height:20px;'></div>)html"
       u8R"html(<div rects="0 20 90 40" style='height:40px;'></div>)html"
       u8R"html(<div rects="0 60 90 20" style='height:20px;break-before:avoid'></div>)html"
       u8R"html(<div rects="110 0 90 50" style='height:50px;'></div>)html"
       u8R"html(<div rects="110 50 90 30" style='height:30px;'></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<p rects="0 40 90 60 | 110 0 90 20">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 20 90 20" style='break-before:avoid'>ab</p>)html"
       u8R"html(<p rects="110 40 90 60">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div class=f rects="0 0 90 100 | 110 0 90 50" )html"
       u8R"html(style='flex-wrap:wrap'><div rects="0 0 90 25" style='height:25px;width:90px;'></div>)html"
       u8R"html(<div rects="0 25 90 50" style='height:50px;width:90px;'></div>)html"
       u8R"html(<div rects="0 75 90 25" style='height:25px;width:90px;break-before:avoid'></div>)html"
       u8R"html(<div rects="110 0 90 50" style='height:50px;width:90px;'></div></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { height: 70px; columns: 2; width: 200px; column-gap: 20px; line-height: 20px;)html"
      u8R"html( orphans: 1; widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 70"><div rects="0 0 90 25" style='height:25px;'></div>)html"
       u8R"html(<div rects="0 25 90 45 | 110 0 90 5" style='height:50px;'></div>)html"
       u8R"html(<div rects="110 5 90 25" style='height:25px;break-before:avoid'></div>)html"
       u8R"html(<div rects="110 30 90 40 | 220 0 90 10" style='height:50px;'></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { height: 80px; columns: 2; width: 200px; column-gap: 20px; line-height: 20px;)html"
      u8R"html( orphans: 1; widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 25" style='height:25px;'></div>)html"
       u8R"html(<div rects="0 25 90 50" style='height:50px;'></div>)html"
       u8R"html(<div rects="0 75 90 5 | 110 0 90 20" style='height:25px;break-before:avoid'></div>)html"
       u8R"html(<div rects="110 20 90 50" style='height:50px;'></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { height: 100px; columns: 2; width: 200px; column-gap: 20px; line-height: 20px;)html"
      u8R"html( orphans: 1; widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 25" style='height:25px;'></div>)html"
       u8R"html(<div rects="0 25 90 50" style='height:50px;'></div>)html"
       u8R"html(<div rects="0 75 90 25" style='height:25px;break-before:avoid'></div>)html"
       u8R"html(<div rects="110 0 90 50" style='height:50px;'></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: what a box clips takes up no columns",
            "[Layout][ColumnLayout][css-overflow-3:overflow-properties]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 90" style='overflow:clip'>)html"
       u8R"html(<div class=f rects="0 0 90 90" style='height:90px'>)html"
       u8R"html(<div rects="0 0 20 90">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab)html"
       u8R"html(<br>ab</div></div></div><p rects="110 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 55"><div rects="0 0 90 55 | 110 0 90 35" )html"
       u8R"html(style='overflow:clip'><div class=f rects="0 0 90 55 | 110 0 90 35" )html"
       u8R"html(style='height:90px'><div rects="0 0 20 55 | 110 0 20 )html"
       u8R"html(35">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div>)html"
       u8R"html(</div><p rects="110 35 90 20">ab</p></div>)html"});
    // What's clipped breaks where the column ends, where Chrome leaves it whole.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 50" style='overflow:clip;)html"
       u8R"html(height:50px'><div rects="0 0 90 100" style='height:300px;'></div></div>)html"
       u8R"html(<p rects="0 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 30" style='overflow:clip'><div rects="0 40 90 30" )html"
       u8R"html(style='height:30px'><div rects="0 40 20 60" style='float:left;width:20px;)html"
       u8R"html(height:260px'></div></div></div><p rects="0 70 90 30 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 35"><div rects="0 0 90 35 | 110 0 90 15" )html"
       u8R"html(style='overflow:clip;height:50px'><div rects="0 0 90 35 | 110 0 90 35" )html"
       u8R"html(style='height:300px;'></div></div><p rects="110 15 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 150"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 30" style='overflow:clip'><div rects="0 40 90 30" )html"
       u8R"html(style='height:30px'><div rects="0 40 20 110" style='float:left;width:20px;)html"
       u8R"html(height:260px'></div></div></div><p rects="0 70 90 60">ab<br>ab<br>ab</p></div>)html"});
    // The columns are only as high as what shows needs, where Chrome's are higher.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 55"><div rects="0 0 90 55 | 110 0 90 35" )html"
       u8R"html(style='overflow:clip'><div rects="0 0 90 55 | 110 0 90 35" style='height:90px;'>)html"
       u8R"html(<div rects="0 0 90 55 | 110 0 90 35" style='height:90px;'></div>)html"
       u8R"html(<div rects="110 35 90 20" style='height:200px;'></div>)html"
       u8R"html(<p rects="" style='break-before:column'>ab</p></div></div>)html"
       u8R"html(<p rects="110 35 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: tall content stays with a box that ends in its column",
            "[Layout][ColumnLayout][css-break-3:unforced-breaks]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 30 | 110 0 90 0" style='height:30px;'>)html"
       u8R"html(<div rects="0 60 90 60" style='height:60px;contain:size'></div>)html"
       u8R"html(<div rects="110 0 90 50" style='height:50px;contain:size'></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 10 | 110 0 90 0" style='height:10px;'>)html"
       u8R"html(<p rects="0 80 90 20 | 110 0 90 40">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 10" style='height:10px;'><p rects="110 0 90 80" )html"
       u8R"html(style='orphans:2;widows:2'>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 10 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 30 | 110 0 90 0" style='height:30px;'>)html"
       u8R"html(<div rects="110 0 20 60" style='float:left;width:20px;height:60px;contain:size'>)html"
       u8R"html(</div></div><p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 35" style='height:30px;padding-top:5px'>)html"
       u8R"html(<div rects="0 65 90 60" style='height:60px;contain:size'></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 30 | 110 0 90 0" style='height:30px;'>)html"
       u8R"html(<p rects="0 60 90 20">ab</p><div rects="110 0 90 60" style='height:60px;)html"
       u8R"html(contain:size'></div></div><p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 45" style='height:45px;'><div rects="110 0 90 60" )html"
       u8R"html(style='height:60px;contain:size'></div></div><p rects="110 45 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 30"><div rects="0 60 90 30" style='height:30px;'>)html"
       u8R"html(<div rects="0 60 90 60" style='height:60px;contain:size'></div></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 30" style='height:30px;break-inside:avoid'>)html"
       u8R"html(<div rects="0 60 90 60" style='height:60px;contain:size'></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 30" class=f style='height:30px;align-items:flex-start'>)html"
       u8R"html(<div rects="0 60 0 60" style='height:60px;contain:size'></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 40 | 110 0 90 20"><div rects="0 60 90 30" style='height:30px'>)html"
       u8R"html(<div rects="0 60 90 60" style='height:60px;contain:size'></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 35" style='padding-bottom:5px'>)html"
       u8R"html(<div rects="0 60 90 30" style='height:30px'><div rects="0 60 90 60" )html"
       u8R"html(style='height:60px;contain:size'></div></div></div><p rects="110 0 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 35" style='height:35px'><div rects="0 60 90 30" )html"
       u8R"html(style='height:30px'><div rects="0 60 90 60" style='height:60px;contain:size'></div>)html"
       u8R"html(</div></div><p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 30"><div rects="0 60 90 30">)html"
       u8R"html(<div rects="0 60 90 30" style='height:30px'><div rects="0 60 90 60" )html"
       u8R"html(style='height:60px;contain:size'></div></div></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 30" style='display:flow-root'>)html"
       u8R"html(<div rects="0 60 90 30" style='height:30px'><div rects="0 60 90 60" )html"
       u8R"html(style='height:60px;contain:size'></div></div></div><p rects="110 0 90 20">ab</p>)html"
       u8R"html(</div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 10" style='height:10px;'><p rects="110 0 90 )html"
       u8R"html(60">ab<br>ab<br>ab</p></div><p rects="110 10 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 10" style='height:10px;'><p rects="110 0 90 80" )html"
       u8R"html(style='orphans:2;widows:2'>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 10 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 30" style='height:30px;'><div rects="110 0 20 60" )html"
       u8R"html(style='float:left;width:20px;height:60px;contain:size'></div></div>)html"
       u8R"html(<p rects="110 30 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 10" style='height:30px;'>)html"
       u8R"html(<p rects="0 60 90 20">ab</p><div rects="110 0 90 60" style='height:60px;)html"
       u8R"html(contain:size'></div></div><p rects="110 10 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 65"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 45" style='height:45px;'><div rects="110 0 90 60" )html"
       u8R"html(style='height:60px;contain:size'></div></div><p rects="110 45 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 30"><div rects="110 0 90 30" style='height:30px;'>)html"
       u8R"html(<div rects="110 0 90 60" style='height:60px;contain:size'></div></div></div>)html"
       u8R"html(<p rects="110 30 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 30" style='height:30px;break-inside:avoid'>)html"
       u8R"html(<div rects="110 0 90 60" style='height:60px;contain:size'></div></div>)html"
       u8R"html(<p rects="110 30 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 30" class=f style='height:30px;align-items:flex-start'>)html"
       u8R"html(<div rects="110 0 0 60" style='height:60px;contain:size'></div></div>)html"
       u8R"html(<p rects="110 30 90 20">ab</p></div>)html"});
    // Balancing leaves these a little higher than Chrome's.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 120"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 30 | 110 0 90 0" style='height:30px;'>)html"
       u8R"html(<div rects="0 60 90 60" style='height:60px;contain:size'></div>)html"
       u8R"html(<div rects="110 0 90 50" style='height:50px;contain:size'></div></div>)html"
       u8R"html(<p rects="0 90 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 65"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 35" style='height:30px;padding-top:5px'>)html"
       u8R"html(<div rects="110 5 90 60" style='height:60px;contain:size'></div></div>)html"
       u8R"html(<p rects="110 35 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: rows are as high as content that columns can't break",
            "[Layout][ColumnLayout][css-break-3:unforced-breaks]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 150 | 220 0 90 130" class=g>)html"
       u8R"html(<div rects="110 0 90 150" style='height:150px;contain:size'></div>)html"
       u8R"html(<div rects="220 0 90 130" style='height:130px;contain:size'></div></div>)html"
       u8R"html(<p rects="330 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<table rects="0 40 20 60 | 110 0 20 80"><tbody rects="0 40 20 60 | 110 0 20 80" )html"
       u8R"html(style='overflow:scroll'><tr rects="0 40 20 60 | 110 0 20 80">)html"
       u8R"html(<td rects="0 40 20 60 | 110 0 20 80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</table>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 170"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 150" class=f><div rects="110 0 0 150" style='height:150px;)html"
       u8R"html(contain:size'></div><p rects="110 0 20 150">ab</p></div>)html"
       u8R"html(<p rects="110 150 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 170"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<table rects="110 0 20 150"><tr rects="110 0 20 150"><td rects="110 0 0 150">)html"
       u8R"html(<div rects="110 0 0 150" style='height:150px;contain:size'></div>)html"
       u8R"html(<td rects="110 0 20 150">ab</table><p rects="110 150 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<table rects="0 40 20 60 | 110 0 20 80"><tbody rects="0 40 20 60 | 110 0 20 80" )html"
       u8R"html(style='overflow:scroll'><tr rects="0 40 20 60 | 110 0 20 80">)html"
       u8R"html(<td rects="0 40 20 60 | 110 0 20 80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</table>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html"});
    // Chrome's have empty parts in the next column too.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 150" class=f><div rects="110 0 0 150" style='height:150px;)html"
       u8R"html(contain:size'></div><p rects="110 0 20 100">ab</p></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<table rects="110 0 20 150"><tr rects="110 0 20 100"><td rects="110 0 0 150">)html"
       u8R"html(<div rects="110 0 0 150" style='height:150px;contain:size'></div>)html"
       u8R"html(<td rects="110 0 20 100">ab</table><p rects="220 0 90 20">ab</p></div>)html"});
    // Balanced columns needn't hold them both in one.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 190"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 150 | 110 0 90 130" class=g>)html"
       u8R"html(<div rects="0 40 90 150" style='height:150px;contain:size'></div>)html"
       u8R"html(<div rects="110 0 90 130" style='height:130px;contain:size'></div></div>)html"
       u8R"html(<p rects="110 130 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: what any item in a first row or line asks for breaks its container",
            "[Layout][ColumnLayout][css-flexbox-1:pagination][css-grid-2:pagination]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40" class=f style='flex-wrap:wrap'>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="140 0 30 20" style='height:20px;width:30px;break-before:column'></div>)html"
       u8R"html(<div rects="170 0 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="110 20 30 20" style='height:20px;width:30px;'></div></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40" class=f style='flex-wrap:wrap'>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="140 0 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="170 0 30 20" style='height:20px;width:30px;break-before:column'></div>)html"
       u8R"html(<div rects="110 20 30 20" style='height:20px;width:30px;'></div></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 20" class=f style='flex-wrap:wrap'>)html"
       u8R"html(<div rects="0 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="30 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="60 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;break-before:column'></div>)html"
       u8R"html(</div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 20 | 110 0 90 20" class=f style='flex-wrap:wrap'>)html"
       u8R"html(<div rects="0 80 30 20 | 110 0 30 20" style='height:40px;width:30px;'></div>)html"
       u8R"html(<div rects="30 80 30 20 | 140 0 30 20" style='height:40px;width:30px;)html"
       u8R"html(break-before:avoid'></div></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40" class=g style='grid-template-columns:30px 30px'>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="140 0 30 20" style='height:20px;width:30px;break-before:column'></div>)html"
       u8R"html(<div rects="110 20 30 20" style='height:20px;width:30px;'></div></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 20" class=g style='grid-template-columns:30px )html"
       u8R"html(30px'><div rects="0 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;break-before:column;)html"
       u8R"html(grid-row:2'></div><div rects="30 40 30 20" style='height:20px;width:30px;grid-row:1;)html"
       u8R"html(grid-column:2'></div></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40" class=g style='grid-template-columns:30px 30px'>)html"
       u8R"html(<div rects="110 20 30 20" style='height:20px;width:30px;grid-row:2'></div>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;break-before:column;)html"
       u8R"html(grid-row:1'></div></div><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40" class=k style='flex-wrap:wrap;height:40px'>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="110 20 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="155 0 30 20" style='height:20px;width:30px;break-before:column'></div>)html"
       u8R"html(<div rects="155 20 30 20" style='height:20px;width:30px;'></div></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 40" class=k style='flex-wrap:wrap;height:40px'>)html"
       u8R"html(<div rects="0 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="0 60 30 20" style='height:20px;width:30px;break-after:column'></div>)html"
       u8R"html(<div rects="45 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="45 60 30 20" style='height:20px;width:30px;'></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 20"><div rects="110 0 90 20" class=f style='flex-wrap:wrap'>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="140 0 30 20" style='height:20px;width:30px;break-before:column'></div>)html"
       u8R"html(</div></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 20 | 110 0 90 20" class=k style='flex-wrap:wrap;height:40px'>)html"
       u8R"html(<div rects="0 80 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="45 80 30 20" style='height:20px;width:30px;break-before:avoid'></div>)html"
       u8R"html(<div rects="155 0 30 20" style='height:20px;width:30px;'></div></div>)html"
       u8R"html(<p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 40" class=k style='flex-wrap:wrap;height:40px'>)html"
       u8R"html(<div rects="0 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="0 60 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="45 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="45 60 30 20" style='height:20px;width:30px;break-after:avoid'></div>)html"
       u8R"html(</div><p rects="0 80 90 20 | 110 0 90 60">ab<br>ab<br>ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40" class=f style='flex-wrap:wrap'>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="140 0 30 20" style='height:20px;width:30px;break-before:column'></div>)html"
       u8R"html(<div rects="170 0 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="110 20 30 20" style='height:20px;width:30px;'></div></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40" class=f style='flex-wrap:wrap'>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="140 0 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="170 0 30 20" style='height:20px;width:30px;break-before:column'></div>)html"
       u8R"html(<div rects="110 20 30 20" style='height:20px;width:30px;'></div></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 20" class=f style='flex-wrap:wrap'>)html"
       u8R"html(<div rects="0 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="30 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="60 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;break-before:column'></div>)html"
       u8R"html(</div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 80 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab</p><div rects="110 20 90 40" class=f )html"
       u8R"html(style='flex-wrap:wrap'><div rects="110 20 30 40" style='height:40px;width:30px;'>)html"
       u8R"html(</div><div rects="140 20 30 40" style='height:40px;width:30px;break-before:avoid'>)html"
       u8R"html(</div></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40" class=g style='grid-template-columns:30px 30px'>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="140 0 30 20" style='height:20px;width:30px;break-before:column'></div>)html"
       u8R"html(<div rects="110 20 30 20" style='height:20px;width:30px;'></div></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40" class=g style='grid-template-columns:30px 30px'>)html"
       u8R"html(<div rects="110 20 30 20" style='height:20px;width:30px;grid-row:2'></div>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;break-before:column;)html"
       u8R"html(grid-row:1'></div></div><p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 40" class=k style='flex-wrap:wrap;height:40px'>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="110 20 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="155 0 30 20" style='height:20px;width:30px;break-before:column'></div>)html"
       u8R"html(<div rects="155 20 30 20" style='height:20px;width:30px;'></div></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 40" class=k style='flex-wrap:wrap;height:40px'>)html"
       u8R"html(<div rects="0 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="0 60 30 20" style='height:20px;width:30px;break-after:column'></div>)html"
       u8R"html(<div rects="45 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="45 60 30 20" style='height:20px;width:30px;'></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 20"><div rects="110 0 90 20" class=f style='flex-wrap:wrap'>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="140 0 30 20" style='height:20px;width:30px;break-before:column'></div>)html"
       u8R"html(</div></div><p rects="110 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 80 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab</p><div rects="110 20 90 40" class=k style='flex-wrap:wrap;)html"
       u8R"html(height:40px'><div rects="110 20 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="110 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="155 20 30 20" style='height:20px;width:30px;break-before:avoid'></div>)html"
       u8R"html(<div rects="155 40 30 20" style='height:20px;width:30px;'></div></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 40" class=k style='flex-wrap:wrap;height:40px'>)html"
       u8R"html(<div rects="0 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="0 60 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="45 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="45 60 30 20" style='height:20px;width:30px;break-after:avoid'></div>)html"
       u8R"html(</div><p rects="0 80 90 20 | 110 0 90 60">ab<br>ab<br>ab<br>ab</p></div>)html"});
    // Balanced columns needn't be as high as Chrome's.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 20" class=g style='grid-template-columns:30px )html"
       u8R"html(30px'><div rects="0 40 30 20" style='height:20px;width:30px;'></div>)html"
       u8R"html(<div rects="110 0 30 20" style='height:20px;width:30px;break-before:column;)html"
       u8R"html(grid-row:2'></div><div rects="30 40 30 20" style='height:20px;width:30px;grid-row:1;)html"
       u8R"html(grid-column:2'></div></div><p rects="110 20 90 20">ab</p></div>)html"});
  }

  // FIXME: It goes by the container's first part, rather than the whole container.
  TEST_CASE("ColumnLayout: static positions at the end of a flex container that columns break",
            "[Layout][ColumnLayout][css-flexbox-1:abspos-items][!shouldfail]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; height: 100px; position: relative } )html"
      u8R"html(.f { display: flex; flex-direction: column; justify-content: flex-end; height: 200px })html",
      {u8R"html(<div class=c><div class=f><div rects="110 50 20 50" )html"
       u8R"html(style='position: absolute; width: 20px; height: 50px'></div></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: rows that have to stay together go back to a better break",
            "[Layout][ColumnLayout][css-flexbox-1:pagination][css-multicol-1:cf]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(40" class=f style='flex-wrap:wrap'><p rects="0 0 90 20" style='width:90px'>ab</p>)html"
       u8R"html(<p rects="110 0 90 60" style='width:90px;break-inside:avoid'>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 60 90 40" style='width:90px;break-before:avoid;)html"
       u8R"html(break-inside:avoid'>ab<br>ab</p><p rects="220 0 90 40" )html"
       u8R"html(style='width:90px'>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80" class=f style='flex-wrap:wrap'>)html"
       u8R"html(<p rects="0 20 90 40" style='width:90px;break-inside:avoid'>ab<br>ab</p>)html"
       u8R"html(<p rects="0 60 90 40" style='width:90px;break-before:avoid;)html"
       u8R"html(break-inside:avoid'>ab<br>ab</p></div><p rects="110 0 90 60">ab<br>ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 120"><div rects="0 0 90 120 | 110 0 90 40" class=f )html"
       u8R"html(style='flex-wrap:wrap'><p rects="0 0 90 20" style='width:90px'>ab</p>)html"
       u8R"html(<p rects="0 20 90 60" style='width:90px;break-inside:avoid'>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="0 80 90 40" style='width:90px;break-before:avoid;)html"
       u8R"html(break-inside:avoid'>ab<br>ab</p><p rects="110 0 90 40" )html"
       u8R"html(style='width:90px'>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80" class=f style='flex-wrap:wrap'>)html"
       u8R"html(<p rects="0 20 90 40" style='width:90px;break-inside:avoid'>ab<br>ab</p>)html"
       u8R"html(<p rects="0 60 90 40" style='width:90px;break-before:avoid;)html"
       u8R"html(break-inside:avoid'>ab<br>ab</p></div><p rects="110 0 90 60">ab<br>ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: columns before a spanner are as high as absolutely positioned boxes need",
            "[Layout][ColumnLayout][css-multicol-1:column-span][css-break-3:parallel-flows]")
  {
    // A box has an empty part in each column that only what's positioned in it goes on in.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 40 | 110 0 90 0" )html"
       u8R"html(style='position:relative;'><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 20 100 | 115 0 20 80" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div>)html"
       u8R"html(<div rects="0 100 200 20" style='column-span:all'>ab</div>)html"
       u8R"html(<p rects="0 120 90 20 | 110 120 90 20">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 0 | 110 0 90 0" )html"
       u8R"html(style='position:relative;'><div rects="5 0 20 80 | 115 0 20 60" )html"
       u8R"html(style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(</div><div rects="0 80 200 20" style='column-span:all'>ab</div>)html"
       u8R"html(<p rects="0 100 90 20 | 110 100 90 20">ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 140"><div rects="0 0 90 40 | 110 0 90 0" )html"
       u8R"html(style='position:relative;'><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 20 100 | 115 0 20 80" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div>)html"
       u8R"html(<div rects="0 100 200 20" style='column-span:all'>ab</div>)html"
       u8R"html(<p rects="0 120 90 20 | 110 120 90 20">ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 120"><div rects="0 0 90 0 | 110 0 90 0" )html"
       u8R"html(style='position:relative;'><div rects="5 0 20 80 | 115 0 20 60" )html"
       u8R"html(style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(</div><div rects="0 80 200 20" style='column-span:all'>ab</div>)html"
       u8R"html(<p rects="0 100 90 20 | 110 100 90 20">ab<br>ab</p></div>)html"});
  }

  TEST_CASE(
    "ColumnLayout: unbreakable content in absolutely positioned boxes, and those in others and in floats",
    "[Layout][ColumnLayout][css-break-3:parallel-flows]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 20" style='position:relative;'>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><div rects="5 0 0 90" style='position:absolute;left:5px;)html"
       u8R"html(top:0'><div rects="5 0 0 90" style='height:90px;contain:size'></div></div></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 60" style='position:relative;'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><div rects="5 0 20 100" )html"
       u8R"html(style='position:absolute;left:5px;top:0'>ab<div rects="5 20 20 80" )html"
       u8R"html(style='break-inside:avoid'>ab<br>ab<br>ab<br>ab</div></div></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 90"><div rects="0 0 90 20" style='position:relative;'>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><div rects="5 0 0 90" style='position:absolute;left:5px;)html"
       u8R"html(top:0'><div rects="5 0 0 90" style='height:90px;contain:size'></div></div></div>)html"
       u8R"html(</div>)html"});
    // A box has an empty part in each column that only what's positioned in it goes on in.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 40 | 110 0 90 0" )html"
       u8R"html(style='position:relative;'><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 20 100 | 115 0 20 20" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<div rects="5 20 20 70" style='height:70px;contain:size'></div>ab</div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 0 | 110 0 90 0" )html"
       u8R"html(style='position:relative;'><div rects="5 0 0 0 | 115 0 0 0" style='position:absolute;)html"
       u8R"html(left:5px;top:0'><div rects="10 0 20 100 | 120 0 20 40" style='position:absolute;)html"
       u8R"html(left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 40 20 | 110 0 40 0" )html"
       u8R"html(style='float:left;width:40px;position:relative'>ab<div rects="5 0 20 100 | 115 0 20 )html"
       u8R"html(60" style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<b)html"
       u8R"html(r>ab</div></div><p rects="0 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 40 | 110 0 90 0" )html"
       u8R"html(style='position:relative;'><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 0 0 | 115 0 0 0" style='position:absolute;left:5px;top:0'>)html"
       u8R"html(<div rects="10 0 20 100 | 120 0 20 60" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 90"><div rects="0 0 90 40 | 110 0 90 0" )html"
       u8R"html(style='position:relative;'><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 20 90 | 115 0 20 20" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<div rects="5 20 20 70" style='height:70px;contain:size'></div>ab</div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 60 | 110 0 90 0" )html"
       u8R"html(style='position:relative;'><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 20 80 | 115 0 20 80" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<div rects="115 0 20 80" style='break-inside:avoid'>ab<br>ab<br>ab<br>ab</di)html"
       u8R"html(v></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 40 20 | 110 0 40 0" )html"
       u8R"html(style='float:left;width:40px;position:relative'>ab<div rects="5 0 20 80 | 115 0 20 )html"
       u8R"html(80" style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<b)html"
       u8R"html(r>ab</div></div><p rects="0 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 40 | 110 0 90 0" )html"
       u8R"html(style='position:relative;'><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 0 0 | 115 0 0 0" style='position:absolute;left:5px;top:0'>)html"
       u8R"html(<div rects="10 0 20 80 | 120 0 20 80" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div></div>)html"});
    // Balancing has these a little higher than Chrome's.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 0 | 110 0 90 0" )html"
       u8R"html(style='position:relative;'><div rects="5 0 0 0 | 115 0 0 0" style='position:absolute;)html"
       u8R"html(left:5px;top:0'><div rects="10 0 20 80 | 120 0 20 60" style='position:absolute;)html"
       u8R"html(left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: fixed boxes in relatively positioned ones",
            "[Layout][ColumnLayout][css-position-3:fixed-pos]")
  {
    // A box has an empty part in each column that only what's positioned in it goes on in.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='transform:translateX(0)'>)html"
       u8R"html(<div rects="0 55 90 20 | 110 15 90 0" style='position:relative;top:15px'>)html"
       u8R"html(<p rects="0 55 90 20">ab</p><div rects="0 75 20 25 | 110 0 20 80" )html"
       u8R"html(style='position:fixed;'>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html"
       u8R"html(<p rects="0 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='transform:translateX(0)'>)html"
       u8R"html(<div rects="0 55 90 20 | 110 15 90 0" style='position:relative;top:15px'>)html"
       u8R"html(<p rects="0 55 90 20">ab</p><div rects="0 50 20 50 | 110 0 20 60" )html"
       u8R"html(style='position:fixed;top:10px'>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html"
       u8R"html(<p rects="0 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 0 | 220 0 90 0" style='transform:translateX(0)'>)html"
       u8R"html(<div rects="0 75 90 20 | 110 15 90 0 | 220 15 90 0" style='position:relative;)html"
       u8R"html(top:15px'><div rects="0 82 90 20 | 110 22 90 0 | 220 22 90 0" )html"
       u8R"html(style='position:relative;top:7px'><p rects="0 82 90 20">ab</p>)html"
       u8R"html(<div rects="110 2 20 98 | 220 0 20 20" style='position:fixed;)html"
       u8R"html('>ab<br>ab<br>ab<br>ab<br>ab</div></div></div></div><p rects="0 80 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 0 | 110 0 90 0" style='transform:translateX(0)'>)html"
       u8R"html(<div rects="0 50 90 0 | 110 -10 90 0" style='position:relative;top:-10px'>)html"
       u8R"html(<div rects="0 50 20 50 | 110 0 20 40" style='position:fixed;)html"
       u8R"html('>ab<br>ab<br>ab<br>ab</div></div></div><p rects="0 60 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 95"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='transform:translateX(0)'>)html"
       u8R"html(<div rects="0 55 90 20 | 110 15 90 0" style='position:relative;top:15px'>)html"
       u8R"html(<p rects="0 55 90 20">ab</p><div rects="0 75 20 20 | 110 0 20 80" )html"
       u8R"html(style='position:fixed;'>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html"
       u8R"html(<p rects="0 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='transform:translateX(0)'>)html"
       u8R"html(<div rects="0 55 90 20 | 110 15 90 0" style='position:relative;top:15px'>)html"
       u8R"html(<p rects="0 55 90 20">ab</p><div rects="0 50 20 30 | 110 0 20 80" )html"
       u8R"html(style='position:fixed;top:10px'>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html"
       u8R"html(<p rects="0 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 101"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 0" style='transform:translateX(0)'>)html"
       u8R"html(<div rects="0 75 90 20 | 110 15 90 0" style='position:relative;top:15px'>)html"
       u8R"html(<div rects="0 82 90 20 | 110 22 90 0" style='position:relative;top:7px'>)html"
       u8R"html(<p rects="0 82 90 20">ab</p><div rects="110 1 20 100" style='position:fixed;)html"
       u8R"html('>ab<br>ab<br>ab<br>ab<br>ab</div></div></div></div><p rects="0 80 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 70"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 0 | 110 0 90 0" style='transform:translateX(0)'>)html"
       u8R"html(<div rects="0 50 90 0 | 110 -10 90 0" style='position:relative;top:-10px'>)html"
       u8R"html(<div rects="0 50 20 20 | 110 0 20 60" style='position:fixed;)html"
       u8R"html('>ab<br>ab<br>ab<br>ab</div></div></div><p rects="110 0 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: absolutely positioned boxes in what columns can't break or that clips",
            "[Layout][ColumnLayout][css-break-3:monolithic][css-overflow-3:overflow-properties]")
  {
    // A box has an empty part in each column that only what's positioned in it goes on in.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='position:relative;'>)html"
       u8R"html(<span rects="0 40 20 20 | 110 0 20 0" style='display:inline-block'>ab<div rects="5 )html"
       u8R"html(40 20 60 | 115 0 20 60" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></span></div>)html"
       u8R"html(<p rects="0 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 30 | 110 0 90 0" style='position:relative;'>)html"
       u8R"html(<div rects="0 40 90 30 | 110 0 90 0" style='height:30px;)html"
       u8R"html(contain:size'>ab<div rects="5 40 20 60 | 115 0 20 60" style='position:absolute;)html"
       u8R"html(left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html"
       u8R"html(<p rects="0 70 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='position:relative;'>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='overflow:clip;)html"
       u8R"html(height:20px'>ab<div rects="5 40 20 60 | 115 0 20 60" style='position:absolute;)html"
       u8R"html(left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html"
       u8R"html(<p rects="0 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='position:relative;'>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='overflow:clip;height:20px'>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0">ab<div rects="5 50 20 50 | 115 0 20 80" )html"
       u8R"html(style='position:absolute;left:5px;top:10px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(</div></div></div><p rects="0 60 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='position:relative;'>)html"
       u8R"html(<span rects="0 40 20 20 | 110 0 20 0" style='display:inline-block'>ab<div rects="5 )html"
       u8R"html(40 20 40 | 115 0 20 80" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></span></div>)html"
       u8R"html(<p rects="0 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 30 | 110 0 90 0" style='position:relative;'>)html"
       u8R"html(<div rects="0 40 90 30 | 110 0 90 0" style='height:30px;)html"
       u8R"html(contain:size'>ab<div rects="5 40 20 40 | 115 0 20 80" style='position:absolute;)html"
       u8R"html(left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='position:relative;'>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='overflow:clip;)html"
       u8R"html(height:20px'>ab<div rects="5 40 20 40 | 115 0 20 80" style='position:absolute;)html"
       u8R"html(left:5px;top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html"
       u8R"html(<p rects="0 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 90"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='position:relative;'>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='overflow:clip;height:20px'>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0">ab<div rects="5 50 20 40 | 115 0 20 80" )html"
       u8R"html(style='position:absolute;left:5px;top:10px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(</div></div></div><p rects="0 60 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: `column-span` on what doesn't span, with absolutely positioned boxes in it",
            "[Layout][ColumnLayout][css-multicol-1:column-span]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20" style='position:relative;'>)html"
       u8R"html(<div rects="0 40 90 20" style='display:flow-root'>)html"
       u8R"html(<div rects="0 40 90 20" style='column-span:all'>ab<div rects="5 40 20 60" )html"
       u8R"html(style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab</div></div></div></div>)html"
       u8R"html(<p rects="0 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 0" style='position:relative;'>)html"
       u8R"html(<div rects="0 40 20 20" style='float:left'><div rects="0 40 20 20" )html"
       u8R"html(style='column-span:all'>ab<div rects="5 40 20 60" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab</div></div></div></div><p rects="0 40 90 20">ab</p></div>)html"});
    // A box has an empty part in each column that only what's positioned in it goes on in.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='position:relative;'>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='display:flow-root'>)html"
       u8R"html(<div rects="0 40 90 20 | 110 0 90 0" style='column-span:all'>ab<div rects="5 40 20 )html"
       u8R"html(20 | 115 0 20 40" style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab</div>)html"
       u8R"html(</div></div></div><p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 0 | 110 0 90 0" style='position:relative;'>)html"
       u8R"html(<div rects="0 40 20 20 | 110 0 20 0" style='float:left'>)html"
       u8R"html(<div rects="0 40 20 20 | 110 0 20 0" style='column-span:all'>ab<div rects="5 40 20 )html"
       u8R"html(20 | 115 0 20 40" style='position:absolute;left:5px;top:0'>ab<br>ab<br>ab</div>)html"
       u8R"html(</div></div></div><p rects="0 40 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: blocks have cloned borders and padding in every column",
            "[Layout][ColumnLayout][css-break-3:break-decoration]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(100" style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><p rects="0 8 90 80 | 110 8 90 80 | 220 8 90 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="330 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 100 | 220 0 90 80" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><p rects="0 48 90 40 | 110 8 90 80 | 220 8 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(100 | 330 0 90 30" style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><div rects="0 8 90 80 | 110 8 90 80 | 220 8 90 80 | 330 8 90 10" )html"
       u8R"html(style='height:250px;'></div></div><p rects="330 30 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80 | 110 0 90 100 | 220 0 90 60" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><p rects="0 28 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 8 90 80 | 220 8 90 40">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 80 | 110 0 90 100 | 220 0 90 88" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><div rects="0 28 90 60 | 110 8 90 80 | 220 8 90 68" )html"
       u8R"html(style='box-decoration-break:clone;padding:4px 0'>)html"
       u8R"html(<p rects="0 32 90 52 | 110 12 90 72 | 220 12 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div></div>)html"
       u8R"html(<p rects="330 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 100" style='box-decoration-break:clone;border:solid;)html"
       u8R"html(border-width:5px 0;padding:3px 0 7px'><p rects="110 8 90 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab</p></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 60" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><p rects="0 8 90 40">ab<br>ab</p>)html"
       u8R"html(<p rects="110 8 90 40" style='break-before:column'>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(70" style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><p rects="0 18 90 70 | 110 8 90 20" style='margin:10px )html"
       u8R"html(0'>ab<br>ab<br>ab<br>ab</p><p rects="110 38 90 50 | 220 8 90 40" style='margin:10px )html"
       u8R"html(0'>ab<br>ab<br>ab<br>ab</p></div><p rects="220 70 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 80" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><div rects="0 8 90 60" style='break-inside:avoid'>ab<br>ab<br>ab</)html"
       u8R"html(div><div rects="110 8 90 60" style='break-inside:avoid'>ab<br>ab<br>ab</div></div>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 90" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><div rects="0 8 90 60" style='height:60px;contain:size'></div>)html"
       u8R"html(<div rects="110 8 90 70" style='height:70px;contain:size'></div></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(30" style='box-decoration-break:clone;padding:0 0 10px'>)html"
       u8R"html(<p rects="0 0 90 90 | 110 0 90 90 | 220 0 90 20">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>)html"
       u8R"html(ab<br>ab<br>ab</p></div><p rects="220 30 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(30" style='box-decoration-break:clone;padding:10px 0 0'>)html"
       u8R"html(<p rects="0 10 90 90 | 110 10 90 90 | 220 10 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 30 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 5 90 100 | 110 5 90 80" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;position:relative;)html"
       u8R"html(top:5px'><p rects="0 15 90 80 | 110 15 90 60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<)html"
       u8R"html(/p></div><p rects="110 80 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: the heights of boxes with cloned borders",
            "[Layout][ColumnLayout][css-break-3:break-decoration]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 90" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;height:150px'>)html"
       u8R"html(</div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 40 | 220 0 90 0" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;height:100px'>)html"
       u8R"html(<p rects="0 10 90 80 | 110 10 90 90 | 220 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 90" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;)html"
       u8R"html(min-height:150px'></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 80" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 10 90 80 | 110 10 90 60" style='height:140px'>ab</div></div>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 80" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;height:180px;)html"
       u8R"html(box-sizing:border-box'><p rects="0 10 90 80 | 110 10 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 80" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;overflow:clip;)html"
       u8R"html(height:60px'><div rects="0 10 90 90" style='height:300px'></div></div>)html"
       u8R"html(<p rects="0 80 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: balanced columns with cloned borders",
            "[Layout][ColumnLayout][css-break-3:break-decoration][css-multicol-1:cf]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 160"><div rects="0 0 90 160 | 110 0 90 120" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><p rects="0 8 90 140 | 110 8 90 )html"
       u8R"html(100">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 120 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 140"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 100 | 110 0 90 120" style='box-decoration-break:clone;)html"
       u8R"html(border:solid;border-width:5px 0;padding:3px 0 7px'>)html"
       u8R"html(<p rects="0 48 90 80 | 110 8 90 100">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>)html"
       u8R"html(ab</p></div><p rects="110 120 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 165"><div rects="0 0 90 165 | 110 0 90 125" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><div rects="0 8 90 145 | 110 8 90 105" style='height:250px;'>)html"
       u8R"html(</div></div><p rects="110 125 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 115"><div rects="0 0 90 115 | 110 0 90 75" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;height:150px'>)html"
       u8R"html(</div><p rects="110 75 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110"><div rects="0 0 90 110 | 110 0 90 30" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;height:100px'>)html"
       u8R"html(<p rects="0 10 90 90 | 110 10 90 100">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br)html"
       u8R"html(>ab</p></div><p rects="110 30 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 140"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 120 | 110 0 90 100" style='box-decoration-break:clone;)html"
       u8R"html(border:solid;border-width:5px 0;padding:3px 0 7px'>)html"
       u8R"html(<p rects="0 28 90 60">ab<br>ab<br>ab</p><p rects="0 88 90 40 | 110 8 90 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 100 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 128"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 90 108 | 110 0 90 108" style='box-decoration-break:clone;)html"
       u8R"html(border:solid;border-width:5px 0;padding:3px 0 7px'>)html"
       u8R"html(<div rects="0 28 90 88 | 110 8 90 88" style='box-decoration-break:clone;)html"
       u8R"html(padding:4px 0'><p rects="0 32 90 80 | 110 12 90 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div></div>)html"
       u8R"html(<p rects="110 108 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 120"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 40 | 110 0 90 80" style='box-decoration-break:clone;border:solid;)html"
       u8R"html(border-width:5px 0;padding:3px 0 7px'><p rects="0 88 90 20 | 110 8 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab</p></div><p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 80 | 110 0 90 60" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><p rects="0 8 90 40">ab<br>ab</p>)html"
       u8R"html(<p rects="110 8 90 40" style='break-before:column'>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 130"><div rects="0 0 90 130 | 110 0 90 110" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><p rects="0 18 90 80" style='margin:10px )html"
       u8R"html(0'>ab<br>ab<br>ab<br>ab</p><p rects="110 8 90 80" style='margin:10px )html"
       u8R"html(0'>ab<br>ab<br>ab<br>ab</p></div><p rects="110 110 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 80" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><div rects="0 8 90 60" style='break-inside:avoid'>ab<br>ab<br>ab</)html"
       u8R"html(div><div rects="110 8 90 60" style='break-inside:avoid'>ab<br>ab<br>ab</div></div>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 120"><div rects="0 0 90 120 | 110 0 90 80" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><div rects="0 8 90 100 | 110 8 90 60" class=f>)html"
       u8R"html(<p rects="0 8 20 100 | 110 8 20 60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="20 8 20 100 | 130 8 20 60">ab</p></div></div>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 60" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><div rects="0 8 20 80 | 110 8 20 80" style='float:left;)html"
       u8R"html(width:20px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 8 90 80 | 110 8 90 40">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 60" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><div style='position:relative' rects="0 8 90 80 | 110 8 90 40">)html"
       u8R"html(<div rects="30 8 20 92 | 140 0 20 80" style='position:absolute;top:0;)html"
       u8R"html(left:30px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 8 90 80 | 110 8 90 40">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110"><div rects="0 0 90 110 | 110 0 90 90" class=f )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0'>)html"
       u8R"html(<p rects="0 5 20 100 | 110 5 20 80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>a)html"
       u8R"html(b</p><p rects="20 5 20 100 | 130 5 20 80">ab</p></div><p rects="110 90 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 130"><div rects="0 0 90 130 | 110 0 90 90" class=g )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0'>)html"
       u8R"html(<p rects="0 5 90 120">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 5 90 80">ab<br>ab<br>ab<br>ab</p></div><p rects="110 90 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 110"><div rects="0 0 90 110 | 110 0 90 70" class=f>)html"
       u8R"html(<div rects="0 0 20 110 | 110 0 20 70" style='box-decoration-break:clone;border:solid;)html"
       u8R"html(border-width:5px 0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="20 0 20 110 | 130 0 20 70">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 70 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 20 90 | 110 0 20 90" style='float:left;box-decoration-break:clone;)html"
       u8R"html(border:solid;border-width:5px 0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 20 90 90 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110"><div rects="0 0 90 110 | 110 0 90 90" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><div rects="0 8 90 60" style='height:60px;contain:size'></div>)html"
       u8R"html(<div rects="110 8 90 70" style='height:70px;contain:size'></div></div>)html"
       u8R"html(<p rects="110 90 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110"><div rects="0 0 90 110 | 110 0 90 90" )html"
       u8R"html(style='box-decoration-break:clone;padding:0 0 10px'>)html"
       u8R"html(<p rects="0 0 90 100 | 110 0 90 80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>a)html"
       u8R"html(b</p></div><p rects="110 90 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110"><div rects="0 0 90 110 | 110 0 90 90" )html"
       u8R"html(style='box-decoration-break:clone;padding:10px 0 0'>)html"
       u8R"html(<p rects="0 10 90 100 | 110 10 90 80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br)html"
       u8R"html(>ab</p></div><p rects="110 90 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 115"><div rects="0 0 90 115 | 110 0 90 75" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;)html"
       u8R"html(min-height:150px'></div><p rects="110 75 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: floats, items and positioned boxes in boxes with cloned borders",
            "[Layout][ColumnLayout][css-break-3:break-decoration]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><div rects="0 8 90 80 | 110 8 90 80" class=f>)html"
       u8R"html(<p rects="0 8 20 80 | 110 8 20 80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="20 8 20 80 | 130 8 20 80">ab</p></div></div><p rects="220 0 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 60" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><div rects="0 8 20 80 | 110 8 20 80" style='float:left;)html"
       u8R"html(width:20px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 8 90 80 | 110 8 90 40">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 60" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;)html"
       u8R"html(padding:3px 0 7px'><div style='position:relative' rects="0 8 90 80 | 110 8 90 40">)html"
       u8R"html(<div rects="30 8 20 92 | 140 0 20 80" style='position:absolute;top:0;)html"
       u8R"html(left:30px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 8 90 80 | 110 8 90 40">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div></div>)html"
       u8R"html(<p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 80" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 10 90 80 | 110 10 90 60" class=f style='height:140px'>)html"
       u8R"html(<p rects="0 10 20 80 | 110 10 20 60">ab</p></div></div>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 90" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 10 90 80 | 110 10 90 70" class=g>)html"
       u8R"html(<p rects="0 10 90 60">ab<br>ab<br>ab</p><div rects="0 70 90 20 | 110 10 90 70" )html"
       u8R"html(style='height:90px'></div></div></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<table rects="0 10 20 80 | 110 10 20 80"><tr rects="0 10 20 80 | 110 10 20 60">)html"
       u8R"html(<td rects="0 10 20 80 | 110 10 20 60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<tr )html"
       u8R"html(rects="110 70 20 20"><td rects="110 70 20 20">ab</table></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 5 90 100 | 110 5 90 80" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;position:relative;)html"
       u8R"html(top:5px'><p rects="0 15 90 80 | 110 15 90 60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<)html"
       u8R"html(/p></div><p rects="110 80 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: flex containers, grids and items with cloned borders",
            "[Layout][ColumnLayout][css-break-3:break-decoration]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(30" class=f style='box-decoration-break:clone;border:solid;border-width:5px 0'>)html"
       u8R"html(<p rects="0 5 20 90 | 110 5 20 90 | 220 5 20 20">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>)html"
       u8R"html(ab<br>ab<br>ab</p><p rects="20 5 20 90 | 130 5 20 90 | 240 5 20 20">ab</p></div>)html"
       u8R"html(<p rects="220 30 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(50" class=g style='box-decoration-break:clone;border:solid;border-width:5px 0'>)html"
       u8R"html(<p rects="0 5 90 90 | 110 5 90 40">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 45 90 50 | 220 5 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 90" class=f>)html"
       u8R"html(<div rects="0 0 20 100 | 110 0 20 90" style='box-decoration-break:clone;border:solid;)html"
       u8R"html(border-width:5px 0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="20 0 20 100 | 130 0 20 90">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 20">ab</p>)html"
       u8R"html(<div rects="0 20 20 80 | 110 0 20 100 | 220 0 20 30" style='float:left;)html"
       u8R"html(box-decoration-break:clone;border:solid;border-width:5px )html"
       u8R"html(0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 20 90 80 | 110 0 90 60">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 4; column-gap: 0; column-fill: auto; width: 100px; height: 100px;)html"
      u8R"html( line-height: 20px } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 100 100"><div rects="0 0 25 100 | 25 0 25 100 | 50 0 25 100 )html"
       u8R"html(| 75 0 25 100" style='display:flex;border:solid;border-width:10px 0;)html"
       u8R"html(box-decoration-break:clone;height:320px'><div rects="0 10 5 80 | 25 10 5 80 | 50 10 )html"
       u8R"html(5 80 | 75 10 5 80" style="width:5px"></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 100 100"><div rects="0 0 25 100 | 25 0 25 100 | 50 0 25 100 )html"
       u8R"html(| 75 0 25 100" style='display:flex;border:solid;border-width:10px 0;)html"
       u8R"html(box-decoration-break:clone;height:320px;align-items:flex-start'>)html"
       u8R"html(<div rects="0 10 5 20" style="width:5px;height:20px"></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 100 100"><div rects="0 0 25 100 | 25 0 25 100 | 50 0 25 100 )html"
       u8R"html(| 75 0 25 100" style='display:flex;border:solid;border-width:10px 0;)html"
       u8R"html(box-decoration-break:clone;height:320px'></div></div>)html",
       u8R"html(<div class=c rects="0 0 100 100"><div rects="0 0 25 100 | 25 0 25 100 | 50 0 25 100 )html"
       u8R"html(| 75 0 25 100" style='display:flex;border:solid;border-width:10px 0;)html"
       u8R"html(box-decoration-break:clone;height:320px;flex-direction:column'>)html"
       u8R"html(<div rects="0 10 25 80 | 25 10 25 80 | 50 10 25 80 | 75 10 25 80" style="flex:1">)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 100 100"><div rects="0 0 25 100 | 25 0 25 100 | 50 0 25 100 )html"
       u8R"html(| 75 0 25 100" style='display:flex;border:solid;border-width:10px 0;)html"
       u8R"html(box-decoration-break:clone;min-height:320px'><div rects="0 10 5 80 | 25 10 5 80 | 50 )html"
       u8R"html(10 5 80 | 75 10 5 80" style="width:5px"></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 100 100"><div rects="0 0 25 100 | 25 0 25 100 | 50 0 25 100 )html"
       u8R"html(| 75 0 25 100" style='display:flex;border:solid;border-width:10px 0;)html"
       u8R"html(box-decoration-break:clone;height:320px;flex-wrap:wrap'>)html"
       u8R"html(<div rects="0 10 5 80 | 25 10 5 80 | 50 10 5 80 | 75 10 5 80" style="width:5px">)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div class=c rects="0 0 100 100"><div rects="0 0 25 100 | 25 0 25 100 | 50 0 25 100 )html"
       u8R"html(| 75 0 25 100" style='display:grid;border:solid;border-width:10px 0;)html"
       u8R"html(box-decoration-break:clone;height:320px'><div rects="0 10 5 80 | 25 10 5 80 | 50 10 )html"
       u8R"html(5 80 | 75 10 5 80" style="width:5px"></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 100 100"><div rects="0 0 25 100 | 25 0 25 100 | 50 0 25 100 )html"
       u8R"html(| 75 0 25 100" style='display:block;border:solid;border-width:10px 0;)html"
       u8R"html(box-decoration-break:clone;height:320px'><div rects="0 10 25 80 | 25 10 25 80 | 50 )html"
       u8R"html(10 25 80 | 75 10 25 80" style="height:100%"></div></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: fieldsets and tables with cloned borders",
            "[Layout][ColumnLayout][css-break-3:break-decoration]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><fieldset rects="0 0 90 100 | 110 0 90 100 | 220 0 )html"
       u8R"html(90 54" style='margin:0;padding:2px;border:5px solid;box-decoration-break:clone'>)html"
       u8R"html(<legend rects="7 0 24 20">ab</legend><p rects="7 22 76 71 | 117 7 76 86 | 227 7 76 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></fieldset></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 20 100 | 110 0 20 100" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;)html"
       u8R"html(border-spacing:0'><tr rects="0 10 20 80 | 110 10 20 80">)html"
       u8R"html(<td rects="0 10 20 80 | 110 10 20 80" style='padding:0'>ab<br>ab<br>ab<br>ab<br>ab<br)html"
       u8R"html(>ab<br>ab<br>ab</table><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 20 100 | 110 0 20 100" )html"
       u8R"html(style='border-spacing:0'><tr rects="0 0 20 100 | 110 0 20 100">)html"
       u8R"html(<td rects="0 0 20 100 | 110 0 20 100" style='padding:0;box-decoration-break:clone;)html"
       u8R"html(border:solid;border-width:10px 0;'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</tabl)html"
       u8R"html(e><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 20 100 | 110 0 20 100" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;)html"
       u8R"html(border-spacing:0'><caption rects="0 0 20 20">ab<tr rects="0 30 20 60 | 110 10 20 )html"
       u8R"html(80"><td rects="0 30 20 60 | 110 10 20 80" style='padding:0'>ab<br>ab<br>ab<br>ab<br>a)html"
       u8R"html(b<br>ab<br>ab</table><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 20 100 | 110 0 20 80" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;)html"
       u8R"html(border-spacing:0'><caption rects="110 60 20 20" style='caption-side:bottom'>ab<tr )html"
       u8R"html(rects="0 10 20 80 | 110 10 20 40"><td rects="0 10 20 80 | 110 10 20 40" )html"
       u8R"html(style='padding:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</table>)html"
       u8R"html(<p rects="110 80 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 120"><table rects="0 0 20 120 | 110 0 20 80" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;)html"
       u8R"html(border-spacing:0'><tr rects="0 10 20 100 | 110 10 20 60">)html"
       u8R"html(<td rects="0 10 20 100 | 110 10 20 60" style='padding:0'>ab<br>ab<br>ab<br>ab<br>ab<b)html"
       u8R"html(r>ab<br>ab<br>ab</table><p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 120"><table rects="0 0 20 120 | 110 0 20 80" )html"
       u8R"html(style='border-spacing:0'><tr rects="0 0 20 120 | 110 0 20 80">)html"
       u8R"html(<td rects="0 0 20 120 | 110 0 20 80" style='padding:0;box-decoration-break:clone;)html"
       u8R"html(border:solid;border-width:10px 0;'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</tabl)html"
       u8R"html(e><p rects="110 80 90 20">ab</p></div>)html"});
    // Rows are as wide as the table's content box, spacing and all.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><table rects="0 0 28 100 | 110 0 28 84" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;)html"
       u8R"html(border-spacing:4px'><tr rects="0 14 28 60"><td rects="4 14 20 60" )html"
       u8R"html(style='padding:0'>ab<br>ab<br>ab<tr rects="110 10 28 60">)html"
       u8R"html(<td rects="114 10 20 60" style='padding:0'>ab<br>ab<br>ab</table>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: content that overflows a box with cloned borders",
            "[Layout][ColumnLayout][css-break-3:break-decoration]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 140" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 10 90 120" style='height:120px;contain:size'></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 140 | 220 0 90 )html"
       u8R"html(40" style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<p rects="0 10 90 20">ab</p><div rects="110 10 90 120" style='height:120px;)html"
       u8R"html(contain:size'></div><p rects="220 10 90 20">ab</p></div>)html"
       u8R"html(<p rects="220 40 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 160"><div rects="0 0 90 160 | 110 0 90 40" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<p rects="0 10 90 20">ab</p><div rects="0 30 90 120" style='height:120px;)html"
       u8R"html(contain:size'></div><p rects="110 10 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 40 90 20">ab</p></div>)html"});
    // Balancing leaves this higher than Chrome's.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 140"><div rects="0 0 90 140" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 10 90 120" style='height:120px;contain:size'></div></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: rows and positioned boxes that balancing goes by",
            "[Layout][ColumnLayout][css-multicol-1:cf][css-break-3:parallel-flows]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 60">ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 60 90 20 | 110 0 90 50" class=g><p rects="0 60 90 20 | 110 0 90 20" )html"
       u8R"html(style='margin-bottom:10px'>ab<br>ab</p><p rects="110 30 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 50 90 20">ab</p></div>)html"});
    // One whose containing block goes on after a spanner does too, but balancing doesn't count it, as
    // Chrome's does.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 110"><p rects="0 0 90 60 | 110 0 90 )html"
       u8R"html(40">ab<br>ab<br>ab<br>ab<br>ab</p><div rects="0 60 200 10" style='column-span:all;)html"
       u8R"html(height:10px'></div><div rects="110 60 90 0 | 0 70 90 40 | 110 70 90 20" )html"
       u8R"html(style='position:relative'><div rects="130 0 20 40 | 20 70 20 20" style='position:absolute;)html"
       u8R"html(left:20px;bottom:100%'><p rects="130 0 20 20">ab</p>)html"
       u8R"html(<p rects="20 70 20 20" style='break-before:column'>ab</p></div>)html"
       u8R"html(<p rects="0 70 90 40 | 110 70 90 20">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 90 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div rects="0 0 90 40 | 110 0 90 20 | 0 60 90 20 | )html"
       u8R"html(110 60 90 20 | 220 60 90 0 | 330 60 90 0 | 440 60 90 0" style='position:relative'><p rects="0 0 90 40 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab</p><div rects="0 40 200 20" style='column-span:all;'>ab</div>)html"
       u8R"html(<p rects="0 60 90 20 | 110 60 90 20">ab<br>ab</p>)html"
       u8R"html(<div rects="5 0 20 40 | 115 0 20 20 | 5 60 20 20 | 115 60 20 20 | 225 60 20 20 | 335 60 20 20 | 445 60 20 20" style='position:absolute;left:5px;)html"
       u8R"html(top:0'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: cloned borders that leave a column little or no room",
            "[Layout][ColumnLayout][css-break-3:break-decoration]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 120 | 110 0 90 120 | 220 0 90 )html"
       u8R"html(120" style='box-decoration-break:clone;border:solid;border-width:50px 0'>)html"
       u8R"html(<p rects="0 50 90 20 | 110 50 90 20 | 220 50 90 20">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="330 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 121 | 110 0 90 121 | 220 0 90 )html"
       u8R"html(121" style='box-decoration-break:clone;border:solid;border-width:60px 0'>)html"
       u8R"html(<div rects="0 60 90 1 | 110 60 90 1 | 220 60 90 1" style='height:3px'></div></div>)html"
       u8R"html(<p rects="330 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 121 | 110 0 90 121 | 220 0 90 )html"
       u8R"html(121 | 330 0 90 121 | 440 0 90 121 | 550 0 90 121 | 660 0 90 121 | 770 0 90 121 | 880 )html"
       u8R"html(0 90 121 | 990 0 90 121 | 1100 0 90 121 | 1210 0 90 121 | 1320 0 90 121 | 1430 0 90 )html"
       u8R"html(121 | 1540 0 90 121 | 1650 0 90 121 | 1760 0 90 121 | 1870 0 90 121 | 1980 0 90 121 )html"
       u8R"html(| 2090 0 90 121 | 2200 0 90 121 | 2310 0 90 121 | 2420 0 90 121 | 2530 0 90 121 | )html"
       u8R"html(2640 0 90 121 | 2750 0 90 121 | 2860 0 90 121 | 2970 0 90 121 | 3080 0 90 121 | 3190 )html"
       u8R"html(0 90 121 | 3300 0 90 121 | 3410 0 90 121 | 3520 0 90 121 | 3630 0 90 121 | 3740 0 90 )html"
       u8R"html(121 | 3850 0 90 121 | 3960 0 90 121 | 4070 0 90 121 | 4180 0 90 121 | 4290 0 90 121 )html"
       u8R"html(| 4400 0 90 121 | 4510 0 90 121 | 4620 0 90 121 | 4730 0 90 121 | 4840 0 90 121 | )html"
       u8R"html(4950 0 90 121 | 5060 0 90 121 | 5170 0 90 121 | 5280 0 90 121 | 5390 0 90 121 | 5500 )html"
       u8R"html(0 90 121 | 5610 0 90 121 | 5720 0 90 121 | 5830 0 90 121 | 5940 0 90 121 | 6050 0 90 )html"
       u8R"html(121 | 6160 0 90 121 | 6270 0 90 121 | 6380 0 90 121 | 6490 0 90 121 | 6600 0 90 121 )html"
       u8R"html(| 6710 0 90 121 | 6820 0 90 121 | 6930 0 90 121 | 7040 0 90 121 | 7150 0 90 121 | )html"
       u8R"html(7260 0 90 121 | 7370 0 90 121 | 7480 0 90 121 | 7590 0 90 121 | 7700 0 90 121 | 7810 )html"
       u8R"html(0 90 121 | 7920 0 90 121 | 8030 0 90 121 | 8140 0 90 121 | 8250 0 90 121 | 8360 0 90 )html"
       u8R"html(121 | 8470 0 90 121 | 8580 0 90 121 | 8690 0 90 121 | 8800 0 90 121 | 8910 0 90 121 )html"
       u8R"html(| 9020 0 90 121 | 9130 0 90 121 | 9240 0 90 121 | 9350 0 90 121 | 9460 0 90 121 | )html"
       u8R"html(9570 0 90 121 | 9680 0 90 121 | 9790 0 90 121 | 9900 0 90 121 | 10010 0 90 121 | )html"
       u8R"html(10120 0 90 121 | 10230 0 90 121 | 10340 0 90 121 | 10450 0 90 121 | 10560 0 90 121 | )html"
       u8R"html(10670 0 90 121 | 10780 0 90 121 | 10890 0 90 121 | 11000 0 90 121 | 11110 0 90 121 | )html"
       u8R"html(11220 0 90 121 | 11330 0 90 121 | 11440 0 90 121 | 11550 0 90 121 | 11660 0 90 121 | )html"
       u8R"html(11770 0 90 121 | 11880 0 90 121 | 11990 0 90 121 | 12100 0 90 121 | 12210 0 90 121 | )html"
       u8R"html(12320 0 90 121 | 12430 0 90 121 | 12540 0 90 121 | 12650 0 90 121 | 12760 0 90 121 | )html"
       u8R"html(12870 0 90 121 | 12980 0 90 121 | 13090 0 90 121 | 13200 0 90 121 | 13310 0 90 121 | )html"
       u8R"html(13420 0 90 121 | 13530 0 90 121 | 13640 0 90 121 | 13750 0 90 121 | 13860 0 90 121 | )html"
       u8R"html(13970 0 90 121 | 14080 0 90 121 | 14190 0 90 121 | 14300 0 90 121 | 14410 0 90 121 | )html"
       u8R"html(14520 0 90 121 | 14630 0 90 121 | 14740 0 90 121 | 14850 0 90 121 | 14960 0 90 121 | )html"
       u8R"html(15070 0 90 121 | 15180 0 90 121 | 15290 0 90 121 | 15400 0 90 121 | 15510 0 90 121 | )html"
       u8R"html(15620 0 90 121 | 15730 0 90 121 | 15840 0 90 121 | 15950 0 90 121 | 16060 0 90 121 | )html"
       u8R"html(16170 0 90 121 | 16280 0 90 121 | 16390 0 90 121" style='box-decoration-break:clone;)html"
       u8R"html(border:solid;border-width:60px 0'><div rects="0 60 90 1 | 110 60 90 1 | 220 60 90 1 )html"
       u8R"html(| 330 60 90 1 | 440 60 90 1 | 550 60 90 1 | 660 60 90 1 | 770 60 90 1 | 880 60 90 1 )html"
       u8R"html(| 990 60 90 1 | 1100 60 90 1 | 1210 60 90 1 | 1320 60 90 1 | 1430 60 90 1 | 1540 60 )html"
       u8R"html(90 1 | 1650 60 90 1 | 1760 60 90 1 | 1870 60 90 1 | 1980 60 90 1 | 2090 60 90 1 | )html"
       u8R"html(2200 60 90 1 | 2310 60 90 1 | 2420 60 90 1 | 2530 60 90 1 | 2640 60 90 1 | 2750 60 )html"
       u8R"html(90 1 | 2860 60 90 1 | 2970 60 90 1 | 3080 60 90 1 | 3190 60 90 1 | 3300 60 90 1 | )html"
       u8R"html(3410 60 90 1 | 3520 60 90 1 | 3630 60 90 1 | 3740 60 90 1 | 3850 60 90 1 | 3960 60 )html"
       u8R"html(90 1 | 4070 60 90 1 | 4180 60 90 1 | 4290 60 90 1 | 4400 60 90 1 | 4510 60 90 1 | )html"
       u8R"html(4620 60 90 1 | 4730 60 90 1 | 4840 60 90 1 | 4950 60 90 1 | 5060 60 90 1 | 5170 60 )html"
       u8R"html(90 1 | 5280 60 90 1 | 5390 60 90 1 | 5500 60 90 1 | 5610 60 90 1 | 5720 60 90 1 | )html"
       u8R"html(5830 60 90 1 | 5940 60 90 1 | 6050 60 90 1 | 6160 60 90 1 | 6270 60 90 1 | 6380 60 )html"
       u8R"html(90 1 | 6490 60 90 1 | 6600 60 90 1 | 6710 60 90 1 | 6820 60 90 1 | 6930 60 90 1 | )html"
       u8R"html(7040 60 90 1 | 7150 60 90 1 | 7260 60 90 1 | 7370 60 90 1 | 7480 60 90 1 | 7590 60 )html"
       u8R"html(90 1 | 7700 60 90 1 | 7810 60 90 1 | 7920 60 90 1 | 8030 60 90 1 | 8140 60 90 1 | )html"
       u8R"html(8250 60 90 1 | 8360 60 90 1 | 8470 60 90 1 | 8580 60 90 1 | 8690 60 90 1 | 8800 60 )html"
       u8R"html(90 1 | 8910 60 90 1 | 9020 60 90 1 | 9130 60 90 1 | 9240 60 90 1 | 9350 60 90 1 | )html"
       u8R"html(9460 60 90 1 | 9570 60 90 1 | 9680 60 90 1 | 9790 60 90 1 | 9900 60 90 1 | 10010 60 )html"
       u8R"html(90 1 | 10120 60 90 1 | 10230 60 90 1 | 10340 60 90 1 | 10450 60 90 1 | 10560 60 90 1 )html"
       u8R"html(| 10670 60 90 1 | 10780 60 90 1 | 10890 60 90 1 | 11000 60 90 1 | 11110 60 90 1 | )html"
       u8R"html(11220 60 90 1 | 11330 60 90 1 | 11440 60 90 1 | 11550 60 90 1 | 11660 60 90 1 | )html"
       u8R"html(11770 60 90 1 | 11880 60 90 1 | 11990 60 90 1 | 12100 60 90 1 | 12210 60 90 1 | )html"
       u8R"html(12320 60 90 1 | 12430 60 90 1 | 12540 60 90 1 | 12650 60 90 1 | 12760 60 90 1 | )html"
       u8R"html(12870 60 90 1 | 12980 60 90 1 | 13090 60 90 1 | 13200 60 90 1 | 13310 60 90 1 | )html"
       u8R"html(13420 60 90 1 | 13530 60 90 1 | 13640 60 90 1 | 13750 60 90 1 | 13860 60 90 1 | )html"
       u8R"html(13970 60 90 1 | 14080 60 90 1 | 14190 60 90 1 | 14300 60 90 1 | 14410 60 90 1 | )html"
       u8R"html(14520 60 90 1 | 14630 60 90 1 | 14740 60 90 1 | 14850 60 90 1 | 14960 60 90 1 | )html"
       u8R"html(15070 60 90 1 | 15180 60 90 1 | 15290 60 90 1 | 15400 60 90 1 | 15510 60 90 1 | )html"
       u8R"html(15620 60 90 1 | 15730 60 90 1 | 15840 60 90 1 | 15950 60 90 1 | 16060 60 90 1 | )html"
       u8R"html(16170 60 90 1 | 16280 60 90 1 | 16390 60 90 1" style='height:150px'></div></div>)html"
       u8R"html(<p rects="16500 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 114 | 110 0 90 114 | 220 0 90 )html"
       u8R"html(114" style='box-decoration-break:clone;border:solid;border-width:47px 0'>)html"
       u8R"html(<p rects="0 47 90 20 | 110 47 90 20 | 220 47 90 20">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="330 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 140 | 110 0 90 140" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:60px 0'>)html"
       u8R"html(<p rects="0 60 90 20">ab</p><p rects="110 60 90 20">ab</p></div>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 140"><div rects="0 0 90 140 | 110 0 90 120" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:50px 0'>)html"
       u8R"html(<p rects="0 50 90 40 | 110 50 90 20">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 120 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 123"><div rects="0 0 90 123" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:60px 0'>)html"
       u8R"html(<div rects="0 60 90 3" style='height:3px'></div></div><p rects="110 0 90 20">ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 210"><div rects="0 0 90 210 | 110 0 90 180" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:60px 0'>)html"
       u8R"html(<div rects="0 60 90 90 | 110 60 90 60" style='height:150px'></div></div>)html"
       u8R"html(<p rects="110 180 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 134"><div rects="0 0 90 134 | 110 0 90 114" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:47px 0'>)html"
       u8R"html(<p rects="0 47 90 40 | 110 47 90 20">ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 114 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 280"><div rects="0 0 90 280" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:120px 0'>)html"
       u8R"html(<p rects="0 120 90 40">ab<br>ab</p></div><p rects="110 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 160"><div rects="0 0 90 160" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:60px 0'>)html"
       u8R"html(<p rects="0 60 90 20">ab</p><p rects="0 80 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(body { margin: 0 } .multicol { column-width: 100px; inline-size: 300px; block-size: 0;)html"
      u8R"html( } .child { color: green; inline-size: 100px; block-size: 2px;)html"
      u8R"html( border: 5px solid green; box-decoration-break: clone; })html",
      {u8R"html(<div rects="0 0 300 0" class="multicol"> <div rects="0 0 110 11 | 155 0 110 11" )html"
       u8R"html(class="child"></div> </div>)html"});
    // Borders higher than a column on their own have their content start further on than Chrome's.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 241 | 110 0 90 241 | 220 0 90 )html"
       u8R"html(241 | 330 0 90 200" style='box-decoration-break:clone;border:solid;)html"
       u8R"html(border-width:120px 0'><div rects="110 99 90 1 | 220 120 90 0 | 330 120 90 0" )html"
       u8R"html(style='height:3px'></div></div><p rects="440 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 230.5"><div rects="0 0 90 241 | 110 0 90 241 | 220 0 90 )html"
       u8R"html(241" style='box-decoration-break:clone;border:solid;border-width:120px 0'>)html"
       u8R"html(<div rects="0 120 90 1 | 110 120 90 1 | 220 120 90 1" style='height:3px'></div>)html"
       u8R"html(</div><p rects="330 0 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: boxes with cloned borders that start low in a column",
            "[Layout][ColumnLayout][css-break-3:break-decoration]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 100" style='box-decoration-break:clone;)html"
       u8R"html(border:solid;border-width:10px 0;'><p rects="0 50 90 40 | 110 10 90 )html"
       u8R"html(80">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 60 | 110 0 90 100 | 220 0 90 50" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 50 90 40 | 110 10 90 80 | 220 10 90 30" style='height:150px'></div>)html"
       u8R"html(</div><p rects="220 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="110 0 90 90" style='box-decoration-break:clone;border:solid;)html"
       u8R"html(border-width:10px 0;'><div rects="110 10 90 30" style='height:30px'></div>)html"
       u8R"html(<p rects="110 40 90 40">ab<br>ab</p></div><p rects="220 0 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 120"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 80 | 110 0 90 80" style='box-decoration-break:clone;border:solid;)html"
       u8R"html(border-width:10px 0;'><p rects="0 50 90 60 | 110 10 90 )html"
       u8R"html(60">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div><p rects="110 80 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 135"><p rects="0 0 90 40">ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 90 95 | 110 0 90 95" style='box-decoration-break:clone;border:solid;)html"
       u8R"html(border-width:10px 0;'><div rects="0 50 90 75 | 110 10 90 75" style='height:150px'>)html"
       u8R"html(</div></div><p rects="110 95 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110"><p rects="0 0 90 80">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 80 90 30 | 110 0 90 80" style='box-decoration-break:clone;border:solid;)html"
       u8R"html(border-width:10px 0;'><div rects="0 90 90 10 | 110 10 90 20" style='height:30px'>)html"
       u8R"html(</div><p rects="110 30 90 40">ab<br>ab</p></div><p rects="110 80 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: what boxes with cloned borders hold",
            "[Layout][ColumnLayout][css-break-3:break-decoration]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 100px; column-fill: auto } p { margin: 0 } .f { display: flex } )html"
      u8R"html(.k { display: flex; flex-direction: column } .g { display: grid } table { )html"
      u8R"html(border-spacing: 0 } td, th { padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(40" style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div style='position:relative' rects="0 10 90 0">)html"
       u8R"html(<div rects="30 10 20 40" style='position:absolute;left:30px'>ab<br>ab</div></div>)html"
       u8R"html(<p rects="0 10 90 80 | 110 10 90 80 | 220 10 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="220 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(40" style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<p rects="0 10 90 40">ab<br>ab</p><div style='position:relative' rects="0 50 90 40 | )html"
       u8R"html(110 10 90 80 | 220 10 90 20"><div rects="30 50 20 50 | 140 0 20 100" )html"
       u8R"html(style='position:absolute;left:30px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 50 90 40 | 110 10 90 80 | 220 10 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div></div>)html"
       u8R"html(<p rects="220 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 60" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 10 90 75" style='height:75px;contain:size'></div>)html"
       u8R"html(<p rects="110 10 90 40">ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 110 | 110 0 90 60" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 10 90 90" style='height:90px;contain:size'></div>)html"
       u8R"html(<p rects="110 10 90 40">ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(60" style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 10 90 80 | 110 10 90 80 | 220 10 90 40" class=f )html"
       u8R"html(style='flex-direction:column;height:200px'><p rects="0 10 90 80 | 110 10 90 20" )html"
       u8R"html(style='flex:1'>ab</p><p rects="110 30 90 60 | 220 10 90 40" style='flex:1'>ab</p>)html"
       u8R"html(</div></div><p rects="220 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(50" style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 10 90 80 | 110 10 90 80 | 220 10 90 10" class=f )html"
       u8R"html(style='flex-direction:column;min-height:170px;justify-content:space-between'>)html"
       u8R"html(<p rects="0 10 90 20">ab</p><p rects="110 10 90 20">ab</p></div>)html"
       u8R"html(<p rects="220 20 90 20">ab</p></div><p rects="220 50 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 100 | 110 0 90 100 | 220 0 90 )html"
       u8R"html(60" style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 10 90 80 | 110 10 90 80 | 220 10 90 40" class=g style='height:200px;)html"
       u8R"html(align-content:space-between'><p rects="0 10 90 20">ab</p>)html"
       u8R"html(<p rects="110 10 90 20">ab</p></div></div><p rects="220 60 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 120"><div rects="0 0 90 120 | 110 0 90 100" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div style='position:relative' rects="0 10 90 0">)html"
       u8R"html(<div rects="30 10 20 40" style='position:absolute;left:30px'>ab<br>ab</div></div>)html"
       u8R"html(<p rects="0 10 90 100 | 110 10 90 80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br)html"
       u8R"html(>ab</p></div><p rects="110 100 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 120"><div rects="0 0 90 120 | 110 0 90 100" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<p rects="0 10 90 40">ab<br>ab</p><div style='position:relative' rects="0 50 90 60 | )html"
       u8R"html(110 10 90 80"><div rects="30 50 20 70 | 140 0 20 80" style='position:absolute;)html"
       u8R"html(left:30px'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 50 90 60 | 110 10 90 80">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div></div><p rects="110 100 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 140"><div rects="0 0 90 140 | 110 0 90 100" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 10 90 120 | 110 10 90 80" class=f style='flex-direction:column;)html"
       u8R"html(height:200px'><p rects="0 10 90 100" style='flex:1'>ab</p>)html"
       u8R"html(<p rects="0 110 90 20 | 110 10 90 80" style='flex:1'>ab</p></div></div>)html"
       u8R"html(<p rects="110 100 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 135"><div rects="0 0 90 135 | 110 0 90 95" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 10 90 115 | 110 10 90 55" class=f style='flex-direction:column;)html"
       u8R"html(min-height:170px;justify-content:space-between'><p rects="0 10 90 20">ab</p>)html"
       u8R"html(<p rects="110 10 90 20">ab</p></div><p rects="110 65 90 20">ab</p></div>)html"
       u8R"html(<p rects="110 95 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 140"><div rects="0 0 90 140 | 110 0 90 100" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 10 90 120 | 110 10 90 80" class=g style='height:200px;)html"
       u8R"html(align-content:space-between'><p rects="0 10 90 20">ab</p>)html"
       u8R"html(<p rects="110 10 90 20">ab</p></div></div><p rects="110 100 90 20">ab</p></div>)html"});
    // Balancing leaves these higher than Chrome's.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; } p { margin: 0 } .f { display: flex } .k { display: flex;)html"
      u8R"html( flex-direction: column } .g { display: grid } table { border-spacing: 0 } td, th { )html"
      u8R"html(padding: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 85"><div rects="0 0 90 95 | 110 0 90 60" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 10 90 75" style='height:75px;contain:size'></div>)html"
       u8R"html(<p rects="110 10 90 40">ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><div rects="0 0 90 110 | 110 0 90 60" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:10px 0;'>)html"
       u8R"html(<div rects="0 10 90 90" style='height:90px;contain:size'></div>)html"
       u8R"html(<p rects="110 10 90 40">ab<br>ab</p></div><p rects="110 60 90 20">ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: text-box-trim at the start of every column",
            "[Layout][ColumnLayout][css-inline-3:text-box-trim]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 50px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c style="text-box: trim-start cap alphabetic"><p rects="0 0 90 15">ab</p>)html"
       u8R"html(<p rects="0 15 90 35 | 110 0 90 15">ab<br><span rects="110 0 20 10">ab</span></p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c style="text-box: trim-start cap alphabetic">)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 50 | 220 0 90 15">ab<br>ab<br>ab<br>ab<br>)html"
       u8R"html(<span rects="220 0 20 10">ab</span></p><p rects="220 15 90 20">ab</p></div>)html",
       u8R"html(<div class=c style="text-box: trim-start cap alphabetic">ab<br>ab<br>)html"
       u8R"html(<span rects="110 0 20 10">ab</span><br>ab<br><span rects="220 0 20 10">ab</span>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c style="text-box: trim-start cap alphabetic"><p rects="0 0 90 15">ab</p>)html"
       u8R"html(<p rects="110 0 90 35" style="break-before: column">ab<br>)html"
       u8R"html(<span rects="110 20 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c style="text-box: trim-start cap alphabetic"><p rects="0 0 90 15">ab</p>)html"
       u8R"html(<p rects="110 0 90 36" style="break-before: column; padding-top: 1px">ab<br>)html"
       u8R"html(<span rects="110 21 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c style="text-box: trim-start cap alphabetic">)html"
       u8R"html(<p rects="0 0 90 21" style="padding-top: 1px">ab</p>)html"
       u8R"html(<p rects="110 0 90 35" style="break-before: column">ab<br>)html"
       u8R"html(<span rects="110 20 20 10">ab</span></p></div>)html"});
  }

  TEST_CASE("ColumnLayout: text-box-trim at both ends of every column",
            "[Layout][ColumnLayout][css-inline-3:text-box-trim]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 50px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c style="text-box: trim-both cap alphabetic">ab<br>)html"
       u8R"html(<span rects="0 20 20 10">ab</span><br><span rects="0 40 20 10">ab</span><br>ab</div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<p rects="0 0 90 48">ab<br>ab<br>ab</p><p rects="110 0 90 48">ab<br>ab<br>ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 54" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><p rects="0 0 90 48">ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="110 0 90 48">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div rects="0 0 90 30" style='height:30px'></div>)html"
       u8R"html(<p rects="0 30 90 20 | 110 0 90 50 | 220 0 90 28">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p)html"
       u8R"html(></div>)html",
       u8R"html(<div class=c rects="0 0 200 71.5" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><div rects="0 0 90 30" style='height:30px'></div>)html"
       u8R"html(<p rects="0 30 90 41.5 | 110 0 90 68">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-end cap alphabetic'>)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 50 | 220 0 90 50 | 330 0 90 )html"
       u8R"html(13">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 73" style='text-box: trim-end cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><p rects="0 0 90 73 | 110 0 90 )html"
       u8R"html(53">ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div rects="0 0 20 50 | 110 0 20 50 | 220 0 20 20" style='float:left;)html"
       u8R"html(width:20px'>ab<br>ab<br>ab<br>ab<br>ab</div><p rects="0 0 90 50 | 110 0 90 )html"
       u8R"html(48">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><div rects="0 0 20 60 | 110 0 20 40" )html"
       u8R"html(style='float:left;width:20px'>ab<br>ab<br>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="0 0 90 60 | 110 0 90 48">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 50 | 220 0 90 8" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 68" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><p rects="0 0 90 68 | 110 0 90 48" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<p rects="0 0 90 35">ab<br>ab</p><div rects="0 35 90 15 | 110 0 90 35" )html"
       u8R"html(style='height:50px'></div><p rects="110 35 90 15 | 220 0 90 28">ab<br>ab<br>ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 69" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><p rects="0 0 90 35">ab<br>ab</p>)html"
       u8R"html(<div rects="0 35 90 34 | 110 0 90 16" style='height:50px'></div>)html"
       u8R"html(<p rects="110 16 90 53">ab<br>ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 34" style="text-box: trim-both cap alphabetic">)html"
       u8R"html(<p rects="0 0 90 34 | 110 0 90 28">ab<br>ab<br>ab<br>)html"
       u8R"html(<span rects="110 20 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c rects="0 0 200 48" style="text-box: trim-both cap alphabetic">)html"
       u8R"html(<p rects="0 0 90 48 | 110 0 90 28">ab<br>ab<br>ab<br>)html"
       u8R"html(<span rects="110 0 20 10">ab</span><br>ab</p></div>)html"});
    // Formatting context roots are trimmed too.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 50px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div rects="0 0 90 48" style='display:flow-root'>ab<br>ab<br>ab</div>)html"
       u8R"html(<p rects="110 0 90 50 | 220 0 90 8">ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 68" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><div rects="0 0 90 55" )html"
       u8R"html(style='display:flow-root'>ab<br>ab<br>ab</div><p rects="0 55 90 13 | 110 0 90 )html"
       u8R"html(48">ab<br>ab<br>ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: text-box-trim around spanners",
            "[Layout][ColumnLayout][css-inline-3:text-box-trim]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1 } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 55" style="text-box: trim-both cap alphabetic">)html"
       u8R"html(<p rects="0 0 90 15">ab</p><div style="column-span: all" rects="0 15 200 )html"
       u8R"html(20">ab</div><p rects="0 35 90 20 | 110 35 90 13">ab<br>)html"
       u8R"html(<span rects="110 40 20 10">ab</span></p></div>)html",
       u8R"html(<div class=c rects="0 0 200 35" style="text-box: trim-both cap alphabetic">)html"
       u8R"html(<div style="column-span: all" rects="0 0 200 15">ab</div>)html"
       u8R"html(<p rects="0 15 90 20 | 110 15 90 13">ab<br><span rects="110 20 20 10">ab</span></p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 33" style="text-box: trim-both cap alphabetic">)html"
       u8R"html(<p rects="0 0 90 20 | 110 0 90 15">ab<br><span rects="110 0 20 10">ab</span></p>)html"
       u8R"html(<div style="column-span: all" rects="0 20 200 13">ab</div></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 50px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<p rects="0 0 90 15">ab</p><div style='column-span:all' rects="0 15 200 20">ab</div>)html"
       u8R"html(<p rects="0 35 90 20 | 110 35 90 20 | 220 35 90 20 | 330 35 90 20 | 440 35 90 20 | )html"
       u8R"html(550 35 90 13">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 91.5" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><p rects="0 0 90 15">ab</p>)html"
       u8R"html(<div style='column-span:all' rects="0 15 200 20">ab</div>)html"
       u8R"html(<p rects="0 35 90 56.5 | 110 35 90 53">ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<p rects="0 0 90 48 | 110 0 90 35">ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div style='column-span:all' rects="0 48 200 13"><p rects="0 48 200 13">ab</p></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 61" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><p rects="0 0 90 48 | 110 0 90 )html"
       u8R"html(35">ab<br>ab<br>ab<br>ab<br>ab</p><div style='column-span:all' rects="0 48 200 13">)html"
       u8R"html(<p rects="0 48 200 13">ab</p></div></div>)html",
       u8R"html(<div rects="0 0 800 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div class=c rects="0 0 200 50"><p rects="0 0 90 50 | 110 0 90 50 | 220 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab<br>ab<br>ab</p><div style='column-span:all' rects="0 50 200 )html"
       u8R"html(13">ab</div></div></div>)html",
       u8R"html(<div rects="0 0 800 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div class=c rects="0 0 200 50"><div style='column-span:all' rects="0 0 200 )html"
       u8R"html(15">ab</div><p rects="0 15 90 35 | 110 15 90 33">ab<br>ab<br>ab</p></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: text-box-trim in and around columns",
            "[Layout][ColumnLayout][css-inline-3:text-box-trim]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 50px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c><div style="text-box: trim-start cap alphabetic" rects="0 0 90 50 | 110 )html"
       u8R"html(0 90 20"><p rects="0 0 90 15">ab</p><p rects="0 15 90 35 | 110 0 90 20">ab<br>)html"
       u8R"html(<span rects="110 5 20 10">ab</span></p></div></div>)html",
       u8R"html(<div class=c><div style="text-box: trim-both cap alphabetic" rects="0 0 90 48">)html"
       u8R"html(<p rects="0 0 90 15">ab</p><p rects="0 15 90 33">ab<br>)html"
       u8R"html(<span rects="0 40 20 10">ab</span></p></div></div>)html",
       u8R"html(<div class=c><div style="text-box: trim-both cap alphabetic;)html"
       u8R"html( box-decoration-break: clone" rects="0 0 90 48"><p rects="0 0 90 15">ab</p>)html"
       u8R"html(<p rects="0 15 90 33">ab<br><span rects="0 40 20 10">ab</span></p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div rects="0 0 90 50 | 110 0 90 33" style='text-box:trim-both cap )html"
       u8R"html(alphabetic'>ab<br>ab<br>ab<br>ab</div><p rects="110 33 90 17 | 220 0 90 )html"
       u8R"html(48">ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 70.5" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><div rects="0 0 90 68" style='text-box:trim-both )html"
       u8R"html(cap alphabetic'>ab<br>ab<br>ab<br>ab</div><p rects="110 0 90 )html"
       u8R"html(68">ab<br>ab<br>ab<br>ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1 } p { margin: 0 })html",
      {u8R"html(<div style="text-box: trim-both cap alphabetic" rects="0 0 800 35">)html"
       u8R"html(<div class=c rects="0 0 200 35"><p rects="0 0 90 35 | 110 0 90 )html"
       u8R"html(33">ab<br>ab<br>ab<br><span rects="110 25 20 10">ab</span></p></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: flex containers higher than their items in boxes with cloned borders",
            "[Layout][ColumnLayout][css-break-3:break-decoration]")
  {
  }

  TEST_CASE("ColumnLayout: text-box-trim with orphans, widows and cloned borders in columns",
            "[Layout][ColumnLayout][css-inline-3:text-box-trim][css-break-3:widows-orphans]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 50px; column-fill: auto } p { margin: 0 } .f { display: flex })html",
      {u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div rects="0 0 90 50 | 110 0 90 50 | 220 0 90 45" style='box-decoration-break:clone;)html"
       u8R"html(border:solid;border-width:5px 0;'><div rects="0 5 90 40 | 110 5 90 20" )html"
       u8R"html(style='height:60px'></div><p rects="110 25 90 20 | 220 5 90 35">ab<br>ab<br>ab</p>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div rects="0 0 90 50 | 110 0 90 15" style='box-decoration-break:clone;border:solid;)html"
       u8R"html(border-width:5px 0;'><div rects="0 5 90 40 | 110 5 90 5" style='height:45px'></div>)html"
       u8R"html(</div><p rects="110 15 90 35 | 220 0 90 8">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 55" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><div rects="0 0 90 55" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;'>)html"
       u8R"html(<div rects="0 5 90 45" style='height:45px'></div></div>)html"
       u8R"html(<p rects="110 0 90 48">ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 28" style='orphans:2;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 48" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><p rects="0 0 90 48 | 110 0 90 28" style='orphans:2;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 50 | 220 0 90 28" style='orphans:2;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 68" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><p rects="0 0 90 68 | 110 0 90 48" style='orphans:2;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 28" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 50 | 220 0 90 48" style='orphans:3;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 88" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><p rects="0 0 90 88 | 110 0 90 68" style='orphans:3;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<p rects="0 0 90 15">ab</p><p rects="0 15 90 35 | 110 0 90 28" style='orphans:2;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 48" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><p rects="0 0 90 15">ab</p>)html"
       u8R"html(<p rects="0 15 90 33 | 110 0 90 28" style='orphans:2;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<p rects="0 0 90 35">ab<br>ab</p><p rects="110 0 90 50 | 220 0 90 8" )html"
       u8R"html(style='orphans:3;widows:3'>ab<br>ab<br>ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: text-box-trim after spanners and above borders",
            "[Layout][ColumnLayout][css-inline-3:text-box-trim]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 50px; column-fill: auto } p { margin: 0 } .f { display: flex })html",
      {u8R"html(<div rects="0 0 800 68" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div class=c rects="0 0 200 50"><p rects="0 0 90 35 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab</p><div style='column-span:all' rects="0 35 200 20">ab</div>)html"
       u8R"html(<p rects="0 55 90 20">ab</p></div><p rects="0 50 800 18">ab<br>ab</p></div>)html",
       u8R"html(<div rects="0 0 800 68" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div class=c rects="0 0 200 50"><div style='column-span:all' rects="0 0 200 )html"
       u8R"html(15">ab</div><p rects="0 15 90 35 | 110 15 90 35 | 220 15 90 20">ab<br>ab<br>ab</p>)html"
       u8R"html(<div style='column-span:all' rects="0 50 200 20">ab</div></div>)html"
       u8R"html(<p rects="0 50 800 18">ab<br>ab</p></div>)html",
       u8R"html(<div rects="0 0 800 59" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div class=c rects="0 0 200 50"><p rects="0 0 90 35 | 110 0 90 )html"
       u8R"html(20">ab<br>ab<br>ab</p><div style='column-span:all' rects="0 35 200 20">ab</div>)html"
       u8R"html(</div><div rects="0 50 800 9" style='height:9px'></div></div>)html",
       u8R"html(<div rects="0 0 800 30"><div style='columns:2;text-box: trim-start cap alphabetic' )html"
       u8R"html(rects="0 0 800 20"><div style='column-span:all' rects="0 0 800 10">ab</div>)html"
       u8R"html(<p rects="0 10 395 10">ab</p></div><p rects="0 20 800 10">ab</p></div>)html",
       u8R"html(<div rects="0 0 800 28"><div style='columns:2;text-box: trim-end cap alphabetic' )html"
       u8R"html(rects="0 0 800 18"><p rects="0 0 395 10">ab</p>)html"
       u8R"html(<div style='column-span:all' rects="0 10 800 8">ab</div></div>)html"
       u8R"html(<p rects="0 18 800 10">ab</p></div>)html",
       u8R"html(<div rects="0 0 800 25" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div rects="0 0 800 25" style='border:solid;border-width:0 0 5px'>)html"
       u8R"html(<p rects="0 0 800 20">ab<br>ab</p></div></div>)html",
       u8R"html(<div rects="0 0 800 25" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div rects="0 0 800 25" style='padding-bottom:5px'>)html"
       u8R"html(<p rects="0 0 800 20">ab<br>ab</p></div></div>)html",
       u8R"html(<div rects="0 0 800 25" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<p rects="0 0 800 25" style='padding-bottom:5px'>ab<br>ab</p></div>)html",
       u8R"html(<div rects="0 0 800 60" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div rects="0 0 800 60" style='height:60px'><p rects="0 0 800 18">ab<br>ab</p></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div rects="0 0 90 50 | 110 0 90 20" style='border:solid;border-width:0 0 5px'>)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 15">ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 50" style='text-box: trim-both cap alphabetic'>)html"
       u8R"html(<div rects="0 0 90 50 | 110 0 90 10" style='height:60px'>)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 8">ab<br>ab<br>ab<br>ab</p></div></div>)html"});
  }

  TEST_CASE("ColumnLayout: paragraphs with too few lines for orphans and widows",
            "[Layout][ColumnLayout][css-break-3:widows-orphans][css-multicol-1:cf]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; ;  } p { margin: 0 } .f { display: flex })html",
      {u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 60 | 110 0 90 60" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 80 | 110 0 90 60" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 60 | 110 0 90 40" style='orphans:2;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 60 | 110 0 90 40" style='orphans:3;)html"
       u8R"html(widows:1'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60"><p rects="0 0 90 60 | 110 0 90 60" style='orphans:1;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 100" style='orphans:5;)html"
       u8R"html(widows:1'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 100 | 110 0 90 20" )html"
       u8R"html(style='orphans:5;widows:1'>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 80 | 110 0 90 80" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 100 | 110 0 90 80" )html"
       u8R"html(style='orphans:3;widows:3'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(</div>)html",
       u8R"html(<div class=c rects="0 0 200 90" style='height:90px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 40">ab<br>ab</p><p rects="110 0 90 90 | 220 0 90 40" )html"
       u8R"html(style='orphans:3;widows:3'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 90" style='height:90px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><p rects="110 0 90 90 | 220 0 90 40" )html"
       u8R"html(style='orphans:3;widows:3'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 90" style='height:90px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 40">ab<br>ab</p><p rects="110 0 90 80" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 90" style='height:90px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><p rects="110 0 90 80" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 90" style='height:90px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="0 20 90 60" style='orphans:2;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 90" style='height:90px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><p rects="110 0 90 60" style='orphans:2;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 90" style='height:90px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><p rects="110 0 90 80" style='orphans:2;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 90" style='height:90px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><p rects="110 0 90 90 | 220 0 90 60" )html"
       u8R"html(style='orphans:2;widows:4'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 90" style='height:90px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="0 20 90 70 | 110 0 90 80" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 90" style='height:90px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 40">ab<br>ab</p><p rects="110 0 90 90 | 220 0 90 60" )html"
       u8R"html(style='orphans:3;widows:3'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 90" style='height:90px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><p rects="110 0 90 90 | 220 0 90 60" )html"
       u8R"html(style='orphans:3;widows:3'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110" style='height:110px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><p rects="110 0 90 100" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110" style='height:110px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="0 20 90 80" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110" style='height:110px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><p rects="110 0 90 80" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110" style='height:110px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="0 20 90 60" style='orphans:2;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110" style='height:110px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 40">ab<br>ab</p><p rects="0 40 90 60" style='orphans:2;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110" style='height:110px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="0 20 90 80" style='orphans:2;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110" style='height:110px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="0 20 90 90 | 110 0 90 60" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110" style='height:110px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 40">ab<br>ab</p><p rects="0 40 90 70 | 110 0 90 80" )html"
       u8R"html(style='orphans:3;widows:3'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 110" style='height:110px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><p rects="110 0 90 110 | 220 0 90 60" )html"
       u8R"html(style='orphans:3;widows:3'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 130" style='height:130px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="0 20 90 100" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 130" style='height:130px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="0 20 90 80" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 130" style='height:130px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 40">ab<br>ab</p><p rects="0 40 90 80" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 130" style='height:130px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="0 20 90 60" style='orphans:2;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 130" style='height:130px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 40">ab<br>ab</p><p rects="0 40 90 60" style='orphans:2;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 130" style='height:130px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><p rects="0 60 90 60" style='orphans:2;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 130" style='height:130px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="0 20 90 80" style='orphans:2;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 130" style='height:130px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 40">ab<br>ab</p><p rects="0 40 90 80" style='orphans:2;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 130" style='height:130px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="0 20 90 100" style='orphans:2;)html"
       u8R"html(widows:4'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 130" style='height:130px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 20">ab</p><p rects="0 20 90 110 | 110 0 90 60" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 130" style='height:130px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 40">ab<br>ab</p><p rects="0 40 90 90 | 110 0 90 60" )html"
       u8R"html(style='orphans:3;widows:3'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 130" style='height:130px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 60">ab<br>ab<br>ab</p><p rects="0 60 90 70 | 110 0 90 80" )html"
       u8R"html(style='orphans:3;widows:3'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html"});
    // They stay together where they can, unlike in Chrome.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; ;  } p { margin: 0 } .f { display: flex })html",
      {u8R"html(<div class=c rects="0 0 200 100"><p rects="0 0 90 100" style='orphans:3;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><p rects="0 0 90 80" style='orphans:2;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 140"><p rects="0 0 90 140" style='orphans:4;)html"
       u8R"html(widows:4'>ab<br>ab<br>ab<br>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 90" style='height:90px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 40">ab<br>ab</p><p rects="110 0 90 60" style='orphans:2;)html"
       u8R"html(widows:2'>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 90" style='height:90px;column-fill:auto'>)html"
       u8R"html(<p rects="0 0 90 40">ab<br>ab</p><p rects="110 0 90 80" style='orphans:2;)html"
       u8R"html(widows:3'>ab<br>ab<br>ab<br>ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 60" style='columns:3'><p rects="0 0 53.328 20">ab</p>)html"
       u8R"html(<p rects="73.328 0 53.328 60" style='orphans:2;widows:2'>ab<br>ab<br>ab</p>)html"
       u8R"html(<p rects="146.656 0 53.328 40">ab<br>ab</p></div>)html"});
  }

  TEST_CASE("ColumnLayout: trimmed lines that stay together, and tall boxes with cloned borders above them",
            "[Layout][ColumnLayout][css-inline-3:text-box-trim][css-multicol-1:cf]")
  {
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 50px; column-fill: auto } p { margin: 0 } .f { display: flex })html",
      {u8R"html(<div class=c rects="0 0 200 68" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><p rects="0 0 90 35">ab<br>ab</p>)html"
       u8R"html(<p rects="110 0 90 68" style='orphans:3;widows:3'>ab<br>ab<br>ab<br>ab</p></div>)html"});
    // Chrome balances these 2px lower.
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1;)html"
      u8R"html( widows: 1; height: 50px; column-fill: auto } p { margin: 0 } .f { display: flex })html",
      {u8R"html(<div class=c rects="0 0 200 70" style='text-box: trim-both cap alphabetic;)html"
       u8R"html(column-fill:balance;height:auto'><div rects="0 0 90 70 | 110 0 90 65" )html"
       u8R"html(style='box-decoration-break:clone;border:solid;border-width:5px 0;'>)html"
       u8R"html(<div rects="0 5 90 60" style='height:60px'></div>)html"
       u8R"html(<p rects="110 5 90 55">ab<br>ab<br>ab</p></div></div>)html"});
  }
}
