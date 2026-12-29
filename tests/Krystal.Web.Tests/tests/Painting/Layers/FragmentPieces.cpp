#include "Krystal.Web/Painting/Layers/FragmentPieces.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web.Tests/Loader/PageInFrameFixture.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListItem.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListItems.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include <algorithm>
#include <array>

namespace krys::web::painting::tests
{
  TEST_CASE("PaintStackingContext: positioned boxes outside what's recorded aren't painted",
            "[Painting][Layers]")
  {
    web::tests::PageInFrameFixture fixture(
      u8"<!DOCTYPE html><style>body { margin: 0 } div { position: relative; width: 50px; height: 20px; "
      u8"margin-bottom: 80px; background: teal } #shadow { box-shadow: 0 -70px red } #moved { transform: "
      u8"translateY(-190px) }</style><div>one</div><div id=shadow>two</div><div id=moved>three</div>",
      {300, 400});
    auto &document = *fixture.Document;
    auto &settings = document.GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    (void)document.UpdateLayout();
    const auto fills = [&](const RectF &part)
    {
      DisplayListRecorder recorder(SizeF(300, 400));
      recorder.Clip(part);
      FragmentPieceRecorder pieces(recorder, part, 1);
      document.View()->PaintFragments(recorder, 1, &pieces);
      size_t count = 0;
      for (const auto &piece : pieces.Take())
      {
        for (const auto &contents : piece.Contents)
        {
          count += static_cast<size_t>(
            std::ranges::count_if(contents->Items(), [](const display_list::Item &item)
                                  { return std::holds_alternative<display_list::DrawGlyphs>(item); }));
        }
      }
      return count;
    };
    // Each has a word. The second's shadow reaches the first, and the third is moved near it.
    CHECK(fills(RectF(0, 0, 300, 400)) == 3u);
    CHECK(fills(RectF(100, 380, 10, 10)) == 0u);
    CHECK(fills(RectF(0, 100, 50, 20)) == 1u);
    CHECK(fills(RectF(0, 0, 50, 5)) == 2u);
  }

  TEST_CASE("FragmentPieces: only what has no other layers in it is left out", "[Painting][Layers]")
  {
    web::tests::PageInFrameFixture fixture(
      u8"<!DOCTYPE html><style>div { will-change: transform; width: 50px; height: 20px; background: teal "
      u8"}</style><div id=plain>one</div><div id=other>two</div><div id=around>three<div "
      u8"id=inner>four</div></div>",
      {300, 200});
    auto &document = *fixture.Document;
    auto &settings = document.GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    (void)document.UpdateLayout();
    const auto record = [&](Span<const Node *const> unchanged, Span<const KeptPiece> kept = {})
    {
      DisplayListRecorder recorder(SizeF(300, 200));
      FragmentPieceRecorder pieces(recorder, RectF(0, 0, 300, 200), 1);
      pieces.LeaveOut(unchanged);
      pieces.Keep(kept);
      document.View()->PaintFragments(recorder, 1, &pieces);
      return pieces.Take();
    };
    const auto pieceOf = [](const auto &self, Span<const FragmentPiece> pieces,
                            const Node &node) -> const FragmentPiece *
    {
      for (const auto &piece : pieces)
      {
        if (piece.Box && piece.Box->GeneratingNode() == &node)
        {
          return &piece;
        }
        if (const auto *inIt = self(self, piece.Children, node))
        {
          return inIt;
        }
      }
      return nullptr;
    };
    const auto &plain = fixture.ById(u8"plain");
    const auto &other = fixture.ById(u8"other");
    const auto &around = fixture.ById(u8"around");
    const auto &inner = fixture.ById(u8"inner");

    const auto all = record({});
    const auto unchanged = std::array<const Node *, 3> {&plain, &around, &inner};
    const auto some = record(unchanged);
    REQUIRE(all.size() == some.size());
    for (const Node *node : {static_cast<const Node *>(&plain), static_cast<const Node *>(&other),
                             static_cast<const Node *>(&around), static_cast<const Node *>(&inner)})
    {
      const auto *whole = pieceOf(pieceOf, all, *node);
      const auto *piece = pieceOf(pieceOf, some, *node);
      REQUIRE(whole);
      REQUIRE(piece);
      CHECK_FALSE(whole->IsLeftOut);
      CHECK_FALSE(whole->Contents.empty());
      const auto isLeftOut = node == &plain || node == &inner;
      CHECK(piece->IsLeftOut == isLeftOut);
      CHECK(piece->Contents.empty() == isLeftOut);
      // Where its layer goes is still known.
      CHECK(piece->Bounds == whole->Bounds);
      REQUIRE(piece->Effects);
      CHECK(piece->Effects->Contents == whole->Effects->Contents);
      CHECK(piece->Children.size() == whole->Children.size());
    }

    // One that's kept is only counted, unless it holds another.
    const auto kept = std::array<KeptPiece, 2> {KeptPiece {&plain, pieceOf(pieceOf, all, plain)->Bounds},
                                                KeptPiece {&around, pieceOf(pieceOf, all, around)->Bounds}};
    const auto rest = record({}, kept);
    REQUIRE(rest.size() == all.size());
    const auto *counted = pieceOf(pieceOf, rest, plain);
    REQUIRE(counted);
    CHECK(counted->IsLeftOut);
    CHECK_FALSE(counted->Effects);
    CHECK(counted->Contents.empty());
    CHECK(counted->Bounds == pieceOf(pieceOf, all, plain)->Bounds);
    CHECK_FALSE(pieceOf(pieceOf, rest, other)->Contents.empty());
    CHECK_FALSE(pieceOf(pieceOf, rest, around)->IsLeftOut);
    CHECK_FALSE(pieceOf(pieceOf, rest, inner)->Contents.empty());
  }
}
