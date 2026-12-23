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
    /// @brief A box, or a piece of one, of an element, as it shows on the page.
    struct ColumnTestPiece
    {
      const Element *Owner;
      LayoutRect Rect;

      /// @brief The line it's on, if any, which is whole in the column it starts in.
      Maybe<LayoutRect> Line {};
    };

    /// @brief Adds what each column of the multi-column container @p container shows of @p piece, which is in
    /// its flow, to @p pieces.
    void AddColumnTestPieces(const BoxFragment &container, const ColumnTestPiece &piece,
                             List<ColumnTestPiece> &pieces)
    {
      auto writingMode = container.GeneratingBox->Style().GetWritingMode();
      auto isVertical = writingMode.IsVertical();
      auto isFlipped = writingMode.IsBlockFlipped();
      auto containerSize = isVertical ? container.BorderBoxRect.Width() : container.BorderBoxRect.Height();
      // Along the container's block axis, from its border box's block-start edge.
      auto startOf = [&](const LayoutRect &rect)
      {
        return !isVertical ? rect.Y() : isFlipped ? containerSize - rect.MaxX() : rect.X();
      };
      auto start = startOf(piece.Rect) - startOf(container.ContentBoxRect);
      auto end = start + (isVertical ? piece.Rect.Width() : piece.Rect.Height());
      for (const auto &set : container.ColumnSets)
      {
        for (uint32 index = 0; index < set.ColumnCount; ++index)
        {
          auto columnStart = set.FlowTop + set.ColumnHeight * static_cast<int32>(index);
          auto columnEnd = std::min(columnStart + set.ColumnHeight, set.FlowBottom);
          // Nothing's cut above the first column, nor below the last.
          columnStart = &set == &container.ColumnSets.front() && !index ? -100'000_lu : columnStart;
          if (&set == &container.ColumnSets.back() && index + 1 == set.ColumnCount)
          {
            columnEnd = 100'000_lu;
          }
          auto shownStart = start;
          auto shownEnd = end;
          if (piece.Line || start == end)
          {
            auto top = piece.Line ? startOf(*piece.Line) - startOf(container.ContentBoxRect) : start;
            if (top < columnStart || top >= columnEnd)
            {
              continue;
            }
          }
          else
          {
            shownStart = std::max(start, columnStart);
            shownEnd = std::min(end, columnEnd);
            if (shownEnd <= shownStart)
            {
              continue;
            }
          }
          auto inlineOffset = (container.ColumnWidth + container.ColumnGap) * static_cast<int32>(index);
          if (!writingMode.IsLogicalLeftInlineStart())
          {
            inlineOffset = -inlineOffset;
          }
          auto blockOffset =
            set.Top - set.FlowTop - set.ColumnHeight * static_cast<int32>(index) + shownStart;
          auto size = shownEnd - shownStart;
          auto shown = piece;
          shown.Rect = isVertical
                         ? LayoutRect(isFlipped ? containerSize - blockOffset - size : blockOffset,
                                      piece.Rect.Y() + inlineOffset, size, piece.Rect.Height())
                         : LayoutRect(piece.Rect.X() + inlineOffset, blockOffset, piece.Rect.Width(), size);
          if (piece.Line)
          {
            shown.Line->Move(shown.Rect.Location() - piece.Rect.Location());
          }
          pieces.push_back(shown);
        }
      }
    }

    /// @brief The pieces of the elements' boxes in @p fragment, from its border box's top left, each where
    /// the columns it's in show it.
    KRYS_NODISCARD List<ColumnTestPiece> ColumnTestPieces(const BoxFragment &fragment, const BoxTree &tree)
    {
      List<ColumnTestPiece> pieces;
      HashMap<const Box *, LayoutRect> lines;
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          if (item.GeneratingBox->IsAtomicInlineBox())
          {
            lines.insert_or_assign(item.GeneratingBox.get(), line.LineBoxRect);
          }
          else if (const auto *element = item.GeneratingBox->IsInlineBox()
                                           ? tree.GeneratingElement(*item.GeneratingBox)
                                           : nullptr)
          {
            pieces.push_back({element, item.Rect, line.LineBoxRect});
          }
        }
      }
      List<ColumnTestPiece> spanners;
      for (const auto &child : fragment.Children)
      {
        const auto &box = *child.GeneratingBox;
        auto childPieces = ColumnTestPieces(child, tree);
        for (auto &piece : childPieces)
        {
          piece.Rect.MoveBy(child.BorderBoxRect.Location());
          if (piece.Line)
          {
            piece.Line->MoveBy(child.BorderBoxRect.Location());
          }
        }
        if (const auto *element = box.IsListMarkerBox() ? nullptr : tree.GeneratingElement(box))
        {
          childPieces.insert(childPieces.begin(), {element, child.BorderBoxRect});
        }
        auto line = lines.find(&box);
        for (auto &piece : childPieces)
        {
          if (line != lines.end())
          {
            piece.Line = line->second;
          }
          (child.IsColumnSpanner ? spanners : pieces).push_back(piece);
        }
      }
      if (!fragment.ColumnSets.empty())
      {
        for (const auto &piece : std::exchange(pieces, {}))
        {
          AddColumnTestPieces(fragment, piece, pieces);
        }
      }
      pieces.insert(pieces.end(), spanners.begin(), spanners.end());
      return pieces;
    }

    /// @brief The rectangles of each element's box in the columns it's in, as `getClientRects()` gives them:
    /// "x y width height" each, to a thousandth of a pixel, with "|" between.
    KRYS_NODISCARD List<std::pair<RefPtr<Element>, utf8_string>> ColumnTestRects(Document &document)
    {
      (void)document.UpdateStyleIfNeeded();
      auto tree = BoxTree::Build(document);
      auto fragments = LayoutBoxTree(tree, LayoutSize(800_lu, 600_lu));
      ApplyStickyPositions(fragments);
      auto pieces = ColumnTestPieces(fragments, tree);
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
       u8R"html(<div class=c rects="0 0 200 67" style="orphans: 3">)html"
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
}
