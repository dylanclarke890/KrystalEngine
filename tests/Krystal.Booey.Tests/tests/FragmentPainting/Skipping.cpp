#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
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
#include <tuple>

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

  TEST_CASE("FragmentPainting: strips of a table have the backgrounds that all of it does",
            "[UI][GPU][FragmentPainting]")
  {
    RepaintFixture fixture(Width, Height);
    View view({static_cast<int32>(Width), static_cast<int32>(Height)});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>table { border-spacing: 3px } td { width: 60px; height: 44px } thead { "
      u8"background: linear-gradient(red, blue) } .r { background: rgb(0 128 0 / .5) }</style><table><col "
      u8"style='background: gold'><colgroup style='background: linear-gradient(aqua, pink)'><col><col "
      u8"style='background: rgb(0 0 0 / .3)'></colgroup><thead><tr><td rowspan=2><td><td><tr "
      u8"class=r><td><td></thead><tr class=r><td><td rowspan=3><td><tr><td><td><tr class=r><td><td><tr><td "
      u8"style='position: relative; top: 9px'><td><td></table>");
    (void)view.Document().UpdateLayout();
    auto tree = web::layout::BoxTree::Build(view.Document());
    auto root = web::layout::LayoutBoxTree(
      tree, web::LayoutSize(static_cast<int32>(Width), static_cast<int32>(Height)));
    web::painting::RecordPaintedBounds(root);
    const auto strip = [&](RectF rect, bool paintsAll)
    {
      const auto page = RectF(0, 0, static_cast<float>(Width), static_cast<float>(Height));
      web::DisplayListRecorder recorder(page.Size());
      recorder.Clip(paintsAll ? page : rect);
      web::painting::PaintFragmentTree(tree, root, recorder);
      web::DisplayListRecorder clipped(page.Size());
      clipped.Clip(rect);
      clipped.DrawDisplayList(*recorder.TakeDisplayList());
      return fixture.Replayed(view, *clipped.TakeDisplayList());
    };
    for (auto top = 0; top < 400; top += 25)
    {
      const auto rect = RectF(0, static_cast<float>(top), static_cast<float>(Width), 25);
      const auto comparison = CompareImages(strip(rect, false), strip(rect, true), 0u);
      INFO("from " << top << ": " << comparison.PixelsOver << " pixels differ");
      CHECK(comparison.PixelsOver == 0u);
    }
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

  TEST_CASE("FragmentPainting: leaving out groups of many children changes nothing that shows",
            "[UI][GPU][FragmentPainting]")
  {
    // Children that aren't one after another, reach far out, or are painted apart from the rest.
    const auto [name, style] = GENERATE(values<std::tuple<std::string, utf8_string>>({
      {"in order", u8""},
      {"reversed", u8"#list { display: flex; flex-direction: column-reverse }"},
      {"ordered",
       u8"#list { display: grid; grid-template-columns: 1fr 1fr 1fr } b:nth-child(3n) { order: 1 }"},
      {"floated", u8"b { float: left; width: 30px }"},
      {"on lines", u8"b { display: inline-block; width: 30px }"},
      {"overlapping", u8"b:nth-child(40n) { margin-top: -90px }"},
      {"reaching out", u8"b:nth-child(50n) { box-shadow: 40px 120px red; outline: 9px solid lime }"},
      {"with layers", u8"b:nth-child(7n) { position: relative; top: 60px; background: gold }"},
      {"out of the view", u8"#list { margin-top: 2000px } i { position: absolute; top: 9px }"},
    }));
    INFO(name);
    RepaintFixture fixture(Width, Height);
    View view({static_cast<int32>(Width), static_cast<int32>(Height)});
    auto html =
      u8"<!DOCTYPE html><style>body { margin: 4px; font: 5px/6px 'Liberation Sans' } b { display: block; "
      u8"background: rgb(0 128 255 / .3); width: 90px; border-bottom: 1px solid }"
      + style + u8"</style><i>beside it</i><div id=list>";
    for (auto index = 0; index < 150; ++index)
    {
      html += u8"<b>some text</b>";
    }
    view.LoadHTML(html + u8"</div>");
    WaitForCommit(view);
    WaitForLoad(view);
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
