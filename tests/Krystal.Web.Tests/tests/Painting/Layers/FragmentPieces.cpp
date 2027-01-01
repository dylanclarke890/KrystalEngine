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
  namespace
  {
    /// @brief The piece of the box of @p node in @p pieces, or null.
    KRYS_NODISCARD const FragmentPiece *PieceOfNode(Span<const FragmentPiece> pieces,
                                                    const Node &node) noexcept
    {
      for (const auto &piece : pieces)
      {
        if (piece.Box && piece.Box->GeneratingNode() == &node)
        {
          return &piece;
        }
        if (const auto *inIt = PieceOfNode(piece.Children, node))
        {
          return inIt;
        }
      }
      return nullptr;
    }
  }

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

  TEST_CASE("FragmentPieces: what is kept is only counted, unless it holds others", "[Painting][Layers]")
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
    const auto record = [&](const KeptPieces &kept)
    {
      DisplayListRecorder recorder(SizeF(300, 200));
      FragmentPieceRecorder pieces(recorder, RectF(0, 0, 300, 200), 1);
      pieces.Keep(kept);
      document.View()->PaintFragments(recorder, 1, &pieces);
      return pieces.Take();
    };
    const auto &plain = fixture.ById(u8"plain");
    const auto &other = fixture.ById(u8"other");
    const auto &around = fixture.ById(u8"around");
    const auto &inner = fixture.ById(u8"inner");

    const auto all = record({});
    const auto kept =
      KeptPieces {{&plain, PieceOfNode(all, plain)->Bounds}, {&around, PieceOfNode(all, around)->Bounds}};
    const auto rest = record(kept);
    REQUIRE(rest.size() == all.size());
    const auto *counted = PieceOfNode(rest, plain);
    REQUIRE(counted);
    CHECK(counted->IsKept);
    CHECK_FALSE(counted->Effects);
    CHECK(counted->Contents.empty());
    CHECK(counted->Bounds == PieceOfNode(all, plain)->Bounds);
    CHECK_FALSE(PieceOfNode(rest, other)->Contents.empty());
    CHECK_FALSE(PieceOfNode(rest, around)->IsKept);
    CHECK_FALSE(PieceOfNode(rest, inner)->Contents.empty());
  }

  TEST_CASE("FragmentPieces: what's painted after a box in 3D is only over it if it overlaps it",
            "[Painting][Layers]")
  {
    web::tests::PageInFrameFixture fixture(
      u8"<!DOCTYPE html><style>body { margin: 0 } div { height: 50px; margin-bottom: 150px } section { "
      u8"width: "
      u8"80px; height: 50px; background: teal } p { position: relative; margin: 0; height: 10px; background: "
      u8"red } @keyframes turn { to { transform: rotateY(90deg) } }</style>"
      u8"<div style='perspective: 200px'><section id=near style='transform: "
      u8"translateZ(120px)'></section></div>"
      u8"<div style='perspective: 200px'><section id=turned style='transform: "
      u8"rotateY(50deg)'></section></div>"
      u8"<div><section id=flat style='transform: rotateX(60deg)'></section></div>"
      u8"<div style='perspective: 200px'><section id=behind style='transform: "
      u8"translateZ(300px)'></section></div>"
      u8"<div style='perspective: 200px'><section id=space style='transform: rotateY(20deg); "
      u8"transform-style: "
      u8"preserve-3d'><section id=inside style='transform: rotateY(20deg)'></section></section></div>"
      u8"<div><section id=animated style='animation: turn 9s'></section></div>",
      {300, 1'200});
    auto &document = *fixture.Document;
    auto &settings = document.GetSettings();
    auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = true;
    (void)document.UpdateLayout();
    const auto record = [&]
    {
      DisplayListRecorder recorder(SizeF(300, 1'200));
      FragmentPieceRecorder pieces(recorder, RectF(0, 0, 300, 1'200), 1);
      document.View()->PaintFragments(recorder, 1, &pieces);
      return pieces.Take();
    };
    const auto all = record();
    for (const auto *id : {u8"near", u8"turned", u8"flat"})
    {
      CAPTURE(std::string(reinterpret_cast<const char *>(id)));
      const auto *piece = PieceOfNode(all, fixture.ById(id));
      REQUIRE(piece);
      REQUIRE(piece->Bounds);
      const auto rect = fixture.ById(id).GetBoundingClientRect();
      const auto shown = RectF(static_cast<float>(rect->X()), static_cast<float>(rect->Y()),
                               static_cast<float>(rect->Width()), static_cast<float>(rect->Height()));
      CHECK(piece->Bounds->Contains(shown));
      // It has room around it, which is as near as it is.
      auto around = shown;
      around.Inflate(100);
      CHECK(around.Contains(*piece->Bounds));
    }
    // Some of the first is behind the eye, and the others may be anywhere.
    for (const auto *id : {u8"behind", u8"space", u8"inside", u8"animated"})
    {
      CAPTURE(std::string(reinterpret_cast<const char *>(id)));
      const auto *piece = PieceOfNode(all, fixture.ById(id));
      REQUIRE(piece);
      CHECK_FALSE(piece->Bounds);
    }
  }
}
