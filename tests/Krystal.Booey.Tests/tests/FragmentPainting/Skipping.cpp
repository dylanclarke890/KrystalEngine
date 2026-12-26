#include "catch2/catch_test_macros.hpp"
#include "Krystal.Booey.Tests/FragmentSceneTestUtils.hpp"
#include "Krystal.Booey.Tests/RepaintFixture.hpp"
#include "Krystal.Booey.Tests/ViewTestUtils.hpp"
#include "Krystal.Booey/View.hpp"
#include "Krystal.Gfx.Tests/Golden.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayListRecorder.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Web/Painting/FragmentPainter.hpp"
#include <filesystem>
#include <string>

namespace krys::boo::tests
{
  using namespace gfx::tests;

  namespace
  {
    constexpr auto Width = 400u;
    constexpr auto Height = 600u;

    /// @brief Checks that each band of the page in @p view is painted the same with what's outside it left
    /// out as with everything painted.
    void CheckBandsPaintTheSame(RepaintFixture &fixture, View &view)
    {
      constexpr auto BandHeight = 50;
      (void)view.Document().UpdateLayout();
      auto tree = web::layout::BoxTree::Build(view.Document());
      auto whole = web::layout::LayoutBoxTree(
        tree, web::LayoutSize(static_cast<int32>(Width), static_cast<int32>(Height)));
      // The bounds are what lets painting leave anything out.
      auto withBounds = whole;
      web::painting::RecordPaintedBounds(withBounds);
      for (auto top = 0; top < static_cast<int32>(Height); top += BandHeight)
      {
        auto paint = [&](const web::layout::BoxFragment &root)
        {
          web::DisplayListRecorder recorder(SizeF(static_cast<float>(Width), static_cast<float>(Height)));
          recorder.Clip(
            RectF(0, static_cast<float>(top), static_cast<float>(Width), static_cast<float>(BandHeight)));
          web::painting::PaintFragmentTree(tree, root, recorder);
          return fixture.Replayed(view, *recorder.TakeDisplayList());
        };
        auto comparison = CompareImages(paint(withBounds), paint(whole), 0u);
        INFO("from " << top << ": " << comparison.PixelsOver << " pixels differ, by up to "
                     << comparison.LargestDifference);
        CHECK(comparison.PixelsOver == 0u);
      }
    }
  }

  TEST_CASE("FragmentPainting: leaving out what doesn't show changes nothing that does",
            "[UI][GPU][FragmentPainting]")
  {
    RepaintFixture fixture(Width, Height);
    auto painted = 0;
    for (const auto &scene : std::filesystem::directory_iterator(GoldenDirectory() / "scenes"))
    {
      if (scene.path().extension() != ".html")
      {
        continue;
      }
      INFO(scene.path().filename().string());
      View view({static_cast<int32>(Width), static_cast<int32>(Height)});
      if (LoadAndSettle(view, scene.path()))
      {
        CheckBandsPaintTheSame(fixture, view);
        ++painted;
      }
    }
    CHECK(painted > 50);
  }

  TEST_CASE("FragmentPainting: a selection's shadows show where its text is left out",
            "[UI][GPU][FragmentPainting]")
  {
    RepaintFixture fixture(Width, Height);
    View view({static_cast<int32>(Width), static_cast<int32>(Height)});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>::selection { text-shadow: 0 40px red } p { margin: 0 0 60px; font: "
      u8"20px/1 'Liberation Sans' }</style><p id=a>Some text<p>More of it<p id=b>And the last");
    WaitForCommit(view);
    WaitForLoad(view);
    SelectForFragmentPainting(view.Document(), u8"a", 2, u8"b", 5);
    CheckBandsPaintTheSame(fixture, view);
  }

  TEST_CASE("FragmentPainting: only what shows is drawn", "[UI][FragmentPainting]")
  {
    auto drawn = [](int32 paragraphs)
    {
      View view({static_cast<int32>(Width), static_cast<int32>(Height)});
      auto html = utf8_string(u8"<!DOCTYPE html>");
      for (auto index = 0; index < paragraphs; ++index)
      {
        html += u8"<p>A paragraph with a <b>bold</b> word";
      }
      view.LoadHTML(krys::move(html));
      WaitForCommit(view);
      WaitForLoad(view);
      (void)view.Document().UpdateLayout();
      auto tree = web::layout::BoxTree::Build(view.Document());
      auto root = web::layout::LayoutBoxTree(
        tree, web::LayoutSize(static_cast<int32>(Width), static_cast<int32>(Height)));
      web::painting::RecordPaintedBounds(root);
      web::DisplayListRecorder recorder(SizeF(static_cast<float>(Width), static_cast<float>(Height)));
      web::painting::PaintFragmentTree(tree, root, recorder);
      return recorder.TakeDisplayList()->Items().size();
    };
    auto screenful = drawn(30);
    CHECK(screenful > 30u);
    CHECK(drawn(300) == screenful);
  }
}
