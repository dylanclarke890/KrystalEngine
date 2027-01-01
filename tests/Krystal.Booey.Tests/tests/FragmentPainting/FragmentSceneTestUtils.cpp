#include "Krystal.Booey.Tests/FragmentSceneTestUtils.hpp"
#include "Krystal.Booey.Tests/RepaintFixture.hpp"
#include "Krystal.Booey.Tests/ViewTestUtils.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Page/FrameView.hpp"

#include <filesystem>
#include <format>
#include <initializer_list>
#include <string>

namespace krys::boo::tests
{
  Pair<GoldenImage, GoldenImage> PaintFragmentsAndRenderTree(utf8_string html,
                                                             const List<Pair<utf8_string, PointI>> &scrolls,
                                                             const Func<void(web::Document &)> &setup)
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;
    constexpr uint32 width = 300u;
    constexpr uint32 height = 200u;
    RepaintFixture fixture(width, height);
    View view({static_cast<int32>(width), static_cast<int32>(height)});
    view.LoadHTML(krys::move(html));
    WaitForLoad(view);
    for (const auto &[id, position] : scrolls)
    {
      // No id is the viewport's.
      if (id.empty())
      {
        view.Document().View()->SetScrollPosition(position);
        continue;
      }
      auto element = view.Document().GetElementById(id);
      REQUIRE(element);
      element->ScrollTo(position.X(), position.Y());
    }
    if (setup)
    {
      setup(view.Document());
    }
    return PaintWithBothTrees(fixture, view, width, height);
  }

  void CheckFragmentPaintingMatchesRenderTree(const std::string &name, utf8_string html,
                                              const List<Pair<utf8_string, PointI>> &scrolls,
                                              const Func<void(web::Document &)> &setup, uint32 tolerance)
  {
    auto [actual, expected] = PaintFragmentsAndRenderTree(krys::move(html), scrolls, setup);
    auto comparison = CompareImages(actual, expected, tolerance);
    INFO(name << ": largest difference " << comparison.LargestDifference << ", " << comparison.PixelsOver
              << " pixels over " << tolerance);
    if (comparison.PixelsOver > 0u)
    {
      (void)SavePng(GoldenOutputDirectory() / ("fragments." + name + ".fragments.png"), actual);
      (void)SavePng(GoldenOutputDirectory() / ("fragments." + name + ".render-tree.png"), expected);
    }
    CHECK(comparison.PixelsOver == 0u);
  }

  bool AddSquareFont()
  {
    // Only the first time adds any.
    static const bool isAdded =
      View::AddFontDirectory(std::filesystem::path {KRYS_GFX_TESTS_GOLDEN_DIR} / "scenes" / "fonts") > 0;
    return isAdded;
  }

  Maybe<utf8_string> ScenePicture(utf8_stringview name)
  {
    if (name == u8"picture")
    {
      return utf8_string(u8R"html(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAACgAAAAUCAIAAABwJOj)html"
                         u8R"html(sAAAANUlEQVR42mM4oaFBNtKYZkM2Yhi1eNTiUYtHLSbbYqOAE2SjD/s0yEajFo9a)html"
                         u8R"html(PGrxqMVkWwwAPkAPTU1rxzcAAAAASUVORK5CYII=)html");
    }
    if (name == u8"dots")
    {
      return utf8_string(u8R"html(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAQAAAAECAIAAAAmkwk)html"
                         u8R"html(pAAAAJElEQVR42mM4oaGhMc3GKODEh30aDHAWUJQBzgKKMsBZRgEnAB+aFMn+qMSn)html"
                         u8R"html(AAAAAElFTkSuQmCC)html");
    }
    auto isSVG = name.starts_with(u8"svg");
    auto rest = name.substr(std::min<size_t>(name.size(), isSVG ? 3 : 6));
    auto isAbove = rest.starts_with(u8" and above");
    if (isAbove)
    {
      rest.remove_prefix(10);
    }
    if (!isSVG && (!name.starts_with(u8"shapes") || !rest.empty()))
    {
      return null;
    }
    auto shapes = utf8_string(SceneShapes);
    if (isAbove)
    {
      shapes += SceneShapesAbove;
    }
    if (!isSVG)
    {
      return shapes;
    }
    auto image = utf8_string(u8"<svg xmlns='http://www.w3.org/2000/svg'");
    image += rest;
    image += u8">" + shapes + u8"<view id='v' viewBox='30 5 40 40'/></svg>";
    auto url = utf8_string(u8"data:image/svg+xml,");
    for (auto character : image)
    {
      switch (character)
      {
        case u8'#': url += u8"%23"; break;
        case u8'%': url += u8"%25"; break;
        case u8'<': url += u8"%3C"; break;
        case u8'>': url += u8"%3E"; break;
        default:    url += character; break;
      }
    }
    return url;
  }

  utf8_string WithScenePictures(utf8_stringview scene)
  {
    utf8_string result;
    while (true)
    {
      auto start = scene.find(u8'@');
      auto end = start == utf8_stringview::npos ? start : scene.find(u8'@', start + 1);
      if (end == utf8_stringview::npos)
      {
        result += scene;
        return result;
      }
      result += scene.substr(0, start);
      if (auto picture = ScenePicture(scene.substr(start + 1, end - start - 1)))
      {
        result += *picture;
        scene.remove_prefix(end + 1);
      }
      else
      {
        result += u8'@';
        scene.remove_prefix(start + 1);
      }
    }
  }

  Pair<GoldenImage, GoldenImage> PaintSceneWithBoth(utf8_stringview body)
  {
    auto html = utf8_string(u8"<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px 'Liberation Sans' }"
                            u8"</style>");
    html += WithScenePictures(body);
    return PaintFragmentsAndRenderTree(krys::move(html));
  }

  void CheckSceneIs(const std::string &name, size_t index, const GoldenImage &actual,
                    const GoldenImage &expected, uint32 tolerance)
  {
    auto comparison = CompareImages(actual, expected, tolerance);
    auto scene = std::format("{}-{}", name, index + 1);
    INFO(scene << ": largest difference " << comparison.LargestDifference << ", " << comparison.PixelsOver
               << " pixels over " << tolerance);
    if (comparison.PixelsOver > 0u)
    {
      (void)SavePng(GoldenOutputDirectory() / ("fragments." + scene + ".fragments.png"), actual);
      (void)SavePng(GoldenOutputDirectory() / ("fragments." + scene + ".render-tree.png"), expected);
    }
    CHECK(comparison.PixelsOver == 0u);
  }

  void CheckScenesMatchRenderTree(const std::string &name, std::initializer_list<utf8_stringview> bodies)
  {
    for (size_t index = 0; index < bodies.size(); ++index)
    {
      auto [actual, expected] = PaintSceneWithBoth(bodies.begin()[index]);
      CheckSceneIs(name, index, actual, expected);
    }
  }

  void CheckScenesPaintLike(const std::string &name,
                            std::initializer_list<Pair<utf8_stringview, utf8_stringview>> pairs,
                            uint32 tolerance)
  {
    for (size_t index = 0; index < pairs.size(); ++index)
    {
      const auto &[body, reference] = pairs.begin()[index];
      CheckSceneIs(name, index, PaintSceneWithBoth(body).first, PaintSceneWithBoth(reference).second,
                   tolerance);
    }
  }

  void CheckScenesPaintAlike(const std::string &name,
                             std::initializer_list<Pair<utf8_stringview, utf8_stringview>> pairs)
  {
    for (size_t index = 0; index < pairs.size(); ++index)
    {
      const auto &[body, reference] = pairs.begin()[index];
      CheckSceneIs(name, index, PaintSceneWithBoth(body).first, PaintSceneWithBoth(reference).first, 2u);
    }
  }

  void SelectForFragmentPainting(web::Document &document, const char8_t *startId, uint32 startOffset,
                                 const char8_t *endId, uint32 endOffset, bool inElements)
  {
    web::Node *start = document.GetElementById(utf8_string(startId)).get();
    web::Node *end = document.GetElementById(utf8_string(endId)).get();
    if (!inElements)
    {
      start = start->FirstChild();
      end = end->FirstChild();
    }
    document.Selection().MoveTo(web::CreateContainerOffsetPosition(ShareRefPtr(start), startOffset),
                                web::CreateContainerOffsetPosition(ShareRefPtr(end), endOffset),
                                web::Affinity::Downstream);
    // The render tree's selection is set when rendering is next updated; painting doesn't update it.
    document.Selection().UpdateAppearance();
  }

  utf8_string WithImage(utf8_stringview markup, utf8_stringview image)
  {
    utf8_string filled;
    for (auto character : markup)
    {
      if (character == u8'$')
      {
        filled += image;
      }
      else
      {
        filled += character;
      }
    }
    return filled;
  }
}
