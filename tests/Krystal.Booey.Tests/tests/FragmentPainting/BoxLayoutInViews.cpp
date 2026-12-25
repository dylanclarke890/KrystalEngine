#include "Krystal.Booey.Tests/RepaintFixture.hpp"
#include "Krystal.Booey.Tests/ViewTestUtils.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include <algorithm>
#include <filesystem>
#include <string>

namespace krys::boo::tests
{
  namespace
  {
    /// @brief Checks that @p view paints alike from its box layout and from its layers.
    void CheckPaintsAlikeFromBoxLayout(RepaintFixture &fixture, View &view, const std::string &step)
    {
      view.SetUsesBoxLayout(false);
      auto expected = fixture.Painted(view);
      view.SetUsesBoxLayout(true);
      auto actual = fixture.Painted(view);
      auto comparison = CompareImages(actual, expected, 2u);
      INFO(step << ": largest difference " << comparison.LargestDifference << ", " << comparison.PixelsOver
                << " pixels over 2");
      if (comparison.PixelsOver)
      {
        (void)SavePng(GoldenOutputDirectory() / ("box-layout-in-views." + step + ".fragments.png"), actual);
        (void)SavePng(GoldenOutputDirectory() / ("box-layout-in-views." + step + ".layers.png"), expected);
      }
      CHECK(comparison.PixelsOver == 0u);
    }
  }

  TEST_CASE("View: pages can be painted from their box layout", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    // Documents share their settings.
    auto restore = MakeScopeExit([&] { view.SetUsesBoxLayout(false); });
    view.LoadHTML(
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px "Liberation Sans" })html"
      u8R"html(#box { width: 80px; height: 40px; background: teal } #scroller { width: 120px; )html"
      u8R"html(height: 50px; overflow: auto } #layer { will-change: transform; width: 60px; )html"
      u8R"html(height: 20px; background: orange } #tall { height: 400px })html"
      u8R"html(</style><p id=text>Some text</p><div id=box></div><div id=scroller>)html"
      u8R"html(<div style="height: 150px; background: linear-gradient(red, blue)"></div></div>)html"
      u8R"html(<div id=layer></div><div id=tall></div>)html");
    WaitForLoad(view);
    auto element = [&](const char8_t *id)
    {
      return view.Document().GetElementById(utf8_string(id));
    };
    CheckPaintsAlikeFromBoxLayout(fixture, view, "first");

    (void)element(u8"box")->SetAttribute(u8"style", u8"background: red; width: 140px");
    CheckPaintsAlikeFromBoxLayout(fixture, view, "style");

    (void)element(u8"text")->TextContent(u8"Other text");
    element(u8"scroller")->ScrollTo(0, 60);
    CheckPaintsAlikeFromBoxLayout(fixture, view, "content");

    view.Document().View()->SetScrollPosition({0, 45});
    CheckPaintsAlikeFromBoxLayout(fixture, view, "scrolled");

    // Another document, in the same view.
    view.LoadHTML(u8"<!DOCTYPE html><body style='background: pink'><p>Another page</p>");
    WaitForLoad(view);
    CheckPaintsAlikeFromBoxLayout(fixture, view, "another");

    // A scrollbar on the left.
    view.LoadHTML(u8"<!DOCTYPE html><html dir=rtl><body><p>To the left</p><div style='height: 500px'></div>");
    WaitForLoad(view);
    CheckPaintsAlikeFromBoxLayout(fixture, view, "left");
    view.LoadHTML(u8"<!DOCTYPE html><html style='scrollbar-gutter: stable both-edges'><body><p>Between</p>");
    WaitForLoad(view);
    // The canvas fills the gutters, which the render tree leaves transparent.
    view.SetUsesBoxLayout(true);
    auto image = fixture.Painted(view);
    CHECK(std::ranges::all_of(image.Pixels, [](const auto &pixel) { return pixel[3] == 255u; }));
  }
}
