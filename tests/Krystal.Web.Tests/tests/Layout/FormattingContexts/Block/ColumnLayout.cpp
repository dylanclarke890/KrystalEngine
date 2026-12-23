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
            // One around a block breaks with it.
            pieces.push_back(
              {element, item.Rect, line.HeldBlock ? null : Maybe<LayoutRect>(line.LineBoxRect)});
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
       u8R"html(<p style="border-top: 60px solid">ab</p></div>)html",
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
      {u8R"html(<div class=c><p rects="0 0 90 20">ab</p><button style="display: block; border: 0; )html"
       u8R"html(padding: 0; font: inherit; line-height: inherit"><span rects="110 5 20 10">ab</span>)html"
       u8R"html(<br><span rects="110 25 20 10">ab</span><br><span rects="110 45 20 10">ab</span>)html"
       u8R"html(</button><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><textarea style="display: block; border: 0; )html"
       u8R"html(padding: 0; height: 60px; width: 60px; overflow: visible"></textarea>)html"
       u8R"html(<p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><input style="display: block; border: 0; )html"
       u8R"html(padding: 0; height: 60px; width: 60px"><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><math display=block style="height: 60px">)html"
       u8R"html(</math><p rects="220 0 90 20">ab</p></div>)html",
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
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div style="contain: size; height: 60px">)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 45 20 10">ab</span></div><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div style="writing-mode: vertical-rl; )html"
       u8R"html(height: 60px"><span rects="155 0 10 20">ab</span><br><span rects="135 0 10 20">ab)html"
       u8R"html(</span><br><span rects="115 0 10 20">ab</span></div><p rects="220 0 90 20">ab</p>)html"
       u8R"html(</div>)html",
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
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><hr style="height: 60px; margin: 0; border: )html"
       u8R"html(0"><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><svg style="display: block; height: 60px; )html"
       u8R"html(width: 60px"></svg><p rects="220 0 90 20">ab</p></div>)html",
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><canvas style="display: block; height: 60px; )html"
       u8R"html(width: 60px"></canvas><p rects="220 0 90 20">ab</p></div>)html"});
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
      {u8R"html(<div class=c rects="0 0 200 50"><div style="height: 20px">)html"
       u8R"html(<div rects="0 0 90 50 | 110 0 90 50" style="height: 100px"></div></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><div style="height: 20px">)html"
       u8R"html(<p rects="0 0 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><div style="height: 20px">)html"
       u8R"html(<p rects="0 0 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div style="height: 20px">)html"
       u8R"html(<p rects="0 0 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"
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
       u8R"html(30px; margin-bottom: -12px"></p><p style="height: 20px"></p></div>)html",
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
       u8R"html(<div class=c rects="0 0 200 60"><div style="height: 20px">)html"
       u8R"html(<div rects="0 0 200 20" style="column-span: all">ab</div>)html"
       u8R"html(<p rects="0 20 90 40 | 110 20 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 40 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 80"><div style="height: 20px">)html"
       u8R"html(<p rects="0 0 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p>)html"
       u8R"html(<div rects="0 40 200 20" style="column-span: all">ab</div></div>)html"
       u8R"html(<p rects="0 60 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 40"><div style="max-height: 20px">)html"
       u8R"html(<p rects="0 0 90 40 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 20 90 20">ab</p></div>)html"});
    CheckColumnRects(
      u8R"html(.c { columns: 2; width: 200px; column-gap: 20px; line-height: 20px; orphans: 1; )html"
      u8R"html(widows: 1; height: 50px; column-fill: auto } p { margin: 0 })html",
      {u8R"html(<div class=c rects="0 0 200 50"><div style="height: 20px">)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="0 20 90 20">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div style="height: 20px">)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"
       u8R"html(<p rects="110 0 90 20" style="break-before: column">ab</p></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div style="height: 20px">)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 50 | 220 0 90 20">ab<br>ab<br>ab<br>ab<br>)html"
       u8R"html(<span rects="220 5 20 10">ab</span></p></div></div>)html",
       u8R"html(<div class=c rects="0 0 200 50"><div style="height: 20px">)html"
       u8R"html(<p rects="0 0 90 50 | 110 0 90 40">ab<br>ab<br>ab<br>ab</p></div>)html"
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
       u8R"html(<div class=c rects="0 0 200 17"><p style="margin: 17px 0"></p>)html"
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
       u8R"html(<div class=c><p rects="0 0 90 20">ab</p><div style="overflow: hidden; height: 60px">)html"
       u8R"html(<span rects="110 5 20 10">ab</span><br><span rects="110 25 20 10">ab</span><br>)html"
       u8R"html(<span rects="110 45 20 10">ab</span></div><p rects="220 0 90 20">ab</p></div>)html"});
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
       u8R"html(<div style="height: 50px"></div></div><div rects="105 23.328 90 3.344 | 210 0 90 )html"
       u8R"html(26.656" class=b></div></div>)html",
       u8R"html(<div rects="0 0 300 40" class=m><div rects="0 0 90 20" class=b style="height: 20px">)html"
       u8R"html(</div><div rects="105 0 90 40"><span><div rects="105 0 90 40" style="height: 40px; )html"
       u8R"html(break-inside: avoid"></div></span></div><div rects="210 0 90 30" class=b></div>)html"
       u8R"html(</div>)html",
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
}
