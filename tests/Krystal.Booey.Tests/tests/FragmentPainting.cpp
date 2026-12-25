#include "Krystal.Booey.Tests/FragmentPainting.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "Krystal.Booey.Tests/RepaintFixture.hpp"
#include "Krystal.Booey.Tests/ViewTestUtils.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web/CSS/HighlightApi/Highlight.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/DOM/Collections/HTMLCollection.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Ranges/StaticRange.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/FileApi/FileList.hpp"
#include "Krystal.Web/HTML/Canvas/CanvasRenderingContext2D.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Input/Internals/EventHandler.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Platform/Events/PlatformKeyboardEvent.hpp"
#include "Krystal.Web/Platform/Scrolling/Scrollbar.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarThemeAdwaita.hpp"
#include <filesystem>
#include <format>
#include <initializer_list>
#include <string>

namespace krys::boo::tests
{
  namespace
  {
    /// @brief Paints @p html with the fragment tree and with the render tree, once the elements with the ids
    /// in @p scrolls are scrolled to their positions and @p setup has run on the document.
    KRYS_NODISCARD Pair<GoldenImage, GoldenImage>
      PaintFragmentsAndRenderTree(utf8_string html, const List<Pair<utf8_string, PointI>> &scrolls = {},
                                  const Func<void(web::Document &)> &setup = {})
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

    /// @brief How much the edges of groups in SVG can differ by: the render tree clips a group to its bounds,
    /// between pixels, which fades them.
    constexpr auto FadedGroupEdges = 32u;

    /// @brief Paints @p html with the render tree and with the fragment tree, and checks they match, once the
    /// elements with the ids in @p scrolls are scrolled to their positions and @p setup has run on the
    /// document.
    void CheckFragmentPaintingMatchesRenderTree(const std::string &name, utf8_string html,
                                                const List<Pair<utf8_string, PointI>> &scrolls = {},
                                                const Func<void(web::Document &)> &setup = {},
                                                uint32 tolerance = 2u)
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

    /// @brief Adds the font whose `X` fills its em square, from 0.8em above the baseline, and whose `p` is
    /// what of that's below it.
    KRYS_NODISCARD bool AddSquareFont()
    {
      // Only the first time adds any.
      static const bool isAdded =
        View::AddFontDirectory(std::filesystem::path {KRYS_GFX_TESTS_GOLDEN_DIR} / "scenes" / "fonts") > 0;
      return isAdded;
    }

    /// @brief What the SVG images in scenes show, 100x50, and more that's above it.
    constexpr utf8_stringview SceneShapes = u8"<path d='M0 0h100v50H0z' fill='#cde'/>"
                                            u8"<circle cx='50' cy='25' r='22' fill='#c35'/>"
                                            u8"<path d='M0 0l100 50' stroke='#238' stroke-width='3'/>";
    constexpr utf8_stringview SceneShapesAbove = u8"<circle cx='50' cy='-12' r='8' fill='#3a6'/>";

    /// @brief What @p name, between two `@`s in a scene, stands for there, if anything: `picture`, a 40x20
    /// image in four colours; `dots`, a 4x4 one; `shapes` or `shapes and above`, what SVG images show; `svg
    /// <attributes>` or `svg and above <attributes>`, one with those on its root, and with a view `v`.
    KRYS_NODISCARD Maybe<utf8_string> ScenePicture(utf8_stringview name)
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

    /// @brief @p scene with what ScenePicture() says of the names in it.
    KRYS_NODISCARD utf8_string WithScenePictures(utf8_stringview scene)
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

    /// @brief Paints @p body, in a page with 8px margins and 16px text on 20px lines, with both engines.
    KRYS_NODISCARD Pair<GoldenImage, GoldenImage> PaintSceneWithBoth(utf8_stringview body)
    {
      auto html =
        utf8_string(u8"<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px 'Liberation Sans' }"
                    u8"</style>");
      html += WithScenePictures(body);
      return PaintFragmentsAndRenderTree(krys::move(html));
    }

    /// @brief Checks that @p actual, scene @p index of those called @p name, is @p expected.
    void CheckSceneIs(const std::string &name, size_t index, const GoldenImage &actual,
                      const GoldenImage &expected, uint32 tolerance = 2u)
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

    /// @brief Checks that both engines paint each of @p bodies alike.
    void CheckScenesMatchRenderTree(const std::string &name, std::initializer_list<utf8_stringview> bodies)
    {
      for (size_t index = 0; index < bodies.size(); ++index)
      {
        auto [actual, expected] = PaintSceneWithBoth(bodies.begin()[index]);
        CheckSceneIs(name, index, actual, expected);
      }
    }

    /// @brief Checks that the new pipeline paints the first of each of @p pairs, which the render tree paints
    /// wrong, as the render tree paints the second.
    /// @param tolerance How different their colours can be.
    void CheckScenesPaintLike(const std::string &name,
                              std::initializer_list<Pair<utf8_stringview, utf8_stringview>> pairs,
                              uint32 tolerance = 2u)
    {
      for (size_t index = 0; index < pairs.size(); ++index)
      {
        const auto &[body, reference] = pairs.begin()[index];
        CheckSceneIs(name, index, PaintSceneWithBoth(body).first, PaintSceneWithBoth(reference).second,
                     tolerance);
      }
    }

    /// @brief Checks that the new pipeline paints the first of each of @p pairs as it does the second.
    void CheckScenesPaintAlike(const std::string &name,
                               std::initializer_list<Pair<utf8_stringview, utf8_stringview>> pairs)
    {
      for (size_t index = 0; index < pairs.size(); ++index)
      {
        const auto &[body, reference] = pairs.begin()[index];
        CheckSceneIs(name, index, PaintSceneWithBoth(body).first, PaintSceneWithBoth(reference).first, 2u);
      }
    }
  }

  TEST_CASE("FragmentPainting: backgrounds and borders match the render tree's", "[FragmentPainting]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "blocks",
      u8R"html(<!DOCTYPE html><style>html { background: #def } div { margin: 6px; height: 20px }</style>)html"
      u8R"html(<div style="background: orange"></div>)html"
      u8R"html(<div style="background: teal; border: 4px solid navy; padding: 5px">)html"
      u8R"html(<div style="background: rgb(255 255 255 / 50%); height: 8px"></div></div>)html"
      u8R"html(<div style="border-style: solid; border-width: 2px 6px 10px 3px; )html"
      u8R"html(border-color: red green blue purple; width: 120px"></div>)html"
      u8R"html(<div style="border-top: 5px solid; color: maroon; width: 50%"></div>)html");

    // The body's background paints the canvas when the root has none.
    CheckFragmentPaintingMatchesRenderTree(
      "body-background", u8R"html(<!DOCTYPE html><body style="background: pink; margin: 20px">)html"
                         u8R"html(<div style="height: 30px; background: white"></div></body>)html");
  }

  TEST_CASE("FragmentPainting: background images match the render tree's", "[FragmentPainting]")
  {
    // Each layer is sized, positioned and tiled in its origin box, clipped to its clip box (or the text or
    // borders), under rounded corners; an inline box's run along its fragments, a row's across its cells, and
    // the canvas's from the root element's box.
    CheckFragmentPaintingMatchesRenderTree(
      "background-images",
      u8R"html(<!DOCTYPE html><style>body { margin: 6px } div { display: inline-block; width: 52px; height: 30px; margin: 2px; vertical-align: top }</style>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) no-repeat center"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) repeat-x 0 50%"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) space"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) round; background-size: 7px 7px"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) no-repeat; background-size: contain"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) no-repeat; background-size: cover"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) no-repeat 100% 100% / 12px auto content-box; padding: 4px"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) padding-box; border: 4px dashed navy"></div>)html"
      u8R"html(<div style="background: lime url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) content-box content-box; padding: 5px"></div>)html"
      u8R"html(<div style="background: linear-gradient(to right, rgb(255 0 0 / 50%), transparent), url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==), linear-gradient(red, blue); background-blend-mode: multiply"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) orange; border: 4px solid rgb(0 0 0 / 50%); border-radius: 10px"></div>)html"
      u8R"html(<div style="background: teal; border: 3px dotted; border-radius: 12px"></div>)html"
      u8R"html(<div style="background: coral; border: 6px solid navy; border-radius: 14px"></div>)html"
      u8R"html(<div style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 2px 3px; border: 5px solid rgb(0 0 255 / 40%); border-radius: 8px 0"></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "inline-backgrounds",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px; width: 200px } p { margin: 2px 0 } span { padding: 0 3px; border: 2px solid }</style>)html"
      u8R"html(<p>Some <span style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)">inline text with an image that wraps</span> here.</p>)html"
      u8R"html(<p>And <span style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==); box-decoration-break: clone">cloned in each of its pieces</span>.</p>)html"
      u8R"html(<p style="font: bold 20px 'Liberation Sans'; background: linear-gradient(90deg, red, blue); background-clip: text; color: transparent">Clipped</p>)html"
      u8R"html(<p style="background: linear-gradient(red, blue) border-area; border: 6px dashed; color: transparent; height: 10px"></p>)html");
    // The cells are whole pixels wide: the render tree softens a row's image where one ends between pixels.
    CheckFragmentPaintingMatchesRenderTree(
      "table-background-images",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { padding: 4px; border: 1px solid; width: 40px }</style>)html"
      u8R"html(<table style="border-spacing: 3px"><col style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 2px 2px"><tbody style="background: linear-gradient(to right, #fcc, #ccf)">)html"
      u8R"html(<tr style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) no-repeat 50% 0"><td>One</td><td>Two</td><td>Three</td></tr>)html"
      u8R"html(<tr><td>Four</td><td style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) no-repeat 100% 100%">Five</td><td>Six</td></tr></tbody></table>)html"
      u8R"html(<table style="border-collapse: collapse; margin-top: 4px"><tr style="background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 1px 0"><td>Seven</td><td>Eight</td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "canvas-background-image",
      u8R"html(<!DOCTYPE html><style>html { background: #eef url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) no-repeat 20px 30px } body { margin: 8px; height: 100px; border: 2px solid }</style>)html"
      u8R"html(<div style="height: 40px; margin: 10px; background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) fixed no-repeat 50% 50%; border: 1px solid"></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "body-background-image",
      u8R"html(<!DOCTYPE html><style>body { background: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) repeat-y 10px 0; margin: 8px }</style><p>The body background paints the canvas.</p>)html");
  }

  TEST_CASE("FragmentPainting: box shadows match the render tree's", "[FragmentPainting]")
  {
    // Outer shadows go under the background and inset ones over it, under the borders, following the border
    // radii; an inline box's pieces leave out the sides they don't have.
    CheckFragmentPaintingMatchesRenderTree(
      "box-shadows",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 12px } div { display: inline-block; )html"
      u8R"html(width: 50px; height: 30px; margin: 6px; background: #eee; vertical-align: top }</style>)html"
      u8R"html(<div style="box-shadow: 3px 4px navy"></div><div style="box-shadow: 0 0 6px red"></div>)html"
      u8R"html(<div style="box-shadow: 2px 2px 0 4px rgb(0 128 0 / 50%); border-radius: 8px"></div>)html"
      u8R"html(<div style="box-shadow: inset 4px 4px 6px black; border: 3px solid teal"></div>)html"
      u8R"html(<div style="box-shadow: 4px 4px orange, -3px -3px 2px purple; background: none"></div>)html"
      u8R"html(<div style="box-shadow: inset 0 0 0 5px gold, 2px 2px 3px gray; border-radius: 12px; border: 2px dashed"></div>)html"
      u8R"html(<p style="width: 200px">Some <span style="box-shadow: 2px 2px 3px red; background: yellow">inline text )html"
      u8R"html(that wraps over</span> and <span style="box-shadow: inset 0 -3px blue">inset</span>.</p>)html");
  }

  TEST_CASE("FragmentPainting: outlines match the render tree's", "[FragmentPainting]")
  {
    // Outlines go over the flow they're in, outside the border box by their offset, in their styles; an
    // inline box's wraps its pieces into one shape where they touch; `auto` draws a focus ring around a box
    // and its content.
    CheckFragmentPaintingMatchesRenderTree(
      "outlines",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 12px } div { display: inline-block; )html"
      u8R"html(width: 44px; height: 24px; margin: 8px; background: #eee; vertical-align: top }</style>)html"
      u8R"html(<div style="outline: 3px solid red"></div><div style="outline: 2px dashed navy; outline-offset: 4px"></div>)html"
      u8R"html(<div style="outline: 4px double green; outline-offset: -8px"></div>)html"
      u8R"html(<div style="outline: 3px solid rgb(0 0 255 / 50%); border-radius: 10px"></div>)html"
      u8R"html(<div style="outline: 2px auto orange"></div>)html"
      u8R"html(<p style="width: 200px; margin: 10px 0">Some <span style="outline: 2px solid purple">inline text that )html"
      u8R"html(wraps over</span> and <span style="outline: 1px dotted">dots</span>.</p>)html"
      u8R"html(<section style="outline: 2px solid teal; width: 150px">Block <b style="float: right; outline: 1px solid red">f</b></section>)html");
  }

  TEST_CASE("FragmentPainting: text decorations, shadows and emphasis marks match the render tree's",
            "[FragmentPainting]")
  {
    // Underlines and overlines go under the text, each at its decorating box's position, line-throughs over
    // it; shadows go under the text and its decorations; strokes and emphasis marks with it.
    CheckFragmentPaintingMatchesRenderTree(
      "text-decorations",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } p { margin: 4px 0 }</style>)html"
      u8R"html(<p style="text-decoration: underline">Underlined <span style="font-size: 20px">bigger</span> <a href="#">a link</a></p>)html"
      u8R"html(<p><span style="text-decoration: overline wavy red">over</span> <s>struck</s> )html"
      u8R"html(<span style="text-decoration: underline dotted blue 2px; text-underline-offset: 3px">dotted</span> )html"
      u8R"html(<span style="text-decoration: underline line-through; text-decoration-color: green">both <span style="color: red">in</span></span></p>)html"
      u8R"html(<p style="text-shadow: 2px 2px 2px gray">Shadowed <u>underline</u> <span style="text-shadow: 0 0 3px blue, 1px 1px red">two</span></p>)html"
      u8R"html(<p style="line-height: 30px"><span style="text-emphasis: filled circle red">Dots</span> )html"
      u8R"html(<span style="text-emphasis: open sesame; text-emphasis-position: under right">below</span> )html"
      u8R"html(<span style="stroke-color: navy; stroke-width: 1px; color: yellow; font-size: 20px">Stroked</span></p>)html"
      u8R"html(<p style="text-decoration: underline; text-underline-position: under">Under <sub>sub</sub> y</p>)html");
  }

  TEST_CASE("FragmentPainting: border images match the render tree's", "[FragmentPainting]")
  {
    // An image or gradient sliced into the border image area in place of the borders: stretched, repeated,
    // rounded or spaced, filling the middle, with widths and outsets of its own, around blocks and inline
    // boxes.
    CheckFragmentPaintingMatchesRenderTree(
      "border-images",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 12px } div { display: inline-block; )html"
      u8R"html(width: 36px; height: 22px; margin: 6px; vertical-align: top; border: 6px solid red; )html"
      u8R"html(border-image-source: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) }</style>)html"
      u8R"html(<div style="border-image-slice: 3"></div><div style="border-image-slice: 3; border-image-repeat: repeat"></div>)html"
      u8R"html(<div style="border-image-slice: 3 fill; border-image-repeat: round"></div>)html"
      u8R"html(<div style="border-image-slice: 2; border-image-repeat: space; border-image-width: 10px"></div>)html"
      u8R"html(<div style="border-image-slice: 3; border-image-outset: 4px"></div>)html"
      u8R"html(<div style="border-image: linear-gradient(red, blue) 10 / 8px"></div>)html"
      u8R"html(<div style="border-image: repeating-linear-gradient(45deg, green 0 3px, yellow 3px 6px) 6 round; border-style: dashed"></div>)html"
      u8R"html(<p style="width: 200px; margin: 6px 0">Some <span style="border: 4px solid; border-image: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 3 repeat">inline )html"
      u8R"html(text that wraps</span> over.</p>)html"
      u8R"html(<p style="width: 110px; margin: 0">Split <span style="border: 4px solid; border-image: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 3 round; )html"
      u8R"html(border-image-outset: 2px">across two lines</span> here.</p>)html");
  }

  TEST_CASE("FragmentPainting: cross-faded images match the render tree's", "[FragmentPainting]")
  {
    // A cross-fade of images and gradients as a background, a border image and a list marker. (As content,
    // the render tree lays it out empty: its cross-fade doesn't tell it when its images load.)
    CheckFragmentPaintingMatchesRenderTree(
      "cross-fades",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 12px } div { display: inline-block; )html"
      u8R"html(width: 50px; height: 30px; margin: 6px; vertical-align: top }</style>)html"
      u8R"html(<div style="background: cross-fade(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 30%, linear-gradient(red, blue))"></div>)html"
      u8R"html(<div style="background: cross-fade(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==), url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 50%) 0 0 / 16px 16px"></div>)html"
      u8R"html(<div style="border: 6px solid; border-image: cross-fade(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 60%, linear-gradient(green, yellow)) 3"></div>)html"
      u8R"html(<ul style="margin: 4px 0"><li style="list-style-image: cross-fade(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 40%, url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==))">marker</li></ul>)html");
  }

  TEST_CASE("FragmentPainting: overflow clipping matches the render tree's", "[FragmentPainting]")
  {
    // A box that clips its overflow clips its content to its padding box, rounded by its border radii, or
    // along one axis for `overflow: clip`; positioned boxes in it are clipped unless their containing block
    // is outside it. It's painted whole after the flow it's in, as the render tree paints it as a layer.
    CheckFragmentPaintingMatchesRenderTree(
      "overflow",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } .o { width: 60px; height: 40px; )html"
      u8R"html(border: 3px solid teal; background: #eef; margin: 4px; display: inline-block; vertical-align: top } )html"
      u8R"html(.w { width: 90px; height: 60px; background: orange }</style>)html"
      u8R"html(<div class=o style="overflow: hidden"><div class=w>Clipped text runs on</div></div>)html"
      u8R"html(<div class=o style="overflow: hidden; border-radius: 16px"><div class=w></div></div>)html"
      u8R"html(<div class=o style="overflow-x: clip"><div class=w>Wide</div></div>)html"
      u8R"html(<div class=o style="overflow: hidden; position: relative"><div class=w style="position: absolute; left: 20px; top: 10px"></div></div>)html"
      u8R"html(<div class=o style="overflow: hidden"><div class=w style="position: absolute; margin: 10px 0 0 20px; background: rgb(0 128 0 / 50%)"></div>)html"
      u8R"html(<div class=w style="position: relative; left: 10px; background: purple"></div></div>)html"
      u8R"html(<div class=o style="contain: paint"><div class=w style="background: pink">Contained</div></div>)html"
      u8R"html(<p style="margin: 4px 0">Text under <span class=o style="overflow: hidden; margin-left: -40px">over it</span> )html"
      u8R"html(and <span style="float: right; overflow: hidden; width: 30px; height: 20px; background: gold">floated</span></p>)html");
  }

  TEST_CASE("FragmentPainting: clip paths and clip match the render tree's", "[FragmentPainting]")
  {
    // A clip path clips a box and everything in it to a basic shape in its reference box, or to the rounded
    // rect of a box; `clip` clips an absolutely positioned box and everything in it to a rect. (On an inline
    // box, a clip path's reference box is its pieces' bounds, where the render tree's is its layer's, which
    // comes out narrower: https://github.com/w3c/csswg-drafts/issues/6383.)
    CheckFragmentPaintingMatchesRenderTree(
      "clip-paths",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } .c { width: 36px; height: 28px; )html"
      u8R"html(border: 4px solid teal; padding: 4px; margin: 4px; background: orange; display: inline-block; )html"
      u8R"html(vertical-align: top }</style>)html"
      u8R"html(<div class=c style="clip-path: circle(40%)">Circle</div>)html"
      u8R"html(<div class=c style="clip-path: polygon(0 0, 100% 50%, 0 100%) content-box">Tri</div>)html"
      u8R"html(<div class=c style="clip-path: inset(5px 10px round 8px) padding-box"></div>)html"
      u8R"html(<div class=c style="clip-path: ellipse(50% 30%) margin-box"></div>)html"
      u8R"html(<div class=c style="clip-path: padding-box; border-radius: 14px"></div>)html"
      u8R"html(<div class=c style="clip-path: margin-box; border-radius: 10px"></div>)html"
      u8R"html(<div class=c style="clip-path: circle(50%); position: relative"><div style="position: absolute; left: 30px; )html"
      u8R"html(top: 20px; width: 50px; height: 50px; background: purple"></div></div>)html"
      u8R"html(<div style="position: absolute; left: 190px; top: 125px; width: 80px; height: 60px; background: pink; )html"
      u8R"html(clip: rect(10px, 60px, 50px, auto)"><div style="position: absolute; left: 30px; top: 30px; width: 60px; )html"
      u8R"html(height: 40px; background: navy"></div></div>)html");
  }

  TEST_CASE("FragmentPainting: masks match the render tree's", "[FragmentPainting]")
  {
    // A mask's layers, like a background's, and its mask border mask a box and everything in it: by alpha
    // or luminance, each layer combined with those below by its composite operator; an inline box's piece
    // by piece.
    CheckFragmentPaintingMatchesRenderTree(
      "masks",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } .m { width: 44px; height: 30px; )html"
      u8R"html(border: 3px solid teal; margin: 4px; background: orange; display: inline-block; vertical-align: top }</style>)html"
      u8R"html(<div class=m style="mask: linear-gradient(black, transparent)">Fade</div>)html"
      u8R"html(<div class=m style="mask: radial-gradient(black 40%, transparent 41%)"></div>)html"
      u8R"html(<div class=m style="mask: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 0 0 / 12px 12px"></div>)html"
      u8R"html(<div class=m style="mask: linear-gradient(white, black) luminance"></div>)html"
      u8R"html(<div class=m style="mask: linear-gradient(90deg, black, transparent), linear-gradient(black, transparent); )html"
      u8R"html(mask-composite: intersect"></div>)html"
      u8R"html(<div class=m style="mask: linear-gradient(black, black) content-box, linear-gradient(black, black) 0 0 / 10px 10px )html"
      u8R"html(no-repeat; mask-composite: exclude; padding: 4px"></div>)html"
      u8R"html(<div class=m style="mask-border: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 3 / 8px round"></div>)html"
      u8R"html(<p style="width: 150px; margin: 4px 0">Some <span style="mask: linear-gradient(90deg, black, transparent); )html"
      u8R"html(background: gold">masked inline text that wraps</span> on.</p>)html");
  }

  TEST_CASE("FragmentPainting: filters match the render tree's", "[FragmentPainting]")
  {
    // A filter applies to a box and everything in it, drawn into its bounds and as far past them as the
    // filter draws: colour functions, blurs and drop shadows, in order, and SVG filters it references. (An
    // inline box's bounds are its pieces' and what's in them; the render tree's come out narrower and cut
    // its content short.)
    CheckFragmentPaintingMatchesRenderTree(
      "css-filters",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 10px } .f { width: 44px; height: 30px; )html"
      u8R"html(border: 3px solid teal; margin: 6px; background: orange; display: inline-block; vertical-align: top }</style>)html"
      u8R"html(<svg width=0 height=0 style="position: absolute"><filter id=s><feColorMatrix type=hueRotate values=90 />)html"
      u8R"html(</filter></svg>)html"
      u8R"html(<div class=f style="filter: grayscale(1)">Grey</div>)html"
      u8R"html(<div class=f style="filter: blur(2px)"></div>)html"
      u8R"html(<div class=f style="filter: drop-shadow(3px 3px 2px navy)"></div>)html"
      u8R"html(<div class=f style="filter: sepia(1) brightness(0.8) contrast(1.5)"></div>)html"
      u8R"html(<div class=f style="filter: invert(1) opacity(0.5)"></div>)html"
      u8R"html(<div class=f style="filter: hue-rotate(120deg) saturate(3)"><div style="width: 20px; height: 20px; )html"
      u8R"html(background: blue; position: relative; left: 30px"></div></div>)html"
      u8R"html(<div class=f style="filter: url(#s)"></div>)html");
  }

  TEST_CASE("FragmentPainting: scrollbars match the render tree's", "[FragmentPainting]")
  {
    // A scroll container's scrollbars sit inside its borders, over its background, with thumbs for how much
    // of its content shows; its content is clipped out of them, and they leave a corner between them, which
    // a resizer takes.
    CheckFragmentPaintingMatchesRenderTree(
      "scrollbars",
      u8R"html(<!DOCTYPE html><style>body { font: 12px "Liberation Sans"; margin: 6px } .s { width: 62px; height: 50px; )html"
      u8R"html(border: 2px solid teal; margin: 3px; background: lightyellow; display: inline-block; vertical-align: top; )html"
      u8R"html(line-height: 14px } .w { width: 150px; height: 8px; background: coral }</style>)html"
      u8R"html(<div class=s style="overflow: scroll">Hi</div>)html"
      u8R"html(<div class=s style="overflow: auto">One two three four five six seven</div>)html"
      u8R"html(<div class=s style="overflow: auto"><div class=w></div>x</div>)html"
      u8R"html(<div class=s style="overflow: auto"><div class=w></div><div style="height: 60px; width: 30px; background: plum"></div></div>)html"
      u8R"html(<div class=s style="overflow: auto; direction: rtl"><div class=w></div><div style="height: 60px; width: 30px; background: plum"></div></div>)html"
      u8R"html(<div class=s style="overflow: auto; scrollbar-color: navy pink"><div class=w></div><div style="height: 60px"></div></div>)html"
      u8R"html(<div class=s style="overflow: scroll; scrollbar-width: thin">Thin bars here</div>)html"
      u8R"html(<div class=s style="overflow: auto; resize: both">Resize me</div>)html"
      u8R"html(<div class=s style="overflow: hidden; resize: both">Hidden</div>)html");
  }

  TEST_CASE("FragmentPainting: scroll containers' stacking contexts match the render tree's",
            "[FragmentPainting]")
  {
    // A scroll container that's a stacking context clips the layers in it out of its scrollbars too.
    CheckFragmentPaintingMatchesRenderTree(
      "scrollbars-stacking",
      u8R"html(<!DOCTYPE html><div style="overflow: scroll; position: relative; z-index: 1; width: 80px; height: 60px; )html"
      u8R"html(border: 2px solid teal; margin: 10px; background: lightyellow"><div style="position: absolute; )html"
      u8R"html(right: -15px; bottom: -15px; width: 40px; height: 40px; background: blue"></div></div>)html");
  }

  TEST_CASE("FragmentPainting: scrolled content matches the render tree's", "[FragmentPainting]")
  {
    // Scrolling moves a scroll container's content, and the layers it contains, back within its clip, and
    // its thumbs along; layers positioned outside it stay put.
    CheckFragmentPaintingMatchesRenderTree(
      "scrolled",
      u8R"html(<!DOCTYPE html><style>body { font: 12px "Liberation Sans"; margin: 6px; position: relative } )html"
      u8R"html(.s { width: 62px; height: 50px; border: 2px solid teal; margin: 3px; background: lightyellow; )html"
      u8R"html(display: inline-block; vertical-align: top; overflow: auto; line-height: 14px } )html"
      u8R"html(.w { width: 150px; height: 8px; background: linear-gradient(90deg, coral, navy) }</style>)html"
      u8R"html(<div class=s id=v>One two three four five six seven eight nine</div>)html"
      u8R"html(<div class=s id=h><div class=w></div>x</div>)html"
      u8R"html(<div class=s id=r style="direction: rtl"><div class=w></div>x</div>)html"
      u8R"html(<div class=s id=p style="position: relative"><div style="height: 30px; background: plum"></div>)html"
      u8R"html(<div style="position: absolute; top: 40px; left: 5px; width: 20px; height: 20px; background: green"></div>)html"
      u8R"html(<div style="height: 60px"></div></div>)html"
      u8R"html(<div class=s id=o><div style="height: 70px"></div><div style="position: absolute; top: 80px; left: 20px; )html"
      u8R"html(width: 20px; height: 20px; background: red"></div></div>)html"
      u8R"html(<div class=s id=n><div class=s id=i style="width: 40px; height: 40px">a b c d e f g h</div>)html"
      u8R"html(<div style="height: 40px"></div></div>)html"
      u8R"html(<div class=s id=z style="position: relative; z-index: 1"><div style="height: 30px; background: plum"></div>)html"
      u8R"html(<div style="position: absolute; top: 45px; left: 5px; width: 20px; height: 20px; background: green"></div>)html"
      u8R"html(<div style="height: 60px"></div></div>)html",
      {{u8"v", {0, 20}},
       {u8"h", {40, 0}},
       {u8"r", {-40, 0}},
       {u8"p", {0, 25}},
       {u8"o", {0, 30}},
       {u8"n", {0, 15}},
       {u8"i", {0, 10}},
       {u8"z", {0, 25}}});
  }

  TEST_CASE("FragmentPainting: overlay scrollbars match the render tree's", "[FragmentPainting]")
  {
    // Overlay scrollbars take no room and are painted over everything else once it's painted, within the
    // clips of the boxes they're in, as far as they've faded in; they leave no corner, and a resizer is
    // painted with them.
    web::ScrollbarThemeAdwaita::SetUsesOverlayScrollbars(true);
    auto classic = MakeScopeExit([] { web::ScrollbarThemeAdwaita::SetUsesOverlayScrollbars(false); });
    CheckFragmentPaintingMatchesRenderTree(
      "overlay-scrollbars",
      u8R"html(<!DOCTYPE html><style>body { font: 12px "Liberation Sans"; margin: 6px } .s { width: 62px; height: 50px; )html"
      u8R"html(border: 2px solid teal; margin: 3px; background: lightyellow; display: inline-block; vertical-align: top; )html"
      u8R"html(line-height: 14px } .w { width: 150px; height: 8px; background: coral }</style>)html"
      u8R"html(<div class=s style="overflow: scroll">Hi</div>)html"
      u8R"html(<div class=s id=v style="overflow: auto">One two three four five six seven</div>)html"
      u8R"html(<div class=s style="overflow: auto"><div class=w></div><div style="height: 60px"></div></div>)html"
      u8R"html(<div class=s style="overflow: auto; direction: rtl"><div class=w></div>x</div>)html"
      u8R"html(<div class=s style="overflow: auto; resize: both">Resize me</div>)html"
      u8R"html(<div class=s style="overflow: hidden"><div class=s style="overflow: auto; margin-left: 30px">)html"
      u8R"html(a b c d e f g h i j</div></div>)html"
      u8R"html(<div class=s style="overflow: auto; position: relative; z-index: 2">a b c d e f g h i j k l</div>)html"
      u8R"html(<div style="position: relative; z-index: 3; margin-top: -40px; height: 30px; background: plum"></div>)html",
      {{u8"v", {0, 14}}});
  }

  TEST_CASE("FragmentPainting: viewport scrollbars match the render tree's", "[FragmentPainting]")
  {
    // A document overflowing the viewport gets the view's scrollbars, which take room from the initial
    // containing block and show the root's background under them; scrolled, everything but what's fixed to
    // the viewport moves.
    auto html =
      u8R"html(<!DOCTYPE html><style>html { background: linear-gradient(lightblue, white) } body { margin: 6px; )html"
      u8R"html(font: 12px "Liberation Sans" }</style>)html"
      u8R"html(<div style="width: 360px; height: 260px; background: repeating-linear-gradient(45deg, coral 0 10px, )html"
      u8R"html(gold 10px 20px)">Some text</div>)html"
      u8R"html(<div style="position: fixed; right: 10px; bottom: 10px; width: 40px; height: 30px; background: navy"></div>)html"
      u8R"html(<div style="position: absolute; left: 100px; top: 120px; width: 40px; height: 30px; background: green"></div>)html";
    CheckFragmentPaintingMatchesRenderTree("viewport-scrollbars", html);
    CheckFragmentPaintingMatchesRenderTree("viewport-scrolled", html, {{u8"", {30, 45}}});
  }

  TEST_CASE("FragmentPainting: border styles match the render tree's", "[FragmentPainting]")
  {
    // Each side paints in its style, joined at the corners, following the border radii; inline boxes leave
    // the sides out where they continue on another line, and collapsed borders paint each style too.
    CheckFragmentPaintingMatchesRenderTree(
      "border-styles",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } div { display: inline-block; )html"
      u8R"html(width: 40px; height: 16px; margin: 2px; border: 6px navy; color: teal }</style>)html"
      u8R"html(<div style="border-style: dotted"></div><div style="border-style: dashed"></div>)html"
      u8R"html(<div style="border-style: double"></div><div style="border-style: groove"></div>)html"
      u8R"html(<div style="border-style: ridge"></div><div style="border-style: inset"></div>)html"
      u8R"html(<div style="border-style: outset"></div><div style="border-style: solid dashed double dotted; )html"
      u8R"html(border-color: red green blue orange"></div><div style="border: 4px solid; border-radius: 10px"></div>)html"
      u8R"html(<div style="border: 5px dashed rgb(255 0 0 / 50%); border-radius: 6px 12px"></div>)html"
      u8R"html(<p style="width: 180px; margin: 4px 0">Some <span style="border: 3px dotted purple">inline text )html"
      u8R"html(that wraps</span> <span style="border: 4px double">x</span></p>)html"
      u8R"html(<table style="border-collapse: collapse"><tr><td style="border: 4px dashed red">a</td>)html"
      u8R"html(<td style="border: 6px double blue">b</td><td style="border: 4px groove green">c</td>)html"
      u8R"html(<td style="border: 3px dotted">d</td><td style="border: 4px inset orange">e</td></tr></table>)html");
  }

  TEST_CASE("FragmentPainting: text and inline boxes match the render tree's", "[FragmentPainting]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "text",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans" } p { margin: 4px }</style>)html"
      u8R"html(<p>Plain text that wraps across more than one line in this narrow view.</p>)html"
      u8R"html(<p style="color: green; text-align: center; line-height: 24px">Centred, green and spaced.</p>)html"
      u8R"html(<p>Some <span style="background: yellow; border: 2px solid red; padding: 0 4px">inline )html"
      u8R"html(boxes that wrap over the end of the line</span> and <b style="color: blue">bold</b> text.</p>)html"
      u8R"html(<div style="background: #333; color: white; padding: 6px; border: 3px solid gold">)html"
      u8R"html(Text in a <span style="font-size: 20px">box</span>.</div>)html");
  }

  TEST_CASE("FragmentPainting: floats match the render tree's", "[FragmentPainting]")
  {
    // The floats paint over the following blocks' backgrounds, and under the text around them.
    CheckFragmentPaintingMatchesRenderTree(
      "floats",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px })html"
      u8R"html(.l { float: left; background: orange; border: 2px solid brown; padding: 4px; margin: 0 6px 4px 0 })html"
      u8R"html(.r { float: right; width: 60px; height: 50px; background: rgb(0 128 255 / 60%) }</style>)html"
      u8R"html(<div class=l>Left float</div><div class=r></div>)html"
      u8R"html(<p style="background: #eee; margin: 0">Text that wraps around the floats on both sides of it, )html"
      u8R"html(and carries on under them.</p>)html"
      u8R"html(<div style="clear: both; background: pink; border: 1px solid">Cleared <span style="float: right; )html"
      u8R"html(color: white; background: green">inline float</span>block.</div>)html");
  }

  TEST_CASE("FragmentPainting: inline-blocks match the render tree's", "[FragmentPainting]")
  {
    // Each inline-block paints whole where its line puts it, over the text before it and under the text
    // after.
    CheckFragmentPaintingMatchesRenderTree(
      "inline-blocks",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px })html"
      u8R"html(.ib { display: inline-block; background: orange; border: 2px solid brown; padding: 3px }</style>)html"
      u8R"html(<p style="background: #eee">Text with <span class=ib>an inline<br>block</span> on its baseline, )html"
      u8R"html(<span class=ib style="width: 60px; height: 30px; background: teal; overflow: hidden"></span> and )html"
      u8R"html(<span class=ib style="margin-left: -20px; background: rgb(0 0 255 / 50%)">over<span )html"
      u8R"html(style="float: right; background: pink">float</span></span> the rest.</p>)html");
  }

  TEST_CASE("FragmentPainting: images match the render tree's", "[FragmentPainting]")
  {
    // Images paint into their content boxes, at their natural size or scaled, after the floats.
    CheckFragmentPaintingMatchesRenderTree(
      "images",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px })html"
      u8R"html(img { background: yellow }</style>)html"
      u8R"html(<p>An <img src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg=="> image )html"
      u8R"html(and <img style="width: 32px; border: 3px solid navy; padding: 2px" )html"
      u8R"html(src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg=="> a scaled one.</p>)html"
      u8R"html(<img style="display: block; width: 64px; height: 24px; margin: 0 auto" )html"
      u8R"html(src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html");
    // object-fit sizes the image in the content box and object-position places it there, clipped to it;
    // image-rendering picks its interpolation.
    CheckFragmentPaintingMatchesRenderTree(
      "object-fit",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px } img { width: 48px; height: 24px; margin: 2px; )html"
      u8R"html(background: yellow; border: 1px solid }</style>)html"
      u8R"html(<img style="object-fit: fill" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: contain" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: cover" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: none" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: scale-down" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: contain; object-position: 0 0" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: cover; object-position: 100% 20%" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: none; object-position: -3px 5px" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="object-fit: fill; image-rendering: pixelated" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==">)html");
    CheckFragmentPaintingMatchesRenderTree(
      "generated-content",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } p::before { content: "Before "; )html"
      u8R"html(color: #a33 } p::after { content: " " url("data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==") " after"; )html"
      u8R"html(background: #ffd } div::before { content: "Block"; display: block; border: 2px solid #357 }</style>)html"
      u8R"html(<p>Paragraph</p><div>Division</div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "missing-images",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px }</style>)html"
      u8R"html(<p>Alt <img src="data:image/png;base64,AAAA" alt="Alternative"> broken )html"
      u8R"html(<img src="data:image/png;base64,AAAA"> empty <img src="data:image/png;base64,AAAA" alt=""> end</p>)html"
      u8R"html(<p><img src="data:image/png;base64,AAAA" style="width: 60px; height: 40px; border: 2px solid navy"> )html"
      u8R"html(<img src="data:image/png;base64,AAAA" alt="Too long to fit" style="width: 40px"></p>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "list-image-markers",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } ul { list-style-image: )html"
      u8R"html(url("data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==") })html"
      u8R"html(</style><ul><li>Outside</li><li style="list-style-position: inside">Inside</li></ul>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "list-gradient-markers",
      u8R"html(<!DOCTYPE html><style>body { font: 40px "Liberation Sans"; margin: 8px } ul { list-style-image: )html"
      u8R"html(linear-gradient(red, currentcolor); color: blue }</style><ul><li>Outside</li>)html"
      u8R"html(<li style="list-style-position: inside">Inside</li></ul>)html");
  }

  TEST_CASE("FragmentPainting: blocks inside inline boxes match the render tree's", "[FragmentPainting]")
  {
    // The inline box's pieces around a block are painted on the lines before and after it.
    CheckFragmentPaintingMatchesRenderTree(
      "blocks-in-inline-boxes",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } span { border: 2px solid red; )html"
      u8R"html(background: yellow; padding: 0 4px } div { background: lightblue; border: 1px solid; margin: 3px 0 } p { margin: 0 })html"
      u8R"html(</style><p>Before <span>start <em style="color: green">em <div>Block one</div> after</em> more)html"
      u8R"html(<div>Block two</div></span> end</p><p><span><div>Alone</div></span></p>)html");
    // Not on the lines of the blocks, whose own backgrounds show.
    CheckFragmentPaintingMatchesRenderTree(
      "blocks-in-inline-box-background",
      u8R"html(<!DOCTYPE html><style>body { font: 12px/16px "Liberation Sans"; margin: 8px } .b { height: 20px; background: #3a6 }</style>)html"
      u8R"html(<div style="width: 200px"><span style="background: #fc8">Text <div class=b></div>more <div style="height: 12px"></div>after</span></div>)html");
  }

  TEST_CASE("FragmentPainting: list markers match the render tree's", "[FragmentPainting]")
  {
    // A nested list's first line holds its items' markers and those of the items it starts in.
    CheckFragmentPaintingMatchesRenderTree(
      "nested-list-markers",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } ul, ol { margin: 4px 0 })html"
      u8R"html(</style><ol><li><ul><li><ol type=a><li>three markers</li></ol></li></ul></li><li>next</li></ol>)html");

    // Bullets are drawn as shapes, and other markers as text, before the items' content.
    CheckFragmentPaintingMatchesRenderTree(
      "lists",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } ul, ol { margin: 4px 0 })html"
      u8R"html(</style><ul><li>Disc</li><li style="list-style-type: circle; color: blue">Circle</li>)html"
      u8R"html(<li style="list-style-type: square; color: green">Square</li></ul>)html"
      u8R"html(<ol start=9><li>Nine</li><li style="list-style-type: lower-alpha">Letter</li></ol>)html"
      u8R"html(<ul style="list-style-position: inside; background: #eee"><li>Inside</li>)html"
      u8R"html(<li style="list-style-type: '92  '">Arrow</li></ul>)html");
  }

  TEST_CASE("FragmentPainting: tables match the render tree's", "[FragmentPainting]")
  {
    // A table's and its cells' backgrounds and borders, with the spacing between the cells, and their
    // content aligned in them.
    CheckFragmentPaintingMatchesRenderTree(
      "tables",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 1px solid })html"
      u8R"html(</style><table style="border: 3px solid navy; background: #eef; border-spacing: 4px">)html"
      u8R"html(<thead><tr><td style="background: #fc8">Head</td><td style="background: #8cf">Second</td></tr>)html"
      u8R"html(</thead><tr style="height: 40px"><td style="vertical-align: top">Top</td>)html"
      u8R"html(<td style="border-color: green">Middle<br>two</td></tr>)html"
      u8R"html(<tr><td style="vertical-align: bottom; height: 30px">Bottom</td><td></td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-spans",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 1px solid })html"
      u8R"html(</style><table><tr><td rowspan=2 style="background: #fc8">Tall<br>cell</td>)html"
      u8R"html(<td colspan=2 style="background: #8cf">Wide cell</td></tr><tr><td>A</td><td>B</td></tr>)html"
      u8R"html(<tr><td colspan=3 style="text-align: center">All three</td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-collapsed-borders",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px })html"
      u8R"html(table { border-collapse: collapse; border: 4px solid navy } td { border: 1px solid gray; padding: 3px })html"
      u8R"html(</style><table><tr style="background: #eef"><td style="border-right: 5px solid red">One</td>)html"
      u8R"html(<td style="background: #fc8">Two</td><td>Three</td></tr><tr><td colspan=2 style="border-top: 3px solid green">)html"
      u8R"html(Wide</td><td style="border-style: hidden">Hidden</td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-backgrounds",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 1px solid })html"
      u8R"html(</style><p>Before <table style="display: inline-table; background: #eee"><tr><td>Inline</td></tr></table> after</p>)html"
      u8R"html(<table style="border: 2px solid; background: #ddf"><caption style="background: #ffc">Caption</caption>)html"
      u8R"html(<colgroup style="background: #fcc"><col><col style="background: #cfc"></colgroup>)html"
      u8R"html(<tbody style="background: #ccf"><tr><td>One</td><td>Two</td><td>Three</td></tr>)html"
      u8R"html(<tr style="background: #fcf"><td>Four</td><td style="background: #fff">Five</td><td>Six</td></tr></tbody>)html"
      u8R"html(<caption style="caption-side: bottom">Below</caption></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "text-transform",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px }</style>)html"
      u8R"html(<p style="text-transform: uppercase">upper <span>case</span></p><p style="text-transform: capitalize">)html"
      u8R"html(each word be<b>gins</b> big</p><p style="text-transform: lowercase">QUIET Please</p>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-right-to-left",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } table { direction: rtl; )html"
      u8R"html(margin-bottom: 6px } td { border: 1px solid #357; padding: 3px }</style><table><col style="background: #fc8">)html"
      u8R"html(<tr><td>One</td><td colspan=2>Two wide</td></tr><tr><td>A</td><td>B</td><td>C</td></tr></table>)html"
      u8R"html(<table style="border-collapse: collapse; border: 4px solid #a33"><tr><td style="border-right: 6px solid #3a3">)html"
      u8R"html(Start</td><td style="border-left: 5px solid #33a">Middle</td><td>End</td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-visibility",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 2px solid #357; )html"
      u8R"html(background: #fc8 } table { margin-bottom: 6px }</style><table><tr><td>One</td><td>Two</td></tr>)html"
      u8R"html(<tr style="visibility: collapse; background: #8cf"><td>Gone</td><td>Too</td></tr><tr><td>Three</td>)html"
      u8R"html(<td style="visibility: hidden">Hidden</td></tr></table>)html"
      u8R"html(<table style="border-collapse: collapse"><tr><td>A</td><td style="visibility: hidden">B</td><td>C</td></tr></table>)html"
      u8R"html(<div style="visibility: hidden; border: 3px solid red; background: pink">Hidden <span )html"
      u8R"html(style="visibility: visible; border: 1px solid">shown</span> <img style="width: 10px; height: 10px; )html"
      u8R"html(background: blue"></div><ul style="visibility: hidden"><li>item</li></ul>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-empty-cells",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 2px solid #357; )html"
      u8R"html(background: #fc8; width: 40px; height: 20px } table { empty-cells: hide; margin-bottom: 6px })html"
      u8R"html(</style><table><tr style="background: #8cf"><td>A</td><td></td><td> </td><td><span></span></td></tr></table>)html"
      u8R"html(<table style="border-collapse: collapse"><tr><td>A</td><td></td></tr></table>)html"
      u8R"html(<table style="empty-cells: show"><tr><td></td><td>B</td></tr></table>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "table-fixed-layout",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } td { border: 1px solid })html"
      u8R"html(</style><table style="table-layout: fixed; width: 260px; background: #eef"><col style="width: 60px">)html"
      u8R"html(<tr><td style="background: #fc8">A long first cell</td><td style="width: 30%">Second</td><td>Third</td></tr>)html"
      u8R"html(<tr><td colspan=2>Wide</td><td style="background: #8cf">Last</td></tr></table>)html");
  }

  TEST_CASE("FragmentPainting: boxes in positioned inline boxes match the render tree's",
            "[FragmentPainting]")
  {
    // A positioned inline box contains the absolutely positioned boxes in it, across its lines.
    CheckFragmentPaintingMatchesRenderTree(
      "positioned-inline",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px; width: 160px } span { )html"
      u8R"html(position: relative; background: yellow; border: 2px solid } b { position: absolute; )html"
      u8R"html(background: rgb(0 128 0 / 60%) }</style><p><span>Across two lines of the text)html"
      u8R"html(<b style="left: 0; right: 0; top: 0; bottom: 0"></b></span></p>)html"
      u8R"html(<p>More <span style="left: 10px">inline<b style="right: -20px; top: 5px; width: 30px; height: 20px">)html"
      u8R"html(</b></span></p>)html");
  }

  TEST_CASE("FragmentPainting: stacking contexts match the render tree's", "[FragmentPainting]")
  {
    // Opacity, transforms and blend modes paint a box as a layer in z-order, its content grouped; a
    // relatively positioned inline box paints over the content after it. (The render tree doesn't paint an
    // inline box with opacity at all, so there's none here.)
    CheckFragmentPaintingMatchesRenderTree(
      "stacking-contexts",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } div { width: 60px; height: 20px } p { margin: 4px 0 })html"
      u8R"html(</style><div style="background: red; opacity: 0.5"><div style="background: blue; width: 30px; )html"
      u8R"html(margin-left: 20px"></div></div><div style="background: orange; margin-top: -10px"></div>)html"
      u8R"html(<div style="background: teal; transform: translate(80px, -50px) rotate(20deg); border: 2px solid">Turned</div>)html"
      u8R"html(<div style="background: rgb(0 200 0); transform: scale(0.5); transform-origin: 0 0"></div>)html"
      u8R"html(<div style="background: gold; mix-blend-mode: multiply; margin-top: -10px; width: 100px"></div>)html"
      u8R"html(<div style="position: relative; z-index: -1; background: pink; margin-top: -20px"></div>)html"
      u8R"html(<p>Text <span style="position: relative; left: 30px; background: yellow">moved over</span> after it</p>)html");
  }

  TEST_CASE("FragmentPainting: the root stacking context matches the render tree's", "[FragmentPainting]")
  {
    // The root element establishes the root stacking context: its background, on the canvas, and its borders
    // go under the boxes with negative z-indices, and the body's background over them.
    CheckFragmentPaintingMatchesRenderTree(
      "root-stacking-context",
      u8R"html(<!DOCTYPE html><style>html { background: #def; border: 8px solid navy } body { margin: 8px; )html"
      u8R"html(background: lightyellow; height: 60px } div { position: absolute; width: 60px; height: 40px }</style>)html"
      u8R"html(<div style="z-index: -1; background: rgb(255 0 0 / 70%); left: 0; top: 0"></div>)html"
      u8R"html(<div style="z-index: -2; background: green; left: 40px; top: 20px"></div>)html"
      u8R"html(<div style="z-index: 1; background: rgb(0 0 255 / 50%); left: 80px; top: 30px"></div>)html");
  }

  TEST_CASE("FragmentPainting: sticky boxes match the render tree's", "[FragmentPainting]")
  {
    // Sticky boxes move into the viewport, or their scroll container, and paint over the boxes after them.
    // (The render tree measures a sticky inline box in whole pixels, so this one starts at one.)
    CheckFragmentPaintingMatchesRenderTree(
      "sticky",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } section { width: 200px; )html"
      u8R"html(height: 70px; margin-bottom: 4px; background: #eee } .s { position: sticky; height: 20px; )html"
      u8R"html(background: rgb(0 128 255 / 70%) }</style>)html"
      u8R"html(<section><div class=s style="top: 30px">Sticky</div><div style="background: orange; height: 30px">)html"
      u8R"html(After</div></section><section style="overflow: hidden; padding: 4px; height: 40px">)html"
      u8R"html(<div class=s style="top: 10px; left: 30px; width: 100px">Scroller</div></section>)html"
      u8R"html(<p style="margin: 0"><span style="position: sticky; left: 150px; background: yellow">inline</span> xx</p>)html");
  }

  TEST_CASE("FragmentPainting: scrolled sticky boxes match the render tree's", "[FragmentPainting]")
  {
    // Scrolling moves sticky boxes to keep them in their scrollports, as far as their containing blocks let
    // them: the viewport's and a scroll container's.
    CheckFragmentPaintingMatchesRenderTree(
      "sticky-scrolled",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px; height: 600px } )html"
      u8R"html(.s { position: sticky; height: 20px; background: rgb(0 128 255 / 70%) }</style>)html"
      u8R"html(<div style="height: 120px; background: #eee"><div class=s style="top: 5px">Page</div></div>)html"
      u8R"html(<div id=c style="overflow: auto; width: 160px; height: 80px; background: lightyellow">)html"
      u8R"html(<div style="height: 30px"></div><div class=s style="top: 0">Scroller</div>)html"
      u8R"html(<div style="height: 140px; background: linear-gradient(coral, gold)"></div></div>)html"
      u8R"html(<p style="width: 160px">Some <span style="position: sticky; top: 10px; background: yellow">inline</span></p>)html",
      {{u8"", {0, 60}}, {u8"c", {0, 50}}});
  }

  TEST_CASE("FragmentPainting: flex items match the render tree's", "[FragmentPainting]")
  {
    // Flex items paint whole, in their order, over the container's block flow; one with a z-index is a
    // stacking context of its own, painted with the positioned boxes, though it isn't positioned.
    CheckFragmentPaintingMatchesRenderTree(
      "flex",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } section { display: flex; )html"
      u8R"html(width: 260px; margin-bottom: 6px; padding: 4px; background: #eee; gap: 6px } )html"
      u8R"html(section > div { border: 2px solid navy; padding: 3px }</style>)html"
      u8R"html(<section style="height: 50px; align-items: center"><div style="flex: 1; background: coral">One</div>)html"
      u8R"html(<div style="order: -1; background: gold; height: 30px">Two</div><div style="background: lightgreen; )html"
      u8R"html(margin-left: -30px; align-self: stretch">Three, overlapping</div></section>)html"
      u8R"html(<section style="flex-wrap: wrap; justify-content: space-between">)html"
      u8R"html(<div style="width: 100px; background: plum; outline: 2px dashed purple">Wrapped</div>)html"
      u8R"html(<div style="width: 100px; background: skyblue; z-index: 1; margin-bottom: -25px">Over</div>)html"
      u8R"html(<div style="width: 180px; background: wheat; overflow: hidden; height: 20px">Clipped text in a box that is short</div>)html"
      u8R"html(text in an anonymous item</section>)html");
  }

  TEST_CASE("FragmentPainting: flex columns and baselines match the render tree's", "[FragmentPainting]")
  {
    // A column's items, reversed and stretched across it; items aligned by their baselines; and inline flex
    // containers sitting on their lines by their first baselines.
    CheckFragmentPaintingMatchesRenderTree(
      "flex-columns",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } b { padding: 2px 4px; )html"
      u8R"html(border: 1px solid navy; font-weight: normal }</style>)html"
      u8R"html(<div style="display: flex; flex-direction: column-reverse; height: 70px; width: 120px; )html"
      u8R"html(justify-content: space-between; background: #eee; float: left; margin-right: 8px">)html"
      u8R"html(<b style="background: coral">First</b><b style="background: gold; align-self: center">Second</b>)html"
      u8R"html(<b style="background: plum; flex: 1">Third</b></div>)html"
      u8R"html(<div style="display: flex; align-items: baseline; width: 150px; background: #def; overflow: hidden">)html"
      u8R"html(<b style="background: lightgreen; font-size: 22px">Big</b><b style="background: wheat; padding-top: 12px">)html"
      u8R"html(small</b><b style="background: skyblue; align-self: last baseline">two<br>lines</b></div>)html"
      u8R"html(<p style="clear: left">Text <span style="display: inline-flex; gap: 4px; background: #fdd">)html"
      u8R"html(<b style="background: white; font-size: 18px">in</b><b style="background: white">flex</b></span> text )html"
      u8R"html(<span style="display: inline-flex; flex-direction: column; background: #dfd"><b>one</b><b>two</b></span>)html"
      u8R"html( after</p>)html");
  }

  TEST_CASE("FragmentPainting: grid containers match the render tree's", "[FragmentPainting]")
  {
    // A grid container's items paint whole in their `order`, overlapping where their areas do, and an item
    // with a z-index stacks without being positioned.
    CheckFragmentPaintingMatchesRenderTree(
      "grid",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } b { padding: 2px 4px; )html"
      u8R"html(border: 1px solid navy; font-weight: normal }</style>)html"
      u8R"html(<div style="display: grid; grid-template-columns: 60px 1fr 2fr; gap: 6px; width: 300px; )html"
      u8R"html(background: #eee; padding: 4px"><b style="background: coral">One</b><b style="background: gold; )html"
      u8R"html(justify-self: center">Two</b><b style="background: plum; grid-row: span 2">Three<br>tall</b>)html"
      u8R"html(<b style="background: skyblue; grid-column: 1 / 3; order: -1">Four, first</b>)html"
      u8R"html(<b style="background: rgb(0 128 0 / 60%); grid-area: 1 / 2 / 3 / 4; margin: 10px; z-index: 1">)html"
      u8R"html(over</b><b style="background: wheat; grid-area: 1 / 1 / 3 / 3; margin: 16px 20px">under</b></div>)html");
    // A masonry container's items paint whole in their `order`, each below those before it in its track.
    CheckFragmentPaintingMatchesRenderTree(
      "masonry",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } b { padding: 2px 4px; )html"
      u8R"html(border: 1px solid navy; font-weight: normal }</style>)html"
      u8R"html(<div style="display: grid-lanes; grid-template-columns: repeat(3, 1fr); gap: 6px; width: 300px; )html"
      u8R"html(background: #eee; padding: 4px"><b style="background: coral; height: 50px">One</b>)html"
      u8R"html(<b style="background: gold">Two</b><b style="background: plum; grid-column: span 2">Three, wide</b>)html"
      u8R"html(<b style="background: skyblue; order: -1">Four, first</b><b style="background: wheat; )html"
      u8R"html(grid-column: 3">Five<br>placed</b></div>)html");
  }

  TEST_CASE("FragmentPainting: vertical writing modes match the render tree's", "[FragmentPainting]")
  {
    // Blocks stack along the block axis, right to left in `vertical-rl`, their text running down in lines
    // around floats, and borders, backgrounds and decorations follow them.
    CheckFragmentPaintingMatchesRenderTree(
      "vertical block flow",
      u8R"html(<!DOCTYPE html><style>html { writing-mode: vertical-rl } body { font: 13px "Liberation Sans"; )html"
      u8R"html(margin: 8px } p { margin: 6px; padding: 4px 2px; border: 2px solid navy; height: 140px }</style>)html"
      u8R"html(<p style="background: gold">Some text that wraps across lines</p><p style="text-align: center; )html"
      u8R"html(background: plum">Centred <span style="background: coral; border: 1px solid">inline</span> box</p>)html"
      u8R"html(<p style="writing-mode: vertical-lr; text-decoration: underline">Left to right</p>)html"
      u8R"html(<p style="writing-mode: sideways-lr; background: skyblue">Sideways up</p>)html"
      u8R"html(<p style="background: linear-gradient(red, blue); background-clip: text; color: transparent; )html"
      u8R"html(font-size: 20px">Clipped</p><p><a href="#" style="outline: 2px solid green">A link</a></p>)html"
      u8R"html(<p>Year <span style="text-combine-upright: all">12</span> and <span style="text-combine-upright: )html"
      u8R"html(all; text-decoration: underline">2025</span> <span style="text-orientation: upright">ab</span></p>)html"
      u8R"html(<p><span style="float: left; width: 20px; height: 30px; background: coral"></span>Text by a )html"
      u8R"html(float</p>)html");
  }

  TEST_CASE("FragmentPainting: vertical flex and grid containers match the render tree's",
            "[FragmentPainting]")
  {
    // Flex items and grid items laid out along the vertical axes, painted in their order.
    CheckFragmentPaintingMatchesRenderTree(
      "vertical flex and grid",
      u8R"html(<!DOCTYPE html><style>html { writing-mode: vertical-rl } body { font: 13px "Liberation Sans"; )html"
      u8R"html(margin: 8px } b { padding: 2px 4px; border: 1px solid navy; font-weight: normal }</style>)html"
      u8R"html(<div style="display: flex; gap: 6px; height: 180px; background: #eee; padding: 4px"><b )html"
      u8R"html(style="background: coral; flex: 1">One</b><b style="background: gold; order: -1">Two</b><b )html"
      u8R"html(style="background: plum; align-self: center">Three</b></div><div style="display: grid; )html"
      u8R"html(grid-template-columns: 60px 1fr; gap: 4px; height: 180px; background: #ddd; margin-top: 6px">)html"
      u8R"html(<b style="background: skyblue">Four</b><b style="background: wheat; grid-row: span 2">Five</b>)html"
      u8R"html(<b style="background: coral">Six</b></div>)html");
  }

  TEST_CASE("FragmentPainting: vertical tables match the render tree's", "[FragmentPainting]")
  {
    // Rows stack along the block axis, right to left in `vertical-rl`, below a caption at its block start,
    // with their cells' backgrounds and borders, separated or collapsed.
    CheckFragmentPaintingMatchesRenderTree(
      "vertical tables",
      u8R"html(<!DOCTYPE html><style>html { writing-mode: vertical-rl } body { font: 13px "Liberation Sans"; )html"
      u8R"html(margin: 8px } td { background: gold; border: 1px solid navy } table { margin: 4px }</style>)html"
      u8R"html(<table><caption style="background: plum">Caption</caption><tr><td>One</td><td>Two</td></tr>)html"
      u8R"html(<tr><td style="background: skyblue">Three</td><td>Four</td></tr></table>)html"
      u8R"html(<table style="border-collapse: collapse; border: 3px solid coral"><tr><td style="border: 4px )html"
      u8R"html(dashed green">Wide</td><td>Two</td></tr><tr><td colspan=2 style="border-left-width: 5px">)html"
      u8R"html(Spanning</td></tr></table><table style="direction: rtl; border-collapse: collapse"><tr><td )html"
      u8R"html(style="border-top: 3px double red">Start</td><td>End</td></tr></table>)html");
  }

  TEST_CASE("FragmentPainting: text spacing and alignment match the render tree's", "[FragmentPainting]")
  {
    // Justified text, letter and word spacing, indentation, soft hyphens, tabs and reordered text.
    CheckFragmentPaintingMatchesRenderTree(
      "text spacing",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px } p { margin: 0 0 4px; )html"
      u8R"html(width: 280px }</style><p style="text-align: justify; text-indent: 20px">Justified text spreads )html"
      u8R"html(its words out to fill each line but the last.</p><p style="letter-spacing: 3px; word-spacing: 6px">)html"
      u8R"html(Spaced out letters</p><p style="hyphens: manual; width: 50px; float: )html"
      u8R"html(right">Hyphen&shy;ation long&shy;er</p><p style="white-space: pre; tab-size: 6; width: 200px">)html"
      u8R"html(a&#9;bb&#9;ccc&#9;d</p><p style="width: 200px">Left <bdo dir=rtl>reversed text</bdo> and <span )html"
      u8R"html(dir=rtl style="unicode-bidi: isolate">isolated</span> end</p><p style="text-align: justify; )html"
      u8R"html(text-align-last: justify; background: #eef">Last line justified too</p>)html");
    // Inline boxes split over lines, closed on their start sides on their first pieces and their end sides on
    // their last, in bidi content and vertical lines.
    CheckFragmentPaintingMatchesRenderTree(
      "bidi inline boxes",
      u8R"html(<!DOCTYPE html><style>body { font: 13px/20px "Liberation Sans"; margin: 6px } p { margin: 0 0 6px; )html"
      u8R"html(width: 160px } span { border: 2px solid #238; padding: 0 4px; background: #dde4ff }</style>)html"
      u8R"html(<p dir=rtl>Right <span>to left text in a box that runs over lines</span> end</p>)html"
      u8R"html(<p>Left <span dir=rtl style="unicode-bidi: isolate">isolated box over two lines</span> end</p>)html"
      u8R"html(<p>Left <bdo dir=rtl><span>reversed box</span></bdo> end</p>)html"
      u8R"html(<p>Left <span style="box-decoration-break: clone">a cloned box over lines</span> end</p>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "vertical inline boxes",
      u8R"html(<!DOCTYPE html><style>body { font: 13px/20px "Liberation Sans"; margin: 6px } p { margin: 0 6px 0 0; )html"
      u8R"html(height: 120px; float: left } span { border: 2px solid #238; padding: 0 4px; background: #dde4ff })html"
      u8R"html(</style><p style="writing-mode: vertical-rl">Down <span>a box over lines</span> end</p>)html"
      u8R"html(<p style="writing-mode: vertical-lr" dir=rtl>Up <span>a box over lines</span> end</p>)html"
      u8R"html(<p style="writing-mode: vertical-rl">Down <span style="box-decoration-break: clone">a cloned box )html"
      u8R"html(</span> end</p>)html");
  }

  TEST_CASE("FragmentPainting: first lines match the render tree's", "[FragmentPainting]")
  {
    // `::first-line` styles the text and inline boxes on a block's first formatted line, a nested block's
    // too, with its colour, background, font and decorations.
    CheckFragmentPaintingMatchesRenderTree(
      "first lines",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px } p { width: 260px; )html"
      u8R"html(margin: 0 0 6px } p::first-line { color: crimson; font-weight: bold; background: #ffd; )html"
      u8R"html(text-decoration: underline } div::first-line { font-size: 18px; color: teal } .t::first-line { color: transparent; background: none }</style><p>The <span )html"
      u8R"html(style="font-size: 9px; vertical-align: 4px">small</span> )html"
      u8R"html(first line of this paragraph is <span style="color: navy; background: #ddf; border: 2px solid )html"
      u8R"html(green">styled with</span> ::first-line, and the lines after it are not.</p><p>Its <span )html"
      u8R"html(style="border: 4px solid; border-image: linear-gradient(orange, purple) 4">border image runs )html"
      u8R"html(on and on across the break</span> to the next line.</p><div><p>Nested first line in a paragraph that wraps onto a )html"
      u8R"html(second line.</p>After</div><p class=t style="background: linear-gradient(90deg, red, blue); text-shadow: 3px 3px green; )html"
      u8R"html(background-clip: text">Text clipped from its background, its first line bold.</p>)html");
  }

  TEST_CASE("FragmentPainting: first letters match the render tree's", "[FragmentPainting]")
  {
    // `::first-letter` styles a block's first letter, with the punctuation around it, in a box of its own:
    // inline, floated or as an initial letter, on a first line styled by `::first-line` too.
    CheckFragmentPaintingMatchesRenderTree(
      "first letters",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px } p { width: 280px; )html"
      u8R"html(margin: 0 0 4px } .i::first-letter { color: crimson; font-size: 22px; background: #fdd; )html"
      u8R"html(border: 1px solid; padding: 0 2px } .f::first-letter { float: left; font-size: 34px; color: )html"
      u8R"html(navy; margin-right: 4px } .n::first-letter { initial-letter: 3; )html"
      u8R"html(color: teal; font-weight: bold } .l::first-line { color: purple } )html"
      u8R"html(.l::first-letter { font-size: 20px; background: #dfd } .u { text-transform: uppercase } )html"
      u8R"html(.u::first-letter { text-transform: none; color: crimson }</style><p class=i>"Quoted," its )html"
      u8R"html(letter takes its punctuation.</p><p class=f>Floated first letters sit beside the lines they )html"
      u8R"html(start, which wrap around.</p><p class=n>Initial letters sink three lines deep into the )html"
      u8R"html(paragraph, its lines wrapping beside and below.</p><p class=l>A first letter on a first )html"
      u8R"html(line.</p><p class=u>all but the first letter</p>)html");
  }

  TEST_CASE("FragmentPainting: boxes on paths match the render tree's",
            "[FragmentPainting][motion-1:offset-path-property]")
  {
    // Rays, shapes and boxes of the containing block, from wherever the box is in that: in flow, absolutely
    // positioned past a box between, in one that's scrolled, and in columns.
    CheckFragmentPaintingMatchesRenderTree(
      "rays",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px } .c { position: relative; float: left; width: 80px; )html"
      u8R"html(height: 70px; margin: 4px; padding: 5px; border: 3px solid silver } .c * { width: 14px; height: 10px; )html"
      u8R"html(background: teal }</style><div class=c><p style="margin:6px;offset-path:ray(120deg closest-side);)html"
      u8R"html(offset-distance:60%"></p></div><div class=c><p style="margin:6px;offset-path:ray(200deg sides contain at )html"
      u8R"html(30% 40%);offset-distance:100%"></p></div><div class=c><i style="position:absolute;left:20px;top:9px;)html"
      u8R"html(offset-path:ray(45deg farthest-corner);offset-position:auto;offset-distance:20px"></i></div><div class=c>)html"
      u8R"html(<i style="position:absolute;offset-path:ray(-80deg closest-corner content-box);offset-position:20px 70%;)html"
      u8R"html(offset-distance:50%;offset-rotate:30deg"></i></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "shapes",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px } .c { position: relative; float: left; width: 80px; )html"
      u8R"html(height: 70px; margin: 4px; padding: 5px; border: 3px solid silver } .c * { width: 14px; height: 10px; )html"
      u8R"html(background: teal; offset-distance: 30% }</style><div class=c><p style="margin:6px;offset-path:circle(30px)">)html"
      u8R"html(</p></div><div class=c><p style="offset-path:ellipse(30px 20px at 40px 50px) padding-box"></p></div>)html"
      u8R"html(<div class=c><p style="offset-path:inset(10px 20% round 8px) content-box;offset-anchor:0 0"></p></div>)html"
      u8R"html(<div class=c style="border-radius:20px"><p style="offset-path:border-box"></p></div><div class=c>)html"
      u8R"html(<p style="offset-path:polygon(0 0,100% 50%,10px 90%);offset-rotate:0deg"></p></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "contained",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px } i { width: 14px; height: 10px; background: teal }</style>)html"
      u8R"html(<div style="position:relative;width:120px;height:80px;border:2px solid silver"><div style="margin:15px;)html"
      u8R"html(border:1px solid pink;height:40px"><i style="position:absolute;offset-path:circle(35px at 60px 40px);)html"
      u8R"html(offset-distance:70%"></i></div></div><div style="writing-mode:vertical-rl;position:relative;width:120px;)html"
      u8R"html(height:80px;margin-top:4px;border:2px solid silver"><i style="display:block;margin:5px;offset-path:)html"
      u8R"html(ray(100deg);offset-distance:80%"></i></div>)html");
  }

  TEST_CASE("FragmentPainting: text emphasis and decoration offsets match the render tree's",
            "[FragmentPainting]")
  {
    // Emphasis marks above and below, underlines offset, thickened and under the text, and punctuation
    // hanging outside the line.
    CheckFragmentPaintingMatchesRenderTree(
      "text emphasis",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px } p { width: 280px; )html"
      u8R"html(margin: 0 0 3px }</style><p style="text-emphasis: filled circle crimson; line-height: 1.6">)html"
      u8R"html(Marked with circles</p><p style="text-emphasis: open triangle; text-emphasis-position: under )html"
      u8R"html(right; line-height: 1.6">Marked below</p><p style="text-decoration: underline; )html"
      u8R"html(text-underline-offset: 5px; text-decoration-thickness: 3px; text-decoration-color: teal">Offset )html"
      u8R"html(underline</p><p style="text-decoration: underline wavy navy; text-underline-position: under">)html"
      u8R"html(Under gjpqy</p><p style="hanging-punctuation: first last; background: #eef; width: 150px">)html"
      u8R"html("Hanging quotes either side."</p><p style="text-wrap: balance; width: 160px; background: )html"
      u8R"html(#efe">Balanced lines share the width out</p>)html");
  }

  TEST_CASE("FragmentPainting: text overflow matches the render tree's", "[FragmentPainting]")
  {
    // Text cut off where it overflows its line, ending in an ellipsis or a string of its own.
    CheckFragmentPaintingMatchesRenderTree(
      "text overflow",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px } p { width: 150px; )html"
      u8R"html(margin: 0 0 6px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis; background: )html"
      u8R"html(#eef } .fl::first-line { color: navy; font-size: 15px }</style><p>Text that runs on past the end of its line</p><p style="color: crimson; )html"
      u8R"html(text-shadow: 1px 1px teal">Coloured text that runs on past the end</p><p dir=rtl>Right to )html"
      u8R"html(left text that runs on past the end</p><p style="text-overflow: ' [more]'">A string of its )html"
      u8R"html(own at the end</p><p class=fl>First line styled and running on past the end</p><p><span style="display: inline-block; width: 141px"></span><span style="background: lime">gone</span></p><p style="text-decoration: underline">Cut <span style="background: #fdd; border: 1px )html"
      u8R"html(solid">off in a box</span> and gone <span style="background: #dfd">here</span></p><p )html"
      u8R"html(style="writing-mode: vertical-rl; height: 100px; width: )html"
      u8R"html(auto">Vertical text that runs on</p>)html");
  }

  TEST_CASE("FragmentPainting: line clamps match the render tree's", "[FragmentPainting]")
  {
    // A block clamped to its first lines ends in an ellipsis, the lines after them discarded, through the
    // blocks in it; `max-lines` alone only ends it there.
    CheckFragmentPaintingMatchesRenderTree(
      "line clamps",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px } div { width: 200px; )html"
      u8R"html(margin: 0 0 6px; background: #eef }</style><div style="line-clamp: 2">A block clamped to its )html"
      u8R"html(first two lines ends in an ellipsis, and the lines after them are left out.</div><div )html"
      u8R"html(style="line-clamp: 3 ' [more]'"><p style="margin: 0">A first paragraph of one line.</p><p )html"
      u8R"html(style="margin: 0; color: teal">A second paragraph running on to the clamp and past it.</p>)html"
      u8R"html(</div><div style="max-lines: 2">Max lines alone stops the block after its second line and )html"
      u8R"html(lets the rest overflow it.</div>)html");
  }

  TEST_CASE("FragmentPainting: custom highlights over the rest of a first letter's text start after it",
            "[FragmentPainting][css-highlight-api-1:custom-highlight-pseudo]")
  {
    // The render tree highlights the rest of the text from the offsets into the whole of it, a letter late
    // (KNOWN-ISSUES.md); the fragment tree highlights from where the range starts, right after the letter.
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { font: 20px "Liberation Sans"; margin: 0 } p { margin: 0 } )html"
      u8R"html(p::first-letter { background-color: blue } ::highlight(mark) { background-color: lime }</style>)html"
      u8R"html(<p id=p>Xmmmm</p>)html",
      {},
      [](web::Document &document)
      {
        auto &text = *document.GetElementById(u8"p")->FirstChild();
        auto init = web::dom::StaticRangeInit::Create({ShareRef(text), 1}, {ShareRef(text), 3});
        REQUIRE_FALSE(init.HasException());
        document.GetHighlightRegistry().Set(
          u8"mark", web::Highlight::Create(
                      {Ref<web::dom::AbstractRange>(CreateRef<web::dom::StaticRange>(init.ReleaseValue()))}));
        document.UpdateHighlightPositions();
      });
    (void)renderTree;
    // Above the glyphs, the letter's background ends where the highlight's starts.
    constexpr uint32 row = 5u;
    auto colourAt = [&](uint32 x)
    {
      return painted.Pixels[row * painted.Width + x];
    };
    Maybe<uint32> lastBlue;
    Maybe<uint32> firstLime;
    for (uint32 x = 0u; x < painted.Width; ++x)
    {
      if (colourAt(x) == Array<uint8, 4> {0, 0, 255, 255})
      {
        lastBlue = x;
      }
      if (!firstLime && colourAt(x) == Array<uint8, 4> {0, 255, 0, 255})
      {
        firstLime = x;
      }
    }
    REQUIRE(lastBlue);
    REQUIRE(firstLime);
    CHECK(*firstLime == *lastBlue + 1u);
  }

  /// @brief Selects from @p startOffset into the first child of the element with id @p startId to
  /// @p endOffset into that of @p endId.
  void SelectForFragmentPainting(web::Document &document, const char8_t *startId, uint32 startOffset,
                                 const char8_t *endId, uint32 endOffset, bool inElements = false)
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

  TEST_CASE("FragmentPainting: selected text matches the render tree's",
            "[FragmentPainting][css-pseudo-4:selectordef-selection]")
  {
    // In the theme's colours, across text boxes on a line, cut short by an ellipsis.
    CheckFragmentPaintingMatchesRenderTree(
      "selected text",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px } p { margin: 0; )html"
      u8R"html(width: 200px; overflow: hidden; text-overflow: ellipsis; white-space: nowrap }</style>)html"
      u8R"html(<p><span id=a>Selected text</span> runs across <b id=b>bold</b> boxes and on past the end</p>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 3, u8"b", 2); });

    // In `::selection`'s colours, shadow and stroke, its background inverted where it's the text's colour.
    CheckFragmentPaintingMatchesRenderTree(
      "selection styles",
      u8R"html(<!DOCTYPE html><style>body { font: 16px "Liberation Sans"; margin: 6px } )html"
      u8R"html(::selection { background-color: #06d6a0; color: white; text-shadow: 1px 1px navy; )html"
      u8R"html(text-emphasis-color: orange } s::selection { background-color: transparent; color: transparent } )html"
      u8R"html(::highlight(mark) { background-color: rgb(255 0 0 / 50%); color: navy } )html"
      u8R"html(b::selection { color: #06d6a0; stroke-color: red; stroke-width: 1px } )html"
      u8R"html(i::selection { color: rgb(0 0 255 / 50%); background-color: rgb(0 0 255 / 50%) } )html"
      u8R"html(u { text-emphasis: dot }</style>)html"
      u8R"html(<p><span id=a>Selected</span> <b>bold</b>, <i>italic</i> <s>gone</s> <u id=b>here</u></p>)html",
      {},
      [](web::Document &document)
      {
        // A highlight under the selection, over the same text, takes the selection's colour.
        auto &text = *document.GetElementById(u8"a")->FirstChild();
        auto init = web::dom::StaticRangeInit::Create({ShareRef(text), 2}, {ShareRef(text), 6});
        REQUIRE_FALSE(init.HasException());
        document.GetHighlightRegistry().Set(
          u8"mark", web::Highlight::Create(
                      {Ref<web::dom::AbstractRange>(CreateRef<web::dom::StaticRange>(init.ReleaseValue()))}));
        document.UpdateHighlightPositions();
        SelectForFragmentPainting(document, u8"a", 2, u8"b", 3);
      });

    // Text that can't be selected keeps its colours, and text clipping its background clips it to all its
    // glyphs, in a focused selection.
    CheckFragmentPaintingMatchesRenderTree(
      "unselectable text",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px }</style>)html"
      u8R"html(<p><span id=a>Selected</span> <span style="user-select: none">not selectable</span> )html"
      u8R"html(<span style="background: linear-gradient(90deg, navy, teal); background-clip: text; )html"
      u8R"html(color: transparent">clipped</span> )html"
      u8R"html(<span id=b>selected</span></p>)html",
      {},
      [](web::Document &document)
      {
        document.Selection().SetFocused(true);
        SelectForFragmentPainting(document, u8"a", 0, u8"b", 8);
      });
  }

  TEST_CASE("FragmentPainting: selection gaps match the render tree's",
            "[FragmentPainting][css-pseudo-4:selectordef-selection]")
  {
    // At the ends of its lines, between its blocks and down their sides, out to the body's content box.
    CheckFragmentPaintingMatchesRenderTree(
      "selection gaps",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } p { margin: 10px 20px }</style>)html"
      u8R"html(<p id=a>The selection starts on this line and wraps over to the next one.</p>)html"
      u8R"html(<div><p>A whole paragraph inside a div.</p></div><p id=b>It ends here in the last one.</p>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 14, u8"b", 6); });

    // Not in columns or spanners, whose lines start their highlight at their tops after a column break.
    CheckFragmentPaintingMatchesRenderTree(
      "selection gaps in columns",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } p { margin: 6px 4px } .m { width: 300px; columns: 3; column-rule: 2px solid #284 } #a { margin: 0 4px } .m div p { margin-top: 0; orphans: 1; widows: 1 }</style>)html"
      u8R"html(<div class=m><p id=a>The selection starts on this line and wraps over to the next ones in the columns.</p>)html"
      u8R"html(<div><p>A whole paragraph inside a div, over all of five.</p></div><h4 style="column-span: all; margin: 4px 0">Spanning</h4><p id=b>It ends here in the last one, after the spanner.</p><p>Not this.</p></div>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 14, u8"b", 6); });

    // Not over floats or positioned boxes, short of the floats beside lines, and past relatively offset
    // blocks; inline-blocks fill their own.
    CheckFragmentPaintingMatchesRenderTree(
      "selection gaps 2",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px; position: relative } )html"
      u8R"html(p { margin: 6px 0 } .f { float: left; width: 40px; height: 50px; background: #fd8 } )html"
      u8R"html(.r { float: right; width: 30px; height: 30px; background: #8df } )html"
      u8R"html(.a { position: absolute; left: 150px; top: 90px; width: 40px; height: 20px; background: #f8a }</style>)html"
      u8R"html(<p id=a><span class=f></span><span class=r></span>Text beside the floats, selected over )html"
      u8R"html(several lines of it so the gaps meet them.</p><div class=a></div>)html"
      u8R"html(<p style="position: relative; left: 20px">Moved over.</p>)html"
      u8R"html(<p>An <span style="display: inline-block; width: 60px">inline block with lines</span> in it.</p>)html"
      u8R"html(<p dir=rtl id=b>Right to left text ends it.</p>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 10, u8"b", 8); });

    // Over list items and their markers, images, flex items, table cells, clipped and transformed blocks,
    // line breaks, hidden text and text reordered by bidi.
    CheckFragmentPaintingMatchesRenderTree(
      "selection gaps 3",
      u8R"html(<!DOCTYPE html><style>body { font: 11px "Liberation Sans"; margin: 4px } p, ul { margin: 3px 0 }</style>)html"
      u8R"html(<ul><li id=a>First item</li><li>Second item</li></ul>)html"
      u8R"html(<img width=40 height=16 style="display: block; margin-left: 30px; background: #ccc">)html"
      u8R"html(<div style="display: flex; gap: 10px"><span>Flex</span><span>items</span></div>)html"
      u8R"html(<table><tr><td>A cell</td><td>another</td></tr></table>)html"
      u8R"html(<div style="overflow: hidden; height: 14px; width: 120px">Clipped block with more text</div>)html"
      u8R"html(<p>A line<br>break and <span style="visibility: hidden">hidden</span> text</p>)html"
      u8R"html(<p style="transform: translateX(6px)">Transformed</p>)html"
      u8R"html(<p id=b>End <bdo dir=rtl>bidi text</bdo> here</p>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 3, u8"b", 9); });

    // In vertical writing modes, from the right and from the left, beside a float.
    for (const auto *writingMode : {"vertical-rl", "vertical-lr"})
    {
      CheckFragmentPaintingMatchesRenderTree(
        std::string("selection gaps ") + writingMode,
        u8R"html(<!DOCTYPE html><style>html { writing-mode: )html"
          + utf8_string(reinterpret_cast<const char8_t *>(writingMode))
          + u8R"html( } body { font: 13px "Liberation Sans"; margin: 8px; height: 180px } p { margin: 10px 6px } )html"
            u8R"html(.f { float: left; width: 30px; height: 40px; background: #fd8 }</style>)html"
            u8R"html(<p id=a><span class=f></span>The selection starts on this line and wraps over to the next.</p>)html"
            u8R"html(<div><p>A whole paragraph.</p></div><p id=b>It ends here.</p>)html",
        {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 14, u8"b", 6); });
    }
  }

  TEST_CASE("FragmentPainting: a selected first letter and the rest of its text are selected",
            "[FragmentPainting][css-pseudo-4:selectordef-selection]")
  {
    // The render tree's first letter and the rest of its text can't be selection leaves unless they're
    // editable, so it fills a gap over them, tinting their glyphs (KNOWN-ISSUES.md); the fragment tree
    // selects them, in their own colour.
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { font: 12px "Liberation Sans"; margin: 0 } p { margin: 0 } )html"
      u8R"html(.l::first-letter { font-size: 24px }</style><p id=a>Start</p><p class=l>First letter</p>)html"
      u8R"html(<p id=b>End</p>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 2, u8"b", 2); });
    (void)renderTree;
    // The second paragraph's glyphs are black.
    auto black = false;
    for (uint32 y = 18u; y < 38u; ++y)
    {
      for (uint32 x = 0u; x < painted.Width; ++x)
      {
        black |= painted.Pixels[y * painted.Width + x] == Array<uint8, 4> {0, 0, 0, 255};
      }
    }
    CHECK(black);
  }

  TEST_CASE("FragmentPainting: a vertical selection root in a horizontal block fills its gaps once",
            "[FragmentPainting][css-pseudo-4:selectordef-selection]")
  {
    // The render tree fills parts of such a block's selection twice (KNOWN-ISSUES.md); the fragment tree
    // fills them once, as it fills a vertical document's.
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { font: 12px "Liberation Sans"; margin: 0 } div { margin: 0 }</style>)html"
      u8R"html(<div id=a>Start</div><div style="writing-mode: vertical-rl; height: 40px">Vertical</div>)html"
      u8R"html(<div id=b>End</div>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 2, u8"b", 2); });
    (void)renderTree;
    auto pixelAt = [&](uint32 x, uint32 y)
    {
      return painted.Pixels[y * painted.Width + x];
    };
    // Beside it, the body's gap is filled once; so are the block's rows between its glyphs.
    auto selection = pixelAt(200u, 30u);
    REQUIRE(selection != Array<uint8, 4> {255, 255, 255, 255});
    auto filledOnce = true;
    for (auto y : {37u, 53u})
    {
      for (uint32 x = 0u; x < 14u; ++x)
      {
        filledOnce &= pixelAt(x, y) == selection;
      }
    }
    CHECK(filledOnce);
  }

  TEST_CASE("FragmentPainting: a multi-column container's selection gaps stay out of the blocks after it",
            "[FragmentPainting][css-pseudo-4:selectordef-selection][css-multicol-1]")
  {
    // The render tree fills the gaps after a multi-column container from as far down as its flow thread
    // reaches, in one column, over the blocks after it (KNOWN-ISSUES.md); the fragment tree leaves it whole,
    // filling the gaps around it.
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } p { margin: 6px 4px } )html"
      u8R"html(.m { width: 300px; columns: 3; padding: 6px; border: 2px solid; orphans: 1; widows: 1 }</style>)html"
      u8R"html(<p id=a>The selection starts )html"
      u8R"html(before the columns.</p><div class=m><p>Text in the columns, all of it selected over a few lines.</p>)html"
      u8R"html(</div><p id=b>And ends after them.</p>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 14, u8"b", 6); });
    (void)renderTree;
    auto pixelAt = [&](uint32 x, uint32 y)
    {
      return painted.Pixels[y * painted.Width + x];
    };
    // Between it and the paragraph after it, the body's gap is filled; below that paragraph, nothing is.
    auto selection = pixelAt(200u, 78u);
    REQUIRE(selection != Array<uint8, 4> {255, 255, 255, 255});
    CHECK(pixelAt(12u, 115u) == Array<uint8, 4> {255, 255, 255, 255});
    CHECK(pixelAt(250u, 115u) == Array<uint8, 4> {255, 255, 255, 255});
  }

  TEST_CASE("FragmentPainting: a selection in the text after a first letter fills its lines' gaps",
            "[FragmentPainting][css-pseudo-4:selectordef-selection]")
  {
    // The render tree paints the selection there a letter late (KNOWN-ISSUES.md), so the fragment tree's
    // is checked on its own: the gap after its first line, which it starts on, is filled.
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { font: 12px "Liberation Sans"; margin: 6px } p { margin: 0 } )html"
      u8R"html(#a::first-letter { color: green }</style>)html"
      u8R"html(<p id=a style="width: 120px">Long text over three lines with a first letter before it.</p>)html",
      {}, [](web::Document &document) { SelectForFragmentPainting(document, u8"a", 10, u8"a", 40); });
    (void)renderTree;
    CHECK(painted.Pixels[12u * painted.Width + 135u] == Array<uint8, 4> {194, 218, 247, 255});
  }

  TEST_CASE("FragmentPainting: selection gaps in particular cases match the render tree's",
            "[FragmentPainting][css-pseudo-4:selectordef-selection]")
  {
    struct GapScene
    {
      const char *Name;
      const char8_t *Body;
      const char8_t *Start;
      uint32 StartOffset;
      const char8_t *End;
      uint32 EndOffset;
      bool InElements;
    };

    // Each scene's body, after a common style, and its selection.
    const GapScene scenes[] =
      {
        // Within one text node over three lines, whose middle one it covers.
        {"selection in one text",
         u8R"html(<p id=a style="width: 120px">One text node selected from its first line to its third, past the second.</p>)html",
         u8"a", 4, u8"a", 60, false},
        // From before an image to after another, the end in an element at a child offset.
        {"selection around images",
         u8R"html(<p id=a><img width=30 height=12 style="background: #ccc"> text <img width=30 height=12 style="background: #ccc"></p><p id=b>one <b>two</b> three</p>)html",
         u8"a", 0, u8"b", 2, true},
        // Starting before a line break.
        {"selection line breaks", u8R"html(<p id=a>Line<br><wbr>breaks</p><p id=b>End</p>)html", u8"a", 1,
         u8"b", 2, true},
        // Over an ellipsis, past where its text is cut short, and up to it but not past it.
        {"selection ellipsis",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a class=e style="line-height: 30px">Selected past where it's cut short</p><p id=b class=e>Selected up to where it's cut</p><p id=c>End</p>)html",
         u8"a", 2, u8"b", 4, false},
        {"selection ellipsis colours",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><style>.e::selection { background: rgb(0 128 0 / 50%) } .e { color: rgb(0 128 0 / 50%) }</style><p id=a class=e>Selected past where it's cut short</p><p id=c>End</p>)html",
         u8"a", 2, u8"c", 2, false},
        // Starting past where its text is cut short, and over a line running from the right whose rightmost
        // leaf
        // isn't cut short.
        {"selection ellipsis start",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a class=e>Selected past where it's cut short</p><p id=c>End</p>)html",
         u8"a", 25, u8"c", 2, false},
        {"selection ellipsis right to left",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a dir=rtl class=e>first <span>second third fourth</span></p><p id=c>End</p>)html",
         u8"a", 0, u8"c", 2, false},
        // Within a line running from the right, whose rightmost leaf isn't cut short, and over text running
        // the
        // other way, cut short at its start.
        {"selection ellipsis inside right to left",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p dir=rtl class=e><span id=a>first</span> <span id=b>second third fourth</span></p><p>End</p>)html",
         u8"a", 1, u8"b", 19, false},
        {"selection ellipsis reversed text",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a dir=rtl class=e>second third fourth fifth sixth</p><p id=b dir=rtl class=e>second third fourth fifth sixth</p><p>End</p>)html",
         u8"a", 2, u8"b", 26, false},
        {"selection ellipsis reversed text end",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a dir=rtl class=e>second third fourth fifth sixth</p><p>End</p>)html",
         u8"a", 2, u8"a", 6, false},
        // Over right-to-left text ending a line, cut short at its start, its rightmost leaf not its last.
        {"selection ellipsis hebrew",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a class=e>abc אבג דהו <b>זחט טיכ למנ</b></p><p id=b>End</p>)html",
         u8"a", 6, u8"b", 2, false},
        {"selection ellipsis hebrew whole",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a class=e>אבג דהו זחט טיכ למנ סעפ צקר שת אבג דהו זחט טיכ למנ סעפ צקר שת</p><p id=b class=e>אבג דהו זחט טיכ למנ סעפ צקר שת</p><p id=c>End</p>)html",
         u8"a", 0, u8"c", 2, false},
        // On a second line, from the line before it, ending past where it's cut short.
        {"selection ellipsis second line",
         u8R"html(<style>.e { width: 100px; overflow: hidden; white-space: nowrap; text-overflow: ellipsis }</style><p id=a class=e style="line-height: 30px">First line<br><span id=b>Second line cut short here</span></p><p>After</p>)html",
         u8"a", 2, u8"b", 22, false},
        // Mixed directions, ending and starting out of visual order.
        {"selection mixed bidi",
         u8R"html(<p id=a>abc <span dir=rtl>ABC DEF</span> def</p><p dir=rtl id=b>ghi <span dir=ltr>GHI JKL</span> jkl</p>)html",
         u8"a", 2, u8"b", 6, false},
        // Unselectable and styled blocks, a generated block and boxes apart on a line.
        {"selection styled blocks",
         u8R"html(<style>.s::selection { background-color: #fd8 } .g::before { content: "Generated"; display: block } )html"
         u8R"html(.m { margin-left: 12px }</style><p id=a>Start <span class=m>apart</span> <span class=m style="visibility: hidden">hidden</span> <span class=m>end</span></p>)html"
         u8R"html(<div style="user-select: none"><p>Unselectable</p></div><div class=s><p>Styled</p>text</div><div class=g><p id=b>After generated</p></div>)html",
         u8"a", 2, u8"b", 5, false},
        // Selection roots: a float, a masked block, a block spanning columns, a flex and a grid container's
        // items (one clipping), and hidden blocks, one a selection root.
        {"selection roots",
         u8R"html(<style>div { margin: 2px 0 }</style><div id=a>Start</div><div style="float: left; width: 50px">A float with text</div>)html"
         u8R"html(<div style="mask-image: linear-gradient(transparent, black); padding: 4px 20px">Masked</div>)html"
         u8R"html(<div style="column-span: all">Spanning</div><div style="display: flex"><span style="overflow: hidden; padding: 0 10px; width: 80px; height: 30px">Flex</span><span>item</span></div>)html"
         u8R"html(<div style="display: grid; grid-template-columns: 1fr 1fr"><span>Grid</span><span>item</span></div>)html"
         u8R"html(<div style="visibility: hidden">Hidden <span style="visibility: visible">shown</span></div><div style="visibility: hidden; overflow: hidden; padding: 0 20px">Hidden root <span style="visibility: visible">shown</span></div><div id=b>End</div>)html",
         u8"a", 2, u8"b", 2, false},
        // Starting in an editable block, which is a selection root, and in a block that paints its own gaps.
        {"selection editable",
         u8R"html(<div contenteditable id=a style="padding: 6px 20px; width: 100px">Editable text over a few lines here</div><p>Between</p><div style="overflow: hidden; height: 30px"><p id=b>Clipped start</p><p>more</p></div><p id=c>End</p>)html",
         u8"a", 3, u8"c", 2, false},
        {"selection clipped start",
         u8R"html(<p>Before</p><div style="overflow: hidden; height: 30px; margin: 0 20px"><p id=a>Clipped start</p><p>more</p></div><p id=b>End</p>)html",
         u8"a", 3, u8"b", 2, false},
        {"selection clipped end",
         u8R"html(<p id=a>Start</p><div style="overflow: hidden; height: 30px; margin: 0 20px"><p>Clipped</p><p id=b>end</p></div><p>After</p>)html",
         u8"a", 2, u8"b", 2, false},
        // Beside a float with a margin inside a clipped block.
        {"selection clipped float",
         u8R"html(<p id=a>Start</p><div style="overflow: hidden; margin-left: 10px"><span style="float: left; width: 30px; height: 30px; margin-right: 10px; background: #8df"></span>)html"
         u8R"html(<p style="width: 160px">Text beside a float in a clipped block, over lines.</p></div><p id=b>End</p>)html",
         u8"a", 2, u8"b", 2, false},
        // List markers, outside and inside, and a block holding only a word break opportunity.
        {"selection list markers",
         u8R"html(<p id=a>Before</p><ul><li>One<li style="list-style-position: inside">Two</ul><ol style="list-style-position: inside"><li>Three</ol>)html"
         u8R"html(<div style="padding: 4px 0; background: #eee"><wbr></div><p id=b>After</p>)html",
         u8"a", 2, u8"b", 2, false},
        // Outside list markers in a clipped list's padding, which its gaps stop short of.
        {"selection clipped list",
         u8R"html(<p id=a>Before</p><ul style="overflow: hidden"><li>One<li>Two</ul><p id=b>After</p>)html",
         u8"a", 2, u8"b", 2, false},
        // Starting at the end of a line before a word break opportunity.
        {"selection word break",
         u8R"html(<p id=a style="width: 70px">aaaaaaaa<wbr>bbbbbbbb</p><p id=b>End</p>)html", u8"a", 8, u8"b",
         2, false},
        // Starting after an image ending a block, and ending before one starting a block.
        {"selection beside images",
         u8R"html(<p><img id=a width=30 height=12 style="background: #ccc"></p><p>Between</p><p><img id=b width=30 height=12 style="background: #ccc"></p>)html",
         u8"a", 1, u8"b", 0, true},
        // Ending in a table between its rows.
        {"selection table end",
         u8R"html(<p id=a>Start</p><table id=b><tr><td style="width: 80px">x</td></tr><tr><td style="width: 80px">y</td></tr></table><p>After</p>)html",
         u8"a", 2, u8"b", 1, true},
        // Ending in an element at a child offset past its first child, on a centred line.
        {"selection child offset",
         u8R"html(<p id=a>Start</p><p id=b style="text-align: center">one <b>two</b> three <i>four</i></p>)html",
         u8"a", 2, u8"b", 3, true},
        // Generated text on the line the selection starts on and inside it.
        {"selection generated text",
         u8R"html(<style>.g::after { content: " gen" }</style><p id=a style="text-align: center">Start<span class=g></span></p>)html"
         u8R"html(<p style="width: 150px">Middle line <span class=g></span> more text here to wrap over lines</p><p id=b>End</p>)html",
         u8"a", 2, u8"b", 2, false},
        // Ending before where it starts in visual order, on one line.
        {"selection end before start",
         u8R"html(<p dir=rtl style="text-align: left"><span id=a>one two</span> <span id=b>three four</span></p>)html",
         u8"a", 4, u8"b", 5, false},
        // A generated image inside it, and a generated block clipping one, which isn't a selection root.
        {"selection generated image",
         u8R"html(<style>#g::before { content: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==) }</style>)html"
         u8R"html(<p><span id=a>Start</span> <span id=g></span> <span id=b>End</span></p>)html",
         u8"a", 2, u8"b", 1, false},
        {"selection generated root",
         u8R"html(<style>#g::before { content: url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAABJRU5ErkJggg==); display: block; overflow: hidden; padding: 0 20px }</style>)html"
         u8R"html(<p id=a>Start</p><div id=g>After</div><p id=b>End</p>)html",
         u8"a", 2, u8"b", 2, false},
        // Starting after an image and ending before one, a hidden one between.
        {"selection image ends",
         u8R"html(<p><img id=a width=30 height=12 style="background: #ccc"> text <img width=30 height=12 style="visibility: hidden; background: #ccc">)html"
         u8R"html( more <img id=b width=30 height=12 style="background: #ccc"></p>)html",
         u8"a", 1, u8"b", 0, true},
        // Beside a right float with a margin, short of its margin.
        {"selection right float",
         u8R"html(<p id=a><span style="float: right; width: 30px; height: 40px; margin-left: 20px; background: #8df"></span>)html"
         u8R"html(Text beside a right float, selected over lines so the gaps reach it.</p><p id=b>End</p>)html",
         u8"a", 0, u8"b", 2, true},
      };
    for (const auto &scene : scenes)
    {
      CheckFragmentPaintingMatchesRenderTree(
        scene.Name,
        u8R"html(<!DOCTYPE html><style>body { font: 12px "Liberation Sans"; margin: 6px } p { margin: 4px 0 }</style>)html"
          + utf8_string(scene.Body),
        {},
        [&](web::Document &document)
        {
          SelectForFragmentPainting(document, scene.Start, scene.StartOffset, scene.End, scene.EndOffset,
                                    scene.InElements);
        });
    }
  }

  TEST_CASE("FragmentPainting: text clipping its background keeps its glyphs under custom highlights",
            "[FragmentPainting][css-highlight-api-1:custom-highlight-pseudo]")
  {
    // The render tree's text clip draws the text in its highlights' styles, leaving highlighted glyphs out
    // of the clip (KNOWN-ISSUES.md); the fragment tree clips the background to all of them.
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } p { font: 40px "Liberation Sans"; margin: 0; )html"
      u8R"html(color: transparent; background: blue; background-clip: text } )html"
      u8R"html(::highlight(mark) { background-color: rgb(255 0 0 / 50%) }</style><p id=p>HHHH</p>)html",
      {},
      [](web::Document &document)
      {
        auto &text = *document.GetElementById(u8"p")->FirstChild();
        auto init = web::dom::StaticRangeInit::Create({ShareRef(text), 1}, {ShareRef(text), 3});
        REQUIRE_FALSE(init.HasException());
        document.GetHighlightRegistry().Set(
          u8"mark", web::Highlight::Create(
                      {Ref<web::dom::AbstractRange>(CreateRef<web::dom::StaticRange>(init.ReleaseValue()))}));
        document.UpdateHighlightPositions();
      });
    (void)renderTree;
    // Across the middle of the line, the highlight's half-transparent red is over the blue glyphs.
    constexpr uint32 row = 25u;
    auto hasHighlightedGlyph = false;
    for (uint32 x = 0u; x < painted.Width; ++x)
    {
      const auto &pixel = painted.Pixels[row * painted.Width + x];
      hasHighlightedGlyph |= pixel[0] > 100u && pixel[1] < 50u && pixel[2] > 100u;
    }
    CHECK(hasHighlightedGlyph);
  }

  TEST_CASE("FragmentPainting: custom highlights match the render tree's",
            "[FragmentPainting][css-highlight-api-1:custom-highlight-pseudo]")
  {
    // ::highlight() paints each registered highlight's ranges in its style, those of higher priority, or
    // registered later, over the others, across text boxes and lines.
    CheckFragmentPaintingMatchesRenderTree(
      "custom highlights",
      u8R"html(<!DOCTYPE html><title id=t>Title</title><style>body { font: 13px "Liberation Sans"; margin: 6px } )html"
      u8R"html(p { width: 280px; )html"
      u8R"html(margin: 0 0 6px } ::highlight(mark) { background-color: #ffd166; color: #073b4c } )html"
      u8R"html(::highlight(over) { background-color: rgb(239 71 111 / 50%); text-decoration: underline wavy } )html"
      u8R"html(::highlight(none) { color: green } ::highlight(bad), ::highlight(late) { background-color: red } )html"
      u8R"html(#k { font-size: 20px; color: transparent; background: linear-gradient(90deg, navy, teal); )html"
      u8R"html(background-clip: text }</style><p id=a style="line-height: 24px">Highlighted text, across <b id=b>bold</b> )html"
      u8R"html(boxes and on to the next line where it ends.</p><p id=c style="text-transform: uppercase">)html"
      u8R"html(capitals highlighted<span id=x hidden>hidden</span></p><p id=k>Clipped to its text</p>)html"
      u8R"html(<p id=m>small <span style="font-size: 22px">Big</span> text</p>)html",
      {},
      [](web::Document &document)
      {
        auto textOf = [&](const char8_t *id) -> web::Node &
        {
          return *document.GetElementById(utf8_string(id))->FirstChild();
        };
        auto range = [](web::Node &start, uint64 startOffset, web::Node &end, uint64 endOffset)
        {
          auto init =
            web::dom::StaticRangeInit::Create({ShareRef(start), startOffset}, {ShareRef(end), endOffset});
          REQUIRE_FALSE(init.HasException());
          return Ref<web::dom::AbstractRange>(CreateRef<web::dom::StaticRange>(init.ReleaseValue()));
        };
        auto &registry = document.GetHighlightRegistry();
        auto &a = textOf(u8"a");
        registry.Set(u8"mark", web::Highlight::Create({range(a, 6, *a.NextSibling()->NextSibling(), 18),
                                                       range(textOf(u8"c"), 2, textOf(u8"c"), 12),
                                                       range(textOf(u8"m"), 0, textOf(u8"m"), 4),
                                                       range(textOf(u8"k"), 3, textOf(u8"k"), 10)}));
        registry.Set(u8"over", web::Highlight::Create({range(textOf(u8"b"), 1, textOf(u8"b"), 3)}));
        // A static range past the end of its node is invalid, and one in hidden text, or text that isn't
        // rendered, paints nothing.
        registry.Set(u8"bad", web::Highlight::Create({range(textOf(u8"c"), 0, textOf(u8"c"), 99),
                                                      range(textOf(u8"x"), 1, textOf(u8"x"), 4),
                                                      range(textOf(u8"t"), 1, textOf(u8"t"), 4)}));
        document.UpdateHighlightPositions();
        // Nor does one whose positions haven't been worked out.
        registry.Set(u8"late", web::Highlight::Create({range(textOf(u8"c"), 0, textOf(u8"c"), 4)}));
      });

    // In vertical text, cut short by an ellipsis, over collapsed white space and hyphens, from the start of
    // an element, and by priority over one registered later.
    CheckFragmentPaintingMatchesRenderTree(
      "custom highlights 2",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 6px; display: flex; gap: 8px; )html"
      u8R"html(align-items: start } div { width: 110px } ::highlight(low) { background-color: #ffd166 } )html"
      u8R"html(::highlight(high) { background-color: #06d6a0; color: white; text-decoration: line-through } )html"
      u8R"html(#v, #l { writing-mode: vertical-rl; height: 120px; width: auto; line-height: 22px } #l { writing-mode: vertical-lr } )html"
      u8R"html(#e { overflow: hidden; text-overflow: ellipsis; white-space: nowrap }</style>)html"
      u8R"html(<div id=v>Vertical text highlighted over lines</div><div id=l>Vertical text highlighted over )html"
      u8R"html(lines</div><div><div id=e>Ellipsis cuts this highlight)html"
      u8R"html(</div><div id=w>Wide    spaces here</div><div id=h style="hyphens: manual; width: 50px">Extra&shy;ordinarily )html"
      u8R"html(long</div></div>)html",
      {},
      [](web::Document &document)
      {
        auto elementOf = [&](const char8_t *id) -> web::Node &
        {
          return *document.GetElementById(utf8_string(id));
        };
        auto range = [](web::Node &start, uint64 startOffset, web::Node &end, uint64 endOffset)
        {
          auto init =
            web::dom::StaticRangeInit::Create({ShareRef(start), startOffset}, {ShareRef(end), endOffset});
          REQUIRE_FALSE(init.HasException());
          return Ref<web::dom::AbstractRange>(CreateRef<web::dom::StaticRange>(init.ReleaseValue()));
        };
        auto &registry = document.GetHighlightRegistry();
        auto &v = *elementOf(u8"v").FirstChild();
        auto &l = *elementOf(u8"l").FirstChild();
        auto &e = *elementOf(u8"e").FirstChild();
        auto &w = *elementOf(u8"w").FirstChild();
        auto &h = *elementOf(u8"h").FirstChild();
        auto high = web::Highlight::Create({range(v, 9, v, 25), range(elementOf(u8"w"), 0, w, 6)});
        high->SetPriority(1);
        registry.Set(u8"high", high);
        registry.Set(u8"low",
                     web::Highlight::Create({range(v, 5, v, 30), range(l, 5, l, 30), range(e, 9, e, 28),
                                             range(w, 3, w, 12), range(h, 2, h, 9)}));
        document.UpdateHighlightPositions();
      });
  }

  TEST_CASE("FragmentPainting: orthogonal flows match the render tree's", "[FragmentPainting]")
  {
    // Vertical boxes in a horizontal page, laid out in their own writing modes with their text turned, in
    // flow, floated and as an inline-block, and a horizontal box in a vertical one.
    CheckFragmentPaintingMatchesRenderTree(
      "orthogonal flows",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } .v { writing-mode: )html"
      u8R"html(vertical-rl; border: 1px solid navy; padding: 2px 4px }</style><div class=v style="background: )html"
      u8R"html(gold; height: 60px; text-decoration: underline">Vertical text</div><div class=v style="float: )html"
      u8R"html(left; background: plum; margin: 4px">Floated</div><p>Text beside the float that wraps <span )html"
      u8R"html(class=v style="display: inline-block; background: skyblue">up</span> along.</p><div class=v )html"
      u8R"html(style="height: 50px; background: #eef"><div style="writing-mode: horizontal-tb; border: 1px solid )html"
      u8R"html(green; background: white">Horizontal</div></div>)html");
  }

  TEST_CASE("FragmentPainting: orthogonal flex and grid items match the render tree's", "[FragmentPainting]")
  {
    // Vertical and sideways items in a horizontal flex row and grid, sized along their own axes.
    CheckFragmentPaintingMatchesRenderTree(
      "orthogonal flex and grid items",
      u8R"html(<!DOCTYPE html><style>body { font: 13px "Liberation Sans"; margin: 8px } .v { writing-mode: )html"
      u8R"html(vertical-rl; border: 1px solid navy; padding: 2px 4px } .s { writing-mode: sideways-lr }</style>)html"
      u8R"html(<div style="display: flex; gap: 4px; height: 80px; background: #eee"><div class=v style="background: )html"
      u8R"html(coral">One</div><div class="v s" style="background: wheat; flex: 1">Two</div></div><div )html"
      u8R"html(style="display: grid; grid-template-columns: auto 1fr; grid-template-rows: 60px; background: #ddd; )html"
      u8R"html(margin-top: 4px"><div class=v style="background: coral">Grid item text</div><div class="v s" )html"
      u8R"html(style="background: wheat">Three</div></div>)html");
  }

  TEST_CASE("FragmentPainting: absolutely positioned children of flex and grid containers paint in order",
            "[FragmentPainting][css-flexbox-1:order-modified-document-order]")
  {
    // In document order with the items, as if their own `order` were 0.
    CheckFragmentPaintingMatchesRenderTree(
      "out-of-flow-order",
      u8R"html(<!DOCTYPE html><style>body { margin: 6px } section { height: 30px; margin-bottom: 8px; position: relative } )html"
      u8R"html(.g { display: grid; grid: 26px / 40px } .f { display: flex } i { position: relative; width: 30px; height: 20px; grid-area: 1 / 1 } )html"
      u8R"html(b { position: absolute; width: 20px; height: 28px; left: 15px; top: 5px; background: green } i { background: gold } i + i { background: teal; left: 5px }</style>)html"
      u8R"html(<section class=g><i></i><b></b></section><section class=g><b></b><i></i></section>)html"
      u8R"html(<section class=g><i></i><b></b><i></i></section><section class=f><i></i><b></b><i></i></section>)html");
    // The render tree doesn't paint positioned items by `order` (see KNOWN-ISSUES.md).
    CheckScenesPaintLike(
      "out-of-flow-order-modified",
      {{u8R"html(<style>body{margin:6px}section{height:30px;position:relative;display:flex}i{position:relative;width:30px;)html"
        u8R"html(height:20px;background:gold}b{position:absolute;width:20px;height:28px;left:15px;top:5px;background:green})html"
        u8R"html(#t{background:teal;left:5px}</style><section><b style='order:2'></b><i style='order:1'></i><i id=t style='order:-1'></i></section>)html",
        u8R"html(<style>body{margin:6px}section{height:30px;position:relative;display:flex}i{position:relative;width:30px;)html"
        u8R"html(height:20px;background:gold}b{position:absolute;width:20px;height:28px;left:15px;top:5px;background:green})html"
        u8R"html(#t{background:teal;left:5px}</style><section><b style='z-index:2'></b><i style='order:1;z-index:3'></i><i id=t style='z-index:1'></i></section>)html"}});
  }

  TEST_CASE("FragmentPainting: scrolled flex containers match the render tree's", "[FragmentPainting]")
  {
    // A flex container clips and scrolls its items like a block, and a reversed or end-aligned one starts
    // scrolled to its start, reaching the items pushed out of it.
    CheckFragmentPaintingMatchesRenderTree(
      "flex-scrolled",
      u8R"html(<!DOCTYPE html><style>body { margin: 6px } section { display: flex; width: 70px; height: 50px; )html"
      u8R"html(border: 2px solid teal; margin: 3px; background: lightyellow; overflow: auto; float: left } )html"
      u8R"html(b { flex: none; width: 30px; height: 30px; border: 2px solid navy } )html"
      u8R"html(b:nth-child(1) { background: coral } b:nth-child(2) { background: gold } b:nth-child(3) { background: plum })html"
      u8R"html(</style><section id=a><b></b><b></b><b></b></section>)html"
      u8R"html(<section id=b style="flex-direction: row-reverse"><b></b><b></b><b></b></section>)html"
      u8R"html(<section id=c style="flex-direction: column-reverse"><b></b><b></b></section>)html"
      u8R"html(<section id=d style="justify-content: center"><b></b><b></b><b></b></section>)html"
      u8R"html(<section id=e style="flex-direction: row-reverse"><b></b><b></b><b></b></section>)html",
      {{u8"a", {20, 0}}, {u8"e", {-20, 0}}});
  }

  TEST_CASE("FragmentPainting: positioned boxes match the render tree's", "[FragmentPainting]")
  {
    // Positioned boxes paint over the block flow in tree order, unless their z-indices say otherwise: a
    // negative one goes under the blocks, and a box establishing a stacking context keeps its children in it.
    CheckFragmentPaintingMatchesRenderTree(
      "positioned",
      u8R"html(<!DOCTYPE html><style>body { font: 14px "Liberation Sans"; margin: 8px } div { width: 80px; height: 40px })html"
      u8R"html(.a { position: absolute }</style>)html"
      u8R"html(<div style="background: #ccc; position: relative; left: 20px; top: 10px; border: 2px solid">Relative)html"
      u8R"html(<div class=a style="right: -50px; bottom: -30px; background: rgb(255 0 0 / 70%)"></div></div>)html"
      u8R"html(<div style="background: orange; height: 60px">In flow</div>)html"
      u8R"html(<div class=a style="left: 60px; top: 70px; background: blue; z-index: 2"></div>)html"
      u8R"html(<div class=a style="left: 150px; top: 60px; background: green; z-index: 1">)html"
      u8R"html(<div class=a style="left: 20px; top: 20px; background: purple; z-index: 5"></div></div>)html"
      u8R"html(<div class=a style="left: 4px; top: 100px; width: 200px; background: teal; z-index: -1"></div>)html"
      u8R"html(<div style="position: fixed; right: 0; bottom: 0; width: auto; height: auto; padding: 4px; )html"
      u8R"html(background: yellow; border: 1px solid">Fixed</div>)html");
  }

  TEST_CASE("FragmentPainting: shadow trees and skipped content match the render tree's",
            "[FragmentPainting][css-scoping-1][css-contain-2]")
  {
    // A shadow host paints its shadow tree, with the nodes assigned to its slots in their place; a closed
    // `details` element and other boxes whose content is skipped paint none of it.
    CheckFragmentPaintingMatchesRenderTree(
      "shadow trees",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 13px/18px "Liberation Sans" } div { margin-bottom: 6px })html"
      u8R"html(</style><div><template shadowrootmode=open><style>p { margin: 0; border: 2px solid #238; )html"
      u8R"html(background: #dde4ff } ::slotted(b) { color: #c35 }</style><p>Shadow <slot></slot> end</p></template>)html"
      u8R"html(light <b>slotted</b></div><details><summary>Closed</summary>Hidden content</details>)html"
      u8R"html(<details open><summary>Open</summary>Shown content</details><div style="content-visibility: )html"
      u8R"html(hidden; border: 2px solid #c35; background: #fc8; contain-intrinsic-size: 120px 20px; width: )html"
      u8R"html(max-content">Skipped</div><div style="contain: size; border: 1px solid; height: 10px">Overflowing )html"
      u8R"html(contained text</div>)html");
  }

  TEST_CASE("FragmentPainting: SVG images match the render tree's",
            "[FragmentPainting][css-images-3][css-backgrounds-3]")
  {
    // Each is laid out at the size it's drawn at, whatever sizes others show the same image at.
    CheckFragmentPaintingMatchesRenderTree(
      "svg images",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 13px/18px "Liberation Sans" }</style>)html"
      u8R"html(<style>i { display: inline-block; width: 40px; height: 40px; margin-right: 6px)html"
      u8R"html(; border: 1px solid }</style><i style="background: url(&quot;data:image/svg+xm)html"
      u8R"html(l,%3Csvg xmlns='http://www.w3.org/2000/svg' width='16' height='16'%3E%3Cpath d)html"
      u8R"html(='M0 0h16v16z' fill='%23238'/%3E%3Ccircle cx='5' cy='11' r='4' fill='%23c35'/%)html"
      u8R"html(3E%3C/svg%3E&quot;)"></i><i style="background: url(&quot;data:image/svg+xml,%3)html"
      u8R"html(Csvg xmlns='http://www.w3.org/2000/svg' width='16' height='16'%3E%3Cpath d='M0)html"
      u8R"html( 0h16v16z' fill='%23238'/%3E%3Ccircle cx='5' cy='11' r='4' fill='%23c35'/%3E%3)html"
      u8R"html(C/svg%3E&quot;) 0 0/10px 10px"></i><i style="background: url(&quot;data:image/)html"
      u8R"html(svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 20 10'%3E%3Cell)html"
      u8R"html(ipse cx='10' cy='5' rx='9' ry='4' fill='%23283'/%3E%3C/svg%3E&quot;) no-repeat)html"
      u8R"html("></i><i style="background: #c35; mask: url(&quot;data:image/svg+xml,%3Csvg xm)html"
      u8R"html(lns='http://www.w3.org/2000/svg' width='16' height='16'%3E%3Cpath d='M0 0h16v1)html"
      u8R"html(6z' fill='%23238'/%3E%3Ccircle cx='5' cy='11' r='4' fill='%23c35'/%3E%3C/svg%3)html"
      u8R"html(E&quot;) 0 0/13px 13px"></i><i style="border: 8px solid; border-image: url(&qu)html"
      u8R"html(ot;data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='16' hei)html"
      u8R"html(ght='16'%3E%3Cpath d='M0 0h16v16z' fill='%23238'/%3E%3Ccircle cx='5' cy='11' r)html"
      u8R"html(='4' fill='%23c35'/%3E%3C/svg%3E&quot;) 5"></i><br><img src="data:image/svg+xm)html"
      u8R"html(l,%3Csvg xmlns='http://www.w3.org/2000/svg' width='16' height='16'%3E%3Cpath d)html"
      u8R"html(='M0 0h16v16z' fill='%23238'/%3E%3Ccircle cx='5' cy='11' r='4' fill='%23c35'/%)html"
      u8R"html(3E%3C/svg%3E"> <img src="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/20)html"
      u8R"html(00/svg' width='16' height='16'%3E%3Cpath d='M0 0h16v16z' fill='%23238'/%3E%3Cc)html"
      u8R"html(ircle cx='5' cy='11' r='4' fill='%23c35'/%3E%3C/svg%3E" width=37 height=29> <i)html"
      u8R"html(mg src="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox=')html"
      u8R"html(0 0 20 10'%3E%3Cellipse cx='10' cy='5' rx='9' ry='4' fill='%23283'/%3E%3C/svg%)html"
      u8R"html(3E" width=50> <img src="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/200)html"
      u8R"html(0/svg' viewBox='0 0 20 10'%3E%3Cellipse cx='10' cy='5' rx='9' ry='4' fill='%23)html"
      u8R"html(283'/%3E%3C/svg%3E" style="object-fit: contain; width: 40px; height: 40px"> <i)html"
      u8R"html(mg src="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='16)html"
      u8R"html(' height='16'%3E%3Cpath d='M0 0h16v16z' fill='%23238'/%3E%3Ccircle cx='5' cy=')html"
      u8R"html(11' r='4' fill='%23c35'/%3E%3C/svg%3E" style="zoom: 1.5">)html");
  }

  TEST_CASE("FragmentPainting: checkboxes and radio buttons match the render tree's",
            "[FragmentPainting][html-checkables]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 13px/18px "Liberation Sans" }<)html"
      u8R"html(/style>)html";
    CheckFragmentPaintingMatchesRenderTree(
      "checkboxes and radio buttons",
      utf8_string(style)
        + u8R"html(<input type=checkbox> <input type=checkbox checked> <input type=checkbox id=mi)html"
          u8R"html(xed checked> <input type=radio> <input type=radio checked> <br><input type=che)html"
          u8R"html(ckbox disabled> <input type=checkbox checked disabled> <input type=radio disab)html"
          u8R"html(led checked> text <br><input type=checkbox checked style="width: 30px; height:)html"
          u8R"html( 30px"> <input type=radio checked style="width: 30px; height: 30px"> <input ty)html"
          u8R"html(pe=checkbox checked style="accent-color: #c35"> <input type=radio checked styl)html"
          u8R"html(e="accent-color: #283"> <input type=checkbox style="outline: auto"> <span styl)html"
          u8R"html(e="color-scheme: dark"><input type=checkbox checked> <input type=radio></span>)html",
      {},
      [](web::Document &document)
      {
        Downcast<web::HTMLInputElement>(
          Downcast<web::HTMLElement>(static_cast<web::Element &>(*document.GetElementById(u8"mixed"))))
          .SetIndeterminate(true);
      });
    CheckFragmentPaintingMatchesRenderTree(
      "styled checkboxes",
      utf8_string(style)
        + u8R"html(<style>.p { appearance: none; width: 20px; height: 20px; border: 2px solid #23)html"
          u8R"html(8; border-radius: 5px } .p:checked { background: #9cf } .r { border-radius: 50)html"
          u8R"html(% }</style><input class=p type=checkbox> <input class=p type=checkbox checked>)html"
          u8R"html( <input class="p r" type=radio checked> <input type=checkbox checked style="bo)html"
          u8R"html(rder: 3px solid red; background: lime; box-shadow: 2px 2px black"> <input type)html"
          u8R"html(=radio style="opacity: .5"> <input type=checkbox checked style="transform: rot)html"
          u8R"html(ate(20deg); zoom: 2"> <span style="float: right"><input type=checkbox checked )html"
          u8R"html(style="display: block"></span>)html");
  }

  TEST_CASE("FragmentPainting: transformed boxes at fractional positions match the render tree's",
            "[FragmentPainting][css-transforms-1]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "transforms at fractional positions",
      u8R"html(<!DOCTYPE html><style>div { position: absolute; width: 24.5px; height: 24px; b)html"
      u8R"html(ackground: #38e } div div { background: #fc6; width: 9px; height: 9px; left: 3)html"
      u8R"html(.4px; top: 2.6px }</style><div style="left: 30.4px; top: 20px; transform: rota)html"
      u8R"html(te(20deg)"></div><div style="left: 80.6px; top: 20.7px; transform: scale(1.5)")html"
      u8R"html(></div><div style="left: 130.4px; top: 20.4px; transform: rotate(10deg)"><div>)html"
      u8R"html(</div></div><div style="left: 180.6px; top: 20.3px; transform: rotate(10deg)">)html"
      u8R"html(<div style="transform: rotate(30deg)"></div></div><div style="left: 230.3px; t)html"
      u8R"html(op: 20.6px; padding: 3.3px; transform: rotate(45deg); transform-box: content-b)html"
      u8R"html(ox; transform-origin: 0 0"></div><p style="margin-top: 80px">a <span style="di)html"
      u8R"html(splay: inline-block; width: 24px; height: 24px; background: #38e; transform: r)html"
      u8R"html(otate(20deg)"></span>)html");
  }

  TEST_CASE("FragmentPainting: ranges match the render tree's", "[FragmentPainting][html-ranges]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "ranges", u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
                u8R"html(/style><input type=range value=20> <input type=range value=70 disabled><input )html"
                u8R"html(type=range value=30 dir=rtl> <input type=range value=30 style="accent-color: r)html"
                u8R"html(ed; width: 80px"><br><input type=range value=60 style="background: yellow; bor)html"
                u8R"html(der: 3px solid blue; padding: 4px; box-shadow: 2px 2px 3px"> <input type=range)html"
                u8R"html( value=50 style="appearance: none; background: lime"><br><input type=range val)html"
                u8R"html(ue=40 style="color-scheme: dark"> <input type=range min=5 max=5>)html");

    CheckFragmentPaintingMatchesRenderTree(
      "focused range",
      u8R"html(<!DOCTYPE html><style>input:focus { outline: auto } #b:focus { outline: 2px so)html"
      u8R"html(lid red }</style><input id=a type=range value=20>)html",
      {},
      [](web::Document &document)
      {
        document.Selection().SetFocused(true);
        Downcast<web::HTMLElement>(*document.GetElementById(u8"a")).Focus();
      });

    CheckFragmentPaintingMatchesRenderTree(
      "vertical ranges",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><input type=range value=20 style="writing-mode: vertical-lr"> <input ty)html"
      u8R"html(pe=range value=20 style="writing-mode: vertical-rl; direction: rtl"> <input ty)html"
      u8R"html(pe=range value=20 style="writing-mode: sideways-lr; accent-color: green"><data)html"
      u8R"html(list id=ticks><option value=0><option value=30><option value=100></datalist> <)html"
      u8R"html(input type=range value=70 list=ticks style="writing-mode: vertical-lr">)html");

    CheckFragmentPaintingMatchesRenderTree(
      "range ticks",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><datalist id=ticks><option value=0><option value=30><option value=100><)html"
      u8R"html(/datalist><input type=range list=ticks value=10> <input type=range list=ticks )html"
      u8R"html(dir=rtl value=10 style="color: red"><br><input type=range list=ticks style="zo)html"
      u8R"html(om: 1.5; padding: 3px 9.5px; margin-left: 3.3px"><br><input type=range list=ti)html"
      u8R"html(cks style="width: 80.5px">)html");
  }

  TEST_CASE("FragmentPainting: progress bars match the render tree's",
            "[FragmentPainting][html-progress-bars]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "progress bars",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><progress value=1 max=4></progress><br><progress value=0></progress> <p)html"
      u8R"html(rogress value=1 style="width: 70.5px; accent-color: red"></progress><br><progr)html"
      u8R"html(ess value=0.3 style="margin: 6px; border: 2px solid red; padding: 3px; backgro)html"
      u8R"html(und: yellow; height: 40px"></progress><br><progress value=0.3 dir=rtl style="m)html"
      u8R"html(argin-left: 20.4px"></progress><br><progress value=0.3 style="appearance: none)html"
      u8R"html(; height: 21px"></progress> <progress value=0.3 style="color-scheme: dark"></p)html"
      u8R"html(rogress>)html");
  }

  TEST_CASE("FragmentPainting: meters match the render tree's", "[FragmentPainting][html-meters]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "meters", u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
                u8R"html(/style><meter value=0.6></meter> <meter min=1 max=5 value=2 low=3 high=4 optim)html"
                u8R"html(um=5></meter> <meter min=1 max=5 value=3.5 low=3 high=4 optimum=5></meter><br>)html"
                u8R"html(<meter value=0.7 style="width: 170.5px; height: 31px; border: 2px dashed red; )html"
                u8R"html(padding: 3px; background: yellow; border-radius: 9px"></meter> <meter dir=rtl )html"
                u8R"html(value=0.25></meter><br><meter value=1 style="appearance: none; border: 4px sol)html"
                u8R"html(id blue"></meter>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "bordered meters",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><meter value=0.4 style="border: 4px solid blue; height: 30px"></meter> )html"
      u8R"html(<meter value=0.4 style="appearance: auto; border: 4px solid blue; height: 30px)html"
      u8R"html("></meter><br><progress value=0.4 style="appearance: auto; border: 4px solid b)html"
      u8R"html(lue; padding: 3px; margin: 5px"></progress>)html");
    // Declaring a border turns the native appearance off, but animating one doesn't. No theme draws meters,
    // so their style does.
    auto image = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } @keyframes a { from, to { border: 5px)html"
      u8R"html( solid red } } meter { display: block; animation: a 1s paused }</style><meter>)html"
      u8R"html(</meter>)html");
    CHECK(image.first.Pixels[2u * image.first.Width + 2u] == Array<uint8, 4> {255, 0, 0, 255});
  }

  TEST_CASE("FragmentPainting: file inputs match the render tree's", "[FragmentPainting][html-file-inputs]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "file inputs",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style>text <input type=file><br><input type=file multiple style="color: green)html"
      u8R"html(; width: 250px; border: 2px solid; padding: 3px 7.5px"><br><input type=file di)html"
      u8R"html(r=rtl disabled><br><input type=file style="visibility: hidden">)html");
    auto choose = [](web::Document &document)
    {
      for (auto [id, paths] : std::initializer_list<Pair<utf8_stringview, List<utf8_string>>> {
             {u8"a", {u8"C:/drops/notes.txt"}},
             {u8"b", {u8"C:/drops/a-very-long-file-name-indeed.txt"}},
             {u8"c", {u8"C:/drops/a.txt", u8"C:/drops/b.txt"}},
             {u8"d", {u8"C:/drops/notes.txt"}},
             {u8"e", {u8"C:/drops/notes.txt"}}})
      {
        List<Ref<web::File>> files;
        for (const auto &path : paths)
        {
          files.push_back(web::File::Create(path));
        }
        Downcast<web::HTMLInputElement>(*document.GetElementById(id))
          .SetFiles(web::FileList::Create(krys::move(files)));
      }
    };
    CheckFragmentPaintingMatchesRenderTree(
      "file names",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><input id=a type=file><br><input id=b type=file style="width: 200px"><b)html"
      u8R"html(r><input id=c type=file multiple dir=rtl style="text-indent: 9px"><br><input i)html"
      u8R"html(d=d type=file style="width: 90px"><br><input id=e type=file style="unicode-bid)html"
      u8R"html(i: bidi-override; direction: rtl">)html",
      {}, choose);
    CheckFragmentPaintingMatchesRenderTree(
      "file input buttons",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(#a::file-selector-button { margin: 3px 20px 5px 7px } #b::file-selector-button)html"
      u8R"html( { display: none } #c::file-selector-button { font-size: 25px; padding: 9.4px;)html"
      u8R"html( margin-left: 1.3px; box-shadow: 0 4px blue } #d::file-selector-button { displ)html"
      u8R"html(ay: block; height: 41px; width: 90px }</style><input id=a type=file><br><input)html"
      u8R"html( id=b type=file style="padding: 3px"><br><input id=c type=file><br><input id=d)html"
      u8R"html( type=file style="border-radius: 9px; border: 3px solid; overflow: hidden">)html");
    CheckFragmentPaintingMatchesRenderTree(
      "clipped file inputs",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(#b::file-selector-button { visibility: visible }</style><input type=file style)html"
      u8R"html(="height: 14px; border: 2px solid; margin-bottom: 20px"><br><input id=b type=f)html"
      u8R"html(ile style="visibility: hidden"><br><input type=file style="height: 15.5px; pad)html"
      u8R"html(ding: 1px; margin-top: 0.3px">)html");
  }

  TEST_CASE("FragmentPainting: colour inputs match the render tree's",
            "[FragmentPainting][html-colour-inputs]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "colour inputs",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><input type=color> <input type=color value="#ff8000" style="width: 80.5)html"
      u8R"html(px; height: 40px"> <input type=color value="#00aa00" disabled><br><input type=)html"
      u8R"html(color value="#0000ff" style="border: 3px solid red; padding: 3px; border-radiu)html"
      u8R"html(s: 9px"> <input type=color value="#ff00ff" style="appearance: none"> <input ty)html"
      u8R"html(pe=color value="#ffff00" style="zoom: 1.5">)html");
  }

  TEST_CASE("FragmentPainting: date and time inputs match the render tree's",
            "[FragmentPainting][html-date-inputs]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "date and time inputs",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><input type=date> <input type=date value=2026-12-22 style="color: green)html"
      u8R"html("><br><input type=time value=13:45 disabled> <input type=month value=2026-12><)html"
      u8R"html(br><input type=datetime-local value=2026-12-22T09:30><br><input type=week valu)html"
      u8R"html(e=2026-W52 style="border: 3px solid red; padding: 3px; border-radius: 9px; wid)html"
      u8R"html(th: 90px">)html");
    CheckFragmentPaintingMatchesRenderTree(
      "focused date input",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><input id=a type=date value=2026-12-22>)html",
      {},
      [](web::Document &document) { Downcast<web::HTMLElement>(*document.GetElementById(u8"a")).Focus(); });
  }

  TEST_CASE("FragmentPainting: boxes smaller than their scrollbars match the render tree's",
            "[FragmentPainting][css-overflow-3]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "boxes smaller than their scrollbars",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(.s { overflow: scroll; box-sizing: border-box; border: 1px solid; background: )html"
      u8R"html(lime; margin-bottom: 4px }</style><div class=s style="width: 6px; height: 40px)html"
      u8R"html(">x</div><div class=s style="width: 60px; height: 9px">x</div><div class=s sty)html"
      u8R"html(le="width: 12px; height: 12px">x</div><div class=s dir=rtl style="width: 12px;)html"
      u8R"html( height: 40px">x</div><div style="float: left; width: min-content; border: 1px)html"
      u8R"html( solid"><select multiple style="width: 50%"><option>One<option selected>Two<op)html"
      u8R"html(tion>3</select></div>)html");
  }

  TEST_CASE("FragmentPainting: fieldsets match the render tree's", "[FragmentPainting][html-fieldsets]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "fieldsets",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" }<)html"
      u8R"html(/style><fieldset><legend>Legend</legend>text</fieldset><fieldset style="border)html"
      u8R"html(: 3px solid red; border-radius: 12px; background: lime"><legend style="backgro)html"
      u8R"html(und: aqua; color: blue">Leg</legend>text</fieldset><fieldset style="border: 14)html"
      u8R"html(px solid rgba(0, 0, 255, .5); padding: 2px"><legend style="line-height: 8px; f)html"
      u8R"html(ont-size: 8px">short</legend>x</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset decorations",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } legend { padding: 0; height: 24px; )html"
      u8R"html(background: rgba(255, 0, 0, .4) }</style><fieldset style="border: 8px dashed; )html"
      u8R"html(background: linear-gradient(red, blue) padding-box"><legend>Legend</legend></f)html"
      u8R"html(ieldset><fieldset style="box-shadow: 3px 3px 2px, inset 0 0 6px red; outline: )html"
      u8R"html(2px solid green"><legend>Legend</legend>x</fieldset><fieldset style="border: 6)html"
      u8R"html(px double; background: linear-gradient(red, blue) content-box; padding: 4px"><)html"
      u8R"html(legend>Legend</legend>x</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset border images",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px }</style><fieldset style="border: 10p)html"
      u8R"html(x solid; border-image: linear-gradient(red, blue) 10"><legend>Legend</legend>x)html"
      u8R"html(</fieldset><fieldset style="border: 10px solid rgba(0, 0, 0, .3); border-radiu)html"
      u8R"html(s: 15px; background: url(data:,) lime"><legend>Legend</legend>x</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset legends across",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } fieldset { width: 90px; float: left)html"
      u8R"html( }</style><fieldset><legend style="text-align: center">Leg</legend>x</fieldset)html"
      u8R"html(><fieldset><legend style="text-align: right">Leg</legend>x</fieldset><fieldset)html"
      u8R"html( dir=rtl><legend style="">Leg</legend>x</fieldset><fieldset><legend style="pos)html"
      u8R"html(ition: relative; left: 9px; top: 6px; background: aqua">Leg</legend>x</fieldse)html"
      u8R"html(t><fieldset><legend style="overflow: hidden; height: 9px; background: aqua">Le)html"
      u8R"html(g</legend>x</fieldset><fieldset><legend style="opacity: .5; background: aqua">)html"
      u8R"html(Leg</legend>x</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "hidden fieldsets",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px }</style><fieldset style="visibility:)html"
      u8R"html( hidden"><legend style="visibility: visible">Leg</legend>text</fieldset><field)html"
      u8R"html(set><legend style="visibility: hidden">Leg</legend>text</fieldset><fieldset st)html"
      u8R"html(yle="content-visibility: hidden"><legend>Legend</legend>text</fieldset><fields)html"
      u8R"html(et style="opacity: .5"><legend>Legend</legend>text</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset legend contents",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px }</style><fieldset style="height: 40p)html"
      u8R"html(x"><legend style="outline: 2px solid red">a<i style="float: left; width: 9px; )html"
      u8R"html(height: 9px; background: blue"></i><b style="position: relative; top: 5px; bac)html"
      u8R"html(kground: aqua">b</b><span style="display: inline-block; overflow: hidden; heig)html"
      u8R"html(ht: 9px; background: lime">cc</span></legend><p style="margin: -14px 0; backgr)html"
      u8R"html(ound: pink">over</p></fieldset><fieldset style="display: flex"><legend>flex</l)html"
      u8R"html(egend><i style="background: pink; margin-top: -9px">item</i></fieldset><fields)html"
      u8R"html(et style="display: grid"><legend>grid</legend><i style="background: pink">item)html"
      u8R"html(</i></fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "vertical fieldsets",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } fieldset { height: 70px; float: lef)html"
      u8R"html(t; border: 6px solid rgba(255, 0, 0, .5) }</style><fieldset style="writing-mod)html"
      u8R"html(e: vertical-rl"><legend style="background: aqua">Leg</legend><i style="display)html"
      u8R"html(: block; width: 15px; height: 20px; background: blue"></i></fieldset><fieldset)html"
      u8R"html( style="writing-mode: vertical-lr"><legend style="background: aqua">Leg</legen)html"
      u8R"html(d><i style="display: block; width: 15px; height: 20px; background: blue"></i><)html"
      u8R"html(/fieldset><fieldset style="writing-mode: sideways-lr"><legend style="backgroun)html"
      u8R"html(d: aqua">Leg</legend><i style="display: block; width: 15px; height: 20px; back)html"
      u8R"html(ground: blue"></i></fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "clipping fieldsets",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } fieldset { height: 30px; width: 90p)html"
      u8R"html(x; float: left; border: 4px solid rgba(255, 0, 0, .5); padding: 3px }</style><)html"
      u8R"html(fieldset style="overflow: hidden"><legend style="">Legend</legend><p style="ma)html"
      u8R"html(rgin: 0; background: pink">one two three four five</p></fieldset><fieldset sty)html"
      u8R"html(le="overflow: hidden; border-radius: 12px"><legend style="">Legend</legend><p )html"
      u8R"html(style="margin: 0; background: pink">one two three four five</p></fieldset><fie)html"
      u8R"html(ldset style="overflow: scroll; height: 48px"><legend style="">Legend</legend><)html"
      u8R"html(p style="margin: 0; background: pink">one two three four five</p></fieldset><f)html"
      u8R"html(ieldset style="overflow: hidden; height: 48px"><legend style="overflow: hidden)html"
      u8R"html(; background: aqua">Legend</legend><p style="margin: 0; background: pink">one )html"
      u8R"html(two three four five</p></fieldset><fieldset style="overflow: clip"><legend sty)html"
      u8R"html(le="position: relative; background: aqua">Legend</legend><p style="margin: 0; )html"
      u8R"html(background: pink">one two three four five</p></fieldset><fieldset style="overf)html"
      u8R"html(low: hidden; position: relative; z-index: 0"><legend style="width: 80px; backg)html"
      u8R"html(round: aqua">Legend</legend><p style="margin: 0; background: pink">one two thr)html"
      u8R"html(ee four five</p></fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset columns",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans"; orphans: 1; widows: 1 } )html"
      u8R"html(fieldset { background: gold; margin: 4px } fieldset { columns: 3; column-rule:)html"
      u8R"html( 2px solid red; width: 220px }</style><fieldset><legend>Legend</legend>one two)html"
      u8R"html( three four five six seven eight nine ten eleven</fieldset><fieldset style="ov)html"
      u8R"html(erflow: hidden; height: 40px"><legend style="overflow: hidden; background: aqu)html"
      u8R"html(a">Legend</legend>one two three four five six seven eight nine ten eleven</fie)html"
      u8R"html(ldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "scrolled fieldsets",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } fieldset { height: 40px; width: 90p)html"
      u8R"html(x; float: left; overflow: auto }</style><fieldset id=a><legend style="backgrou)html"
      u8R"html(nd: aqua; ">Leg</legend><p style="margin: 0; background: pink">one two three f)html"
      u8R"html(our five six seven</p></fieldset><fieldset id=b><legend style="background: aqu)html"
      u8R"html(a; overflow: hidden">Leg</legend><p style="margin: 0; background: pink">one tw)html"
      u8R"html(o three four five six seven</p></fieldset><fieldset id=c><legend style="backgr)html"
      u8R"html(ound: aqua; position: relative">Leg</legend><p style="margin: 0; background: p)html"
      u8R"html(ink">one two three four five six seven</p></fieldset><fieldset id=d><legend st)html"
      u8R"html(yle="background: aqua; opacity: .5">Leg</legend><p style="margin: 0; backgroun)html"
      u8R"html(d: pink">one two three four five six seven</p></fieldset>)html",
      {{u8"a", {0, 17}}, {u8"b", {0, 17}}, {u8"c", {0, 17}}, {u8"d", {0, 17}}});
  }

  TEST_CASE("FragmentPainting: a scrollable box is painted in its flow under what follows it",
            "[FragmentPainting][css-overflow-3]")
  {
    // The render tree paints it after its flow, over what follows it (KNOWN-ISSUES.md).
    auto image = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 }</style><div style="overflow: auto; he)html"
      u8R"html(ight: 30px; background: lime"><p style="height: 90px; margin: 0"></p></div><di)html"
      u8R"html(v style="margin-top: -10px; height: 20px; background: blue"></div>)html");
    CHECK(image.first.Pixels[25u * image.first.Width + 10u] == Array<uint8, 4> {0, 0, 255, 255});
    CHECK(image.first.Pixels[10u * image.first.Width + 10u] == Array<uint8, 4> {0, 255, 0, 255});
  }

  TEST_CASE("FragmentPainting: boxes clipping their overflow paint with their flow, as the render tree's",
            "[FragmentPainting][css-overflow-3]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "clipping boxes under what follows",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(.o { margin: -10px 0 4px; background: pink } .c { height: 25px; width: 90px; b)html"
      u8R"html(ackground: lime; border: 2px solid }</style><div class=c style="overflow: hidd)html"
      u8R"html(en">one two <i>three</i> four five<u style="float: right; background: red">f</)html"
      u8R"html(u></div><div class=o>over</div><div class=c style="overflow: hidden; border-ra)html"
      u8R"html(dius: 9px">one two <i>three</i> four five<u style="float: right; background: r)html"
      u8R"html(ed">f</u></div><div class=o>over</div><div class=c style="float: left; overflo)html"
      u8R"html(w: hidden">one two <i>three</i> four five<u style="float: right; background: r)html"
      u8R"html(ed">f</u></div><div class=o>over</div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "boxes with clipped overflow",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(.o { margin: -10px 0 4px; background: pink } .c { height: 25px; width: 90px; b)html"
      u8R"html(ackground: lime; border: 2px solid }</style><div class=c style="overflow: clip)html"
      u8R"html(">one two <i>three</i> four five<u style="float: right; background: red">f</u>)html"
      u8R"html(</div><div class=o>over</div><div class=c style="overflow: clip; border-radius)html"
      u8R"html(: 9px">one two <i>three</i> four five<u style="float: right; background: red">)html"
      u8R"html(f</u></div><div class=o>over</div><div style="overflow: clip; border: 2px soli)html"
      u8R"html(d">x<u style="float: left; height: 35px; background: red">f</u></div>beside<di)html"
      u8R"html(v style="overflow: hidden">avoids</div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "clipping boxes on lines",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(.o { margin: -10px 0 4px; background: pink }</style><div>a <span style="displa)html"
      u8R"html(y: inline-block; overflow: hidden; height: 15px; background: lime">clipped<br>)html"
      u8R"html(b</span> <input value=text style="overflow: hidden; border-radius: 8px"></div>)html"
      u8R"html(<div class=o>over</div><div style="display: flex"><b style="overflow: hidden; )html"
      u8R"html(height: 12px; background: lime; outline: 2px solid red">item</b></div><div cla)html"
      u8R"html(ss=o>over</div><table style="border-collapse: collapse"><tr><td style="overflo)html"
      u8R"html(w: hidden; border: 3px solid; background: lime">cell</table><div class=o>over<)html"
      u8R"html(/div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "scrolled clipping boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans"; orphans: 1; widows: 1 } )html"
      u8R"html(.o { margin: -10px 0 4px; background: pink } .c { height: 25px; width: 90px; b)html"
      u8R"html(ackground: lime; overflow: hidden }</style><div id=a class=c>one two three fou)html"
      u8R"html(r five<p style="overflow: hidden; background: aqua; height: 20px">in</p></div>)html"
      u8R"html(<div class=o>over</div><div id=b class=c>one <span style="position: relative; )html"
      u8R"html(background: aqua">two</span> three four<div style="overflow: auto; height: 20p)html"
      u8R"html(x">x<br>y</div></div><div class=o>over</div><div id=c class=c style="columns: )html"
      u8R"html(2; column-rule: 1px solid">one two three four five six</div><div class=o>over<)html"
      u8R"html(/div>)html",
      {{u8"a", {0, 15}}, {u8"b", {0, 15}}, {u8"c", {0, 9}}});
  }

  TEST_CASE("FragmentPainting: fieldsets with uncommon legends match the render tree's",
            "[FragmentPainting][html-fieldsets]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset legends after content",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } p { margin: 0; background: pink }</)html"
      u8R"html(style><fieldset style="border-width: 6px"><p style="position: relative; top: -)html"
      u8R"html(14px; left: 9px">before</p><legend style="position: relative; background: aqua)html"
      u8R"html(">Legend</legend>text</fieldset><fieldset style="border-width: 6px"><legend st)html"
      u8R"html(yle="margin-bottom: -20px; background: aqua">Up</legend>text</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset columns with positioned legends",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } p { margin: 0; background: pink } f)html"
      u8R"html(ieldset { columns: 2 }</style><fieldset><legend style="position: relative; bac)html"
      u8R"html(kground: aqua">Legend</legend>one two three four five six seven eight nine ten)html"
      u8R"html(</fieldset><fieldset><legend>a <b style="position: relative; top: 4px; backgro)html"
      u8R"html(und: aqua">Legend</b></legend>one two three four five six seven eight nine ten)html"
      u8R"html(</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset legends past its columns",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px; columns: 2; margin-bottom: 30px }</s)html"
      u8R"html(tyle><fieldset><legend style="position: relative; top: 62px; background: aqua")html"
      u8R"html(>Legend</legend>one two three four five six seven eight nine ten</fieldset><fi)html"
      u8R"html(eldset><legend>a <b style="position: relative; top: 62px; background: aqua">Le)html"
      u8R"html(gend</b></legend>one two three four five six seven eight nine ten</fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "columns clipped by fieldsets",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(fieldset { background: gold; margin: 4px } fieldset { height: 30px; width: 110)html"
      u8R"html(px; float: left } div { columns: 2; background: pink }</style><fieldset style=)html"
      u8R"html("overflow: hidden"><legend>Legend</legend><div>a b c d e f g h i j k l m n o p)html"
      u8R"html( q r s t u v w x y z</div></fieldset><fieldset style="overflow: hidden; positi)html"
      u8R"html(on: relative"><legend>Legend</legend><div>a b c d e f g h i j k l m n o p q r )html"
      u8R"html(s t u v w x y z</div></fieldset>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "fieldset legends with columns",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans";)html"
      u8R"html( orphans: 1; widows: 1 } fieldset { background: gold; margin: 4px } p { margin: 0;)html"
      u8R"html( background: pink } fieldset { height: 60px; width: 110px; float: left;)html"
      u8R"html( padding: 3px }</style><fieldset id=a style="overflow: hidden">)html"
      u8R"html(<legend style="columns: 2; width: 90px; background: aqua">a b c d e f g h i</legend>)html"
      u8R"html(<p>one two three four five six seven eight nine</p></fieldset>)html"
      u8R"html(<fieldset id=b style="overflow: hidden; position: relative">)html"
      u8R"html(<legend style="columns: 2; width: 90px; background: aqua">a b c d e f g h i</legend>)html"
      u8R"html(<p>one two three four five six seven eight nine</p></fieldset>)html"
      u8R"html(<fieldset id=c style="overflow: clip"><legend style="columns: 2; width: 90px;)html"
      u8R"html( background: aqua">a b c d e f g h i</legend><p>one two three four five six seven )html"
      u8R"html(eight nine</p></fieldset><fieldset id=d style="">)html"
      u8R"html(<legend style="columns: 2; width: 90px; background: aqua">a b c d e f g h i</legend>)html"
      u8R"html(<p>one two three four five six seven eight nine</p></fieldset>)html",
      {{u8"a", {0, 11}}, {u8"b", {0, 11}}});
  }

  TEST_CASE("FragmentPainting: a clipping fieldset leaves the layers in its legend whole",
            "[FragmentPainting][html-fieldsets]")
  {
    // The render tree clips them with the fieldset's content (KNOWN-ISSUES.md).
    auto image = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body, fieldset, legend { margin: 0; padding: 0 } b { dis)html"
      u8R"html(play: block; position: relative; width: 40px; height: 30px; background: blue })html"
      u8R"html(</style><fieldset style="overflow: hidden; border: 10px solid; height: 60px"><)html"
      u8R"html(legend><b></b></legend></fieldset>)html");
    CHECK(image.first.Pixels[5u * image.first.Width + 25u] == Array<uint8, 4> {0, 0, 255, 255});
    CHECK(image.first.Pixels[25u * image.first.Width + 25u] == Array<uint8, 4> {0, 0, 255, 255});
  }

  TEST_CASE("FragmentPainting: list boxes match the render tree's", "[FragmentPainting][html-list-boxes]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 13px/18px "Liberation Sans" }<)html"
      u8R"html(/style>)html";
    CheckFragmentPaintingMatchesRenderTree(
      "list boxes",
      utf8_string(style)
        + u8R"html(<select multiple><option>One<option selected>Second option<option>3<optgroup l)html"
          u8R"html(abel="A group of options"><option>In it<option disabled>Off</optgroup><option>)html"
          u8R"html(Six</select> <select size=2 disabled><option>One<option selected>Second option)html"
          u8R"html(<option>3<optgroup label="A group of options"><option>In it<option disabled>Of)html"
          u8R"html(f</optgroup><option>Six</select> <select size=8><option>One<option selected>Se)html"
          u8R"html(cond option<option>3<optgroup label="A group of options"><option>In it<option )html"
          u8R"html(disabled>Off</optgroup><option>Six</select>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "styled list boxes",
      utf8_string(style)
        + u8R"html(<select multiple style="border: 5px solid #238; background: #dde4ff; border-ra)html"
          u8R"html(dius: 20px; padding: 3px 0 9px"><option>One<option selected>Second option<opti)html"
          u8R"html(on>3<optgroup label="A group of options"><option>In it<option disabled>Off</op)html"
          u8R"html(tgroup><option>Six</select> <select multiple dir=rtl style="appearance: none">)html"
          u8R"html(<option>One<option selected>Second option<option>3<optgroup label="A group of )html"
          u8R"html(options"><option>In it<option disabled>Off</optgroup><option>Six</select><br><)html"
          u8R"html(select id=s size=3 style="padding: 7px; color: #c35; text-transform: uppercase)html"
          u8R"html("><option>One<option selected>Second option<option>3<optgroup label="A group o)html"
          u8R"html(f options"><option>In it<option disabled>Off</optgroup><option>Six</select> <s)html"
          u8R"html(elect multiple style="visibility: hidden"><option>One<option selected>Second o)html"
          u8R"html(ption<option>3<optgroup label="A group of options"><option>In it<option disabl)html"
          u8R"html(ed>Off</optgroup><option>Six</select><select size=3 style="overflow: hidden"><)html"
          u8R"html(option>One<option selected>Second option<option>3<optgroup label="A group of o)html"
          u8R"html(ptions"><option>In it<option disabled>Off</optgroup><option>Six</select>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "list box rows",
      utf8_string(style)
        + u8R"html(<select size=9 style="width: 190px"><option style="text-align: left">left<opti)html"
          u8R"html(on style="text-align: right">right<option style="text-align: center">center<op)html"
          u8R"html(tion style="text-align: end">end<option style="text-align: end" dir=rtl>end<op)html"
          u8R"html(tion style="text-align: justify" dir=rtl>justify<option style="text-align: sta)html"
          u8R"html(rt">start<option style="background: #fc8; color: #a00">Styled<option style="vi)html"
          u8R"html(sibility: hidden; background: red">Hidden</select> <select size=4><option sele)html"
          u8R"html(cted style="background: red; color: lime">Sel<option disabled>Off<optgroup lab)html"
          u8R"html(el=Grp style="background: #cfc"><option style="unicode-bidi: bidi-override" di)html"
          u8R"html(r=rtl>abc(1)</optgroup></select>)html");
    // Scrolled, by whole rows and part of one.
    CheckFragmentPaintingMatchesRenderTree(
      "scrolled list boxes",
      utf8_string(style)
        + u8R"html(<select id=a size=3><option>One<option selected>Second option<option>3<optgrou)html"
          u8R"html(p label="A group of options"><option>In it<option disabled>Off</optgroup><opti)html"
          u8R"html(on>Six</select> <select id=b size=3 dir=rtl style="padding: 6px"><option>One<o)html"
          u8R"html(ption selected>Second option<option>3<optgroup label="A group of options"><opt)html"
          u8R"html(ion>In it<option disabled>Off</optgroup><option>Six</select> <select id=c size)html"
          u8R"html(=2 style="height: 45px"><option>One<option selected>Second option<option>3<opt)html"
          u8R"html(group label="A group of options"><option>In it<option disabled>Off</optgroup><)html"
          u8R"html(option>Six</select>)html",
      {{u8"a", {0, 32}}, {u8"b", {0, 21}}, {u8"c", {0, 1'000}}});
    // Focused, the selected rows are active, and the ring is around it all until Ctrl and an arrow key move
    // along its rows, and then around the active one, or its first enabled option if none is.
    for (auto id : {u8"a", u8"b", u8"c"})
    {
      CheckFragmentPaintingMatchesRenderTree(
        "focused list boxes",
        utf8_string(style)
          + u8R"html(<style>select:focus { outline: auto }</style><select id=a multiple><option>One)html"
            u8R"html(<option selected>Second option<option>3<optgroup label="A group of options"><o)html"
            u8R"html(ption>In it<option disabled>Off</optgroup><option>Six</select> <select id=b mu)html"
            u8R"html(ltiple><option disabled>Off<option>First<option>Next</select> <select id=c siz)html"
            u8R"html(e=3><option>One<option selected>Second option<option>3<optgroup label="A group)html"
            u8R"html( of options"><option>In it<option disabled>Off</optgroup><option>Six</select>)html",
        {},
        [&](web::Document &document)
        {
          auto element = document.GetElementById(id);
          REQUIRE(element);
          document.Selection().SetFocused(true);
          Downcast<web::HTMLElement>(*element).Focus();
          REQUIRE(document.Selection().IsFocusedAndActive());
          auto &select = Downcast<web::HTMLSelectElement>(Downcast<web::HTMLElement>(*element));
          (void)document.Frame()->GetEventHandler().KeyEvent(web::PlatformKeyboardEvent(
            web::PlatformEvent::Type::RawKeyDown, u8"", u8"", u8"ArrowDown", u8"ArrowDown", 0x28, false,
            false, false, {web::PlatformEvent::Modifier::ControlKey}, {}));
          REQUIRE(select.AllowsNonContiguousSelection() == select.Multiple());
          if (utf8_stringview(id) == u8"b")
          {
            select.SetActiveSelectionEndIndex(-1);
            REQUIRE(select.ActiveSelectionEndListIndex() == -1);
          }
        });
    }

    CheckFragmentPaintingMatchesRenderTree(
      "list box row directions",
      utf8_string(style)
        + u8R"html(<select size=4><option dir=rtl>abc (1)<option style="unicode-bidi: bidi-overri)html"
          u8R"html(de" dir=rtl>abc (1)<option selected style="background: red; color: lime">Sel<o)html"
          u8R"html(ptgroup label=Grp style="background: #cfc"></select>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "list boxes scrolled into padding",
      utf8_string(style)
        + u8R"html(<select id=a size=3 style="padding: 9px 0; background: white"><option style="b)html"
          u8R"html(ackground: #fc8">Row 0<option style="background: #cf8">Row 1<option style="bac)html"
          u8R"html(kground: #8fc">Row 2<option style="background: #8cf">Row 3<option style="backg)html"
          u8R"html(round: #c8f">Row 4<option style="background: #f8c">Row 5</select> <select id=b)html"
          u8R"html( size=3 style="overflow: auto"><option style="background: #fc8">Row 0<option s)html"
          u8R"html(tyle="background: #cf8">Row 1<option style="background: #8fc">Row 2<option sty)html"
          u8R"html(le="background: #8cf">Row 3<option style="background: #c8f">Row 4<option style)html"
          u8R"html(="background: #f8c">Row 5</select>)html",
      {{u8"a", {0, 20}}, {u8"b", {0, 20}}});
    CheckFragmentPaintingMatchesRenderTree(
      "list boxes of their own visibility",
      utf8_string(style)
        + u8R"html(<select size=3 style="visibility: hidden"><option style="visibility: visible; )html"
          u8R"html(background: red">Shown<option>Not</select> <select size=3 style="resize: both")html"
          u8R"html(><option>One<option selected>Second option<option>3<optgroup label="A group of)html"
          u8R"html( options"><option>In it<option disabled>Off</optgroup><option>Six</select>)html");
    // Overlay scrollbars go over the rows.
    web::ScrollbarThemeAdwaita::SetUsesOverlayScrollbars(true);
    auto classic = MakeScopeExit([] { web::ScrollbarThemeAdwaita::SetUsesOverlayScrollbars(false); });
    CheckFragmentPaintingMatchesRenderTree(
      "list boxes with overlay scrollbars",
      utf8_string(style)
        + u8R"html(<select id=a size=3><option>One<option selected>Second option<option>3<optgrou)html"
          u8R"html(p label="A group of options"><option>In it<option disabled>Off</optgroup><opti)html"
          u8R"html(on>Six</select> <select size=3 dir=rtl><option>One<option selected>Second opti)html"
          u8R"html(on<option>3<optgroup label="A group of options"><option>In it<option disabled>)html"
          u8R"html(Off</optgroup><option>Six</select>)html",
      {{u8"a", {0, 32}}});
  }

  TEST_CASE("FragmentPainting: drop-down menus match the render tree's",
            "[FragmentPainting][html-menu-lists]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 13px/18px "Liberation Sans" }<)html"
      u8R"html(/style>)html";
    CheckFragmentPaintingMatchesRenderTree(
      "menus",
      utf8_string(style)
        + u8R"html(<select><option>One<option selected>Second option<option>3</select> <select di)html"
          u8R"html(sabled><option>One<option selected>Second option<option>3</select> <select dir)html"
          u8R"html(=rtl><option>One<option selected>Second option<option>3</select><br><br><selec)html"
          u8R"html(t style="width: 60px"><option>One<option selected>Second option<option>3</sele)html"
          u8R"html(ct> <select style="height: 40px"><option>One<option selected>Second option<opt)html"
          u8R"html(ion>3</select> <select style="outline: auto"><option>Ring</select> <select><op)html"
          u8R"html(tion style="color: red">Option</select>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "styled menus",
      utf8_string(style)
        + u8R"html(<select style="border: 3px solid #238; background: #dde4ff; border-radius: 9px)html"
          u8R"html("><option>One<option selected>Second option<option>3</select> <select style="a)html"
          u8R"html(ppearance: none"><option>One<option selected>Second option<option>3</select><b)html"
          u8R"html(r><br><select style="height: 12px; border: 2px solid #c35"><option>One<option )html"
          u8R"html(selected>Second option<option>3</select> <select style="box-shadow: 3px 3px #8)html"
          u8R"html(88; color: #c35"><option>One<option selected>Second option<option>3</select> <)html"
          u8R"html(select style="background: linear-gradient(#fff, #9cf); width: 90px"><option>On)html"
          u8R"html(e<option selected>Second option<option>3</select><br><br><select style="appear)html"
          u8R"html(ance: base-select"><option>One<option selected>Second option<option>3</select>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "rounded menus",
      utf8_string(style)
        + u8R"html(<select style="appearance: none; border-radius: 30px; height: 40px; font-size:)html"
          u8R"html( 24px"><option>One<option selected>Second option<option>3</select> <select sty)html"
          u8R"html(le="appearance: none; border-radius: 50%; border-width: 4px"><option>One<optio)html"
          u8R"html(n selected>Second option<option>3</select> <select style="appearance: none; bo)html"
          u8R"html(rder-radius: 12px; padding: 6px"><option>One<option selected>Second option<opt)html"
          u8R"html(ion>3</select><br><select><option>y&#x301;&#x323;g<option selected>&Aring;g&#x)html"
          u8R"html(323;</select>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "grouped menus",
      utf8_string(style)
        + u8R"html(<select><optgroup label=Group><option>In a group</optgroup></select> <select><)html"
          u8R"html(option>Short<optgroup label=G><option selected>Grouped option</optgroup></sele)html"
          u8R"html(ct><br><select><option style="direction: rtl; unicode-bidi: bidi-override" sel)html"
          u8R"html(ected>abc (1)<option>A wider option</select> <select style="text-transform: up)html"
          u8R"html(percase"><option>upper</select> <select style="align-items: start; height: 40p)html"
          u8R"html(x"><option>top</select> <select style="align-items: end; height: 40px"><option)html"
          u8R"html(>bottom</select>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "low menus",
      utf8_string(style)
        + u8R"html(<select style="appearance: none; height: 14px; font-size: 24px"><option>One<op)html"
          u8R"html(tion selected>Second option<option>3</select><br><br><select style="appearance)html"
          u8R"html(: none; height: 22px; padding: 6px; font-size: 24px"><option>One<option select)html"
          u8R"html(ed>Second option<option>3</select>)html");
  }

  TEST_CASE("FragmentPainting: buttons match the render tree's", "[FragmentPainting][html-buttons]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 13px/18px "Liberation Sans" }<)html"
      u8R"html(/style>)html";
    CheckFragmentPaintingMatchesRenderTree(
      "buttons",
      utf8_string(style)
        + u8R"html(<button>Button</button> <input type=button value="Input"> <input type=submit> )html"
          u8R"html(<input type=reset><br><button disabled>Disabled</button> <input type=button di)html"
          u8R"html(sabled value="Disabled"> <button style="width: 90px; height: 50px">Mid</button)html"
          u8R"html(><br><button><b>Rich</b> <i>content</i></button> <button style="appearance: no)html"
          u8R"html(ne">Plain</button> <button></button> <button style="outline: auto">Ring</butto)html"
          u8R"html(n>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "styled buttons",
      utf8_string(style)
        + u8R"html(<button style="border: 3px solid #238; background: #dde4ff; border-radius: 9px)html"
          u8R"html(">Styled</button> <button style="height: 12px; border: 2px solid #c35; padding)html"
          u8R"html(: 0">Low<br>text</button> <input type=button value="Clipped text" style="width)html"
          u8R"html(: 50px; height: 14px; border: 6px solid #9cf; padding: 0"> <input type=button )html"
          u8R"html(value="Rounded clip" style="width: 60px; border: 2px solid; border-radius: 12p)html"
          u8R"html(x; padding: 0"><br><br><button style="box-shadow: 3px 3px 2px #888; background)html"
          u8R"html(: #fff">Shadow</button> <button style="overflow: hidden; width: 50px; white-sp)html"
          u8R"html(ace: nowrap">Hidden words</button> <button style="background: linear-gradient()html"
          u8R"html(#fff, #9cf)">Gradient</button>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "buttons in blocks",
      utf8_string(style)
        + u8R"html(<button style="display: block; width: 100%">Block</button><button style="float)html"
          u8R"html(: right">Float</button><div style="display: flex; gap: 4px; height: 40px"><but)html"
          u8R"html(ton>Item</button><input type=button value=Item></div><button><div style="backg)html"
          u8R"html(round: #fc9">Block in</div><div style="background: #9fc; margin: 4px">Block</d)html"
          u8R"html(iv></button> <button style="position: relative; width: 90px; height: 40px">Rel)html"
          u8R"html(<span style="position: absolute; right: 0; top: 0; background: #f9c">abs</span)html"
          u8R"html(></button> <input type=button value="Rtl" dir=rtl style="width: 70px">)html");
  }

  TEST_CASE("FragmentPainting: text fields match the render tree's", "[FragmentPainting][html-text-fields]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 13px/18px "Liberation Sans" }<)html"
      u8R"html(/style>)html";
    CheckFragmentPaintingMatchesRenderTree(
      "text fields",
      utf8_string(style)
        + u8R"html(<input value="Typed text"> <input placeholder="Placeholder"><br><input type=se)html"
          u8R"html(arch value="find" size=10> <input type=number value=42 style="width: 80px"><br)html"
          u8R"html(><input type=password value="secret" size=8> <input disabled value="Disabled" )html"
          u8R"html(size=10><br><textarea rows=3 cols=16>Several lines of text in an area that wra)html"
          u8R"html(ps</textarea> <textarea rows=2 cols=9 placeholder="Hold"></textarea>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "styled text fields",
      utf8_string(style)
        + u8R"html(<input value="Styled" style="border: 3px solid #238; background: #dde4ff; bord)html"
          u8R"html(er-radius: 9px; padding: 4px"> <input value="Clipped" style="height: 9px; bord)html"
          u8R"html(er: 2px solid #c35; padding: 0"><br><input type=search value="Low" style="heig)html"
          u8R"html(ht: 8px; border: 2px solid #283; padding: 0"> <input type=number value=7 style)html"
          u8R"html(="height: 10px; border-radius: 6px; border: 2px solid"><br><input value="Shado)html"
          u8R"html(w" style="appearance: none; box-shadow: 3px 3px 2px #888; background: #fff"> <)html"
          u8R"html(textarea rows=2 cols=8 style="box-shadow: 3px 3px #888; outline: 2px solid #c3)html"
          u8R"html(5">x</textarea>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "text fields in blocks",
      utf8_string(style)
        + u8R"html(<input value="Block" style="display: block"><textarea rows=2 cols=10 style="fl)html"
          u8R"html(oat: right">Float</textarea><div style="display: flex; gap: 4px"><input value=)html"
          u8R"html("item" size=6><input type=search value="item" size=6></div><input type=number )html"
          u8R"html(value=3 style="display: block; height: 12px; width: 90px; border: 1px solid"><)html"
          u8R"html(div dir=rtl><input type=search value="right"></div><input style="position: rel)html"
          u8R"html(ative; left: 9px" placeholder="Moved"><input value="dark" style="color-scheme:)html"
          u8R"html( dark; display: block">)html");
    // A low field's text shows over its borders as far as the container of its text and buttons reaches.
    CheckFragmentPaintingMatchesRenderTree(
      "low text fields",
      utf8_string(style)
        + u8R"html(<style>input { display: block; box-sizing: content-box; margin: 8px 0; padding)html"
          u8R"html(: 0; height: 8px; border: 7px solid #9cf; font-size: 16px }</style><input type)html"
          u8R"html(=number value="1234567890"><input type=search value="gj|gj|()"><input value="g)html"
          u8R"html(j|gj|()"><input type=search value="gj|()" style="border-radius: 8px">)html");
    // The theme draws their focus rings.
    CheckFragmentPaintingMatchesRenderTree(
      "focused text fields",
      utf8_string(style)
        + u8R"html(<input id=focused value="Focused" style="caret-color: transparent"><br><br><in)html"
          u8R"html(put value="Ringed" style="outline: auto"><br><br><textarea rows=2 cols=9 style)html"
          u8R"html(="outline: auto">Area</textarea> <input type=search value="x" size=6 style="ou)html"
          u8R"html(tline: auto; appearance: none">)html",
      {},
      [](web::Document &document)
      {
        Downcast<web::HTMLElement>(static_cast<web::Element &>(*document.GetElementById(u8"focused")))
          .Focus();
        // Focusing it selects its text, which the render tree shows once rendering is updated.
        document.Selection().UpdateAppearance();
      });
  }

  TEST_CASE("FragmentPainting: a text field clips its decorations by its own overflow",
            "[FragmentPainting][html-text-fields]")
  {
    // The render tree clips it to its control clip instead, which reaches over its borders as far as the
    // container of its text and spin button does (KNOWN-ISSUES.md).
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } input { display: block; width: 80px; height: 10px; )html"
      u8R"html(margin: 0; padding: 0; border: 4px solid #00f; overflow: hidden }</style><input type=number value=7>)html");
    (void)renderTree;
    auto bordersAreWhole = true;
    for (uint32 x = 0u; x < 88u; ++x)
    {
      for (auto y : {1u, 2u, 15u, 16u})
      {
        bordersAreWhole &= painted.Pixels[y * painted.Width + x] == Array<uint8, 4> {0, 0, 255, 255};
      }
    }
    CHECK(bordersAreWhole);
  }

  TEST_CASE("FragmentPainting: ruby matches the render tree's", "[FragmentPainting][css-ruby-1]")
  {
    constexpr auto style =
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/22px "Liberation Sans" } )html"
      u8R"html(div { margin-bottom: 10px } rt { color: #c35 }</style>)html";
    CheckFragmentPaintingMatchesRenderTree(
      "ruby",
      utf8_string(style)
        + u8R"html(<div>Before <ruby>base<rt>annotation</rt></ruby> after <ruby>wide base text<rt>ann</rt></ruby> and )html"
          u8R"html(<ruby><rb>one</rb><rb>two</rb><rt>1</rt><rt>2</rt></ruby> end.</div>)html"
          u8R"html(<div><ruby style="background: #dde4ff; border: 1px solid #238">styled<rt style="background: #fc8; )html"
          u8R"html(padding: 0 3px">over</rt></ruby> <ruby style="ruby-position: under; text-decoration: underline">)html"
          u8R"html(under<rt style="background: #9c6">below</rt></ruby> <ruby style="ruby-align: start">aligned<rt>start</rt>)html"
          u8R"html(</ruby> <ruby style="ruby-position: inter-character">ab<rt>cd</rt></ruby></div>)html"
          u8R"html(<div style="width: 140px; background: #eee">Text that <ruby>wraps<rt>w</rt> over<rt>o</rt> )html"
          u8R"html(lines<rt>l</rt></ruby> in a narrow box with <ruby>more<rt>m</rt></ruby> words.</div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "ruby blocks and bidi",
      utf8_string(style)
        + u8R"html(<div>Block <ruby style="float: right; background: #eef">ruby<rt>floated</rt></ruby> and )html"
          u8R"html(<span dir=rtl>abc <ruby>x!?<rt>a</rt></ruby> def</span></div>)html"
          u8R"html(<div dir=rtl>abc <ruby>!?x<rt>b</rt></ruby> def <ruby>12 ab<rt>c</rt></ruby></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "ruby vertical",
      utf8_string(style)
        + u8R"html(<div style="writing-mode: vertical-rl; height: 160px; float: left; margin-right: 10px">Text <ruby )html"
          u8R"html(style="background: #dde4ff">base<rt style="background: #fc8">over</rt></ruby> and <ruby )html"
          u8R"html(style="ruby-position: under">more<rt>under</rt></ruby></div>)html"
          u8R"html(<div style="writing-mode: vertical-lr; height: 160px; float: left">Text <ruby )html"
          u8R"html(style="background: #dde4ff">base<rt style="background: #fc8">over</rt></ruby> and <span )html"
          u8R"html(style="background: #9c6">a span</span></div>)html");
    // Text between layout units, along and across vertical lines, both ways.
    CheckFragmentPaintingMatchesRenderTree(
      "ruby vertical fractions",
      utf8_string(style)
        + u8R"html(<div style="writing-mode: vertical-rl; height: 160px; float: left; line-height: 21.3px" dir=rtl>)html"
          u8R"html(Text <ruby style="background: #dde4ff">base<rt style="background: #fc8">over</rt></ruby> and )html"
          u8R"html(<ruby style="ruby-position: under">more<rt>under</rt></ruby></div>)html"
          u8R"html(<div style="writing-mode: vertical-lr; height: 160px; float: left; line-height: 21.3px">Text )html"
          u8R"html(<ruby>base<rt>over</rt></ruby> and <ruby style="ruby-position: under">more<rt>under</rt></ruby>)html"
          u8R"html(</div><div style="writing-mode: sideways-lr; height: 160px; float: left; line-height: 21.3px">)html"
          u8R"html(Text <ruby style="background: #dde4ff">base<rt>over</rt></ruby> and <ruby>more<rt>under</rt></ruby>)html"
          u8R"html(</div>)html");
  }

  TEST_CASE("FragmentPainting: multi-column containers match the render tree's",
            "[FragmentPainting][css-multicol-1]")
  {
    // Blocks and text; layers, clipped overflow and spanners, painted outside the columns; blocks and
    // spanners inside inline boxes; floats and absolutely positioned boxes in the flow; and other
    // writing modes and directions, scrolling and shrinking to fit.
    constexpr utf8_stringview style =
      u8R"html(<!DOCTYPE html><style>body { font: 12px/16px "Liberation Sans"; orphans: 1;)html"
      u8R"html( widows: 1 } .m { width: 200px; padding: 4px; float: left; border: 2px solid #238;)html"
      u8R"html( background: #dde4ff; columns: 3; column-gap: 12px;)html"
      u8R"html( column-rule: 4px solid #c35 } .two { columns: 2;)html"
      u8R"html( column-rule: 6px dashed #284 } .b { height: 20px;)html"
      u8R"html( background: #3a6 } .alt { background: #e83 } .t { height: 70px;)html"
      u8R"html( background: #64a } .avoid { break-inside: avoid; height: 30px;)html"
      u8R"html( background: #29b } .break { break-before: column } .clip { overflow: hidden;)html"
      u8R"html( height: 50px } .fixed { height: 60px; column-fill: auto }</style>)html";
    constexpr utf8_stringview scenes[] = {
      u8R"html(<div class=m><div class=b></div><div class="b alt"></div><div class=t></div>)html"
      u8R"html(<div class=b></div><div class="b alt"></div></div>)html",
      u8R"html(<div class="m two"><div class=b></div><div class=avoid></div>)html"
      u8R"html(<div class="b alt break"></div></div>)html",
      u8R"html(<div class="m clip"><div class=t></div><div class="t alt"></div><div class=t></div>)html"
      u8R"html(<div class="t alt"></div></div>)html",
      u8R"html(<div class="m fixed"><div class=t></div><div class="b alt"></div><div class=t></div>)html"
      u8R"html(</div>)html",
      u8R"html(<div class=m><p style="margin: 0">Text across the columns, as many lines as it takes )html"
      u8R"html(to fill them with words, <b>bold</b> and <u>underlined</u>.</p></div>)html",
      u8R"html(<div class="m two" style="column-rule-style: double;)html"
      u8R"html( column-rule-width: 7px">Text right in the container, <span style="background: #fc8;)html"
      u8R"html( outline: 1px solid">over lines</span> that break across columns.</div>)html",
      u8R"html(<div class="m two"><div style="position: relative; left: 4px; top: 4px; height: 20px;)html"
      u8R"html( background: #d26"></div><div class=b></div><div class="b alt"></div>)html"
      u8R"html(<div style="transform: rotate(10deg); height: 20px; background: #36c"></div></div>)html",
      u8R"html(<div class=m><div class=b></div><div style="position: relative; height: 62px;)html"
      u8R"html( background: #d26; opacity: 0.7; z-index: 1"></div><div class=b></div></div>)html",
      u8R"html(<div class=m>Text right in the columns, over lines and lines of them, long enough to )html"
      u8R"html(reach the last column with <span style="background: #fc8">an inline box</span> )html"
      u8R"html(at its end.</div>)html",
      u8R"html(<div class=m><div class=b></div><div style="height: 50px; max-height: 50px;)html"
      u8R"html( overflow: hidden; background: #9c6"><div class=t></div></div><div class=b></div>)html"
      u8R"html(</div>)html",
      u8R"html(<div class=m><div class=b></div><div class="b alt" style="height: 22px"></div>)html"
      u8R"html(<h3 style="column-span: all; margin: 4px 0; background: #fd6;)html"
      u8R"html( outline: 2px solid #a40">Spanning</h3><div class=t></div><div class=b></div></div>)html",
      u8R"html(<div class="m two"><div class=b></div><div style="column-span: all; height: 16px;)html"
      u8R"html( position: relative; left: 6px; background: #d26; opacity: 0.8"></div>)html"
      u8R"html(<div class="b alt"></div><div class=b></div><div style="column-span: all;)html"
      u8R"html( height: 14px; overflow: hidden; background: #9c6"><div class=t></div></div>)html"
      u8R"html(<div class=b></div></div>)html",
      u8R"html(<div class=m><span style="background: #fc8">Text <div class=b style="height: 22px">)html"
      u8R"html(</div>more <div style="column-span: all; height: 12px; background: #d26">)html"
      u8R"html(</div>after</span></div>)html",
      u8R"html(<div class="m two"><span style="outline: 1px solid #a40">x<div class=t></div>)html"
      u8R"html(<div class="t alt"></div>y</span></div>)html",
      u8R"html(<div class=m style="position: relative"><div class=b></div>)html"
      u8R"html(<div style="float: left; width: 30px; height: 40px; background: #36c"></div>)html"
      u8R"html(<div class="b alt"></div><div style="position: absolute; top: 10px; left: 30px;)html"
      u8R"html( width: 20px; height: 20px; background: #d26"></div><div class=b></div>)html"
      u8R"html(<p style="margin: 0">Text beside the float, a few lines.</p></div>)html",
      u8R"html(<div class=m style="writing-mode: vertical-rl; width: auto; height: 150px">)html"
      u8R"html(<div class=b style="width: 21px; height: auto"></div>)html"
      u8R"html(<div class="b alt" style="width: 30px; height: auto"></div>)html"
      u8R"html(<div style="column-span: all; width: 10px; background: #36c"></div>)html"
      u8R"html(<div class=b style="width: 44px; height: auto"></div>Text after it in the )html"
      u8R"html(columns.</div>)html",
      u8R"html(<div class="m two" style="writing-mode: vertical-lr; width: auto; height: 120px">)html"
      u8R"html(<div class=b style="width: 30px; height: auto"></div>)html"
      u8R"html(<div class="b alt" style="width: 30px; height: auto"></div>)html"
      u8R"html(<div class=b style="width: 20px; height: auto"></div></div>)html",
      u8R"html(<div class=m style="direction: rtl"><div class=b></div>)html"
      u8R"html(<div class="b alt" style="width: 40px"></div><div class=t style="height: 72px"></div>)html"
      u8R"html(<div class=b></div></div>)html",
      u8R"html(<div class=m style="height: 40px; overflow: auto; column-fill: auto"><div class=t>)html"
      u8R"html(</div><div class="t alt"></div><div class=t></div><div class="t alt"></div>)html"
      u8R"html(<div class=t></div></div>)html",
      u8R"html(<div class=m style="width: auto; float: left; columns: 2">)html"
      u8R"html(<p style="margin: 0">Some words</p><div class="b alt" style="width: 50px"></div></div>)html"};
    for (size_t index = 0; index < std::size(scenes); ++index)
    {
      CheckFragmentPaintingMatchesRenderTree("multicol " + std::to_string(index + 1),
                                             utf8_string(style) + utf8_string(scenes[index]));
    }
  }

  TEST_CASE("FragmentPainting: formulas match the render tree's", "[FragmentPainting][MathML]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "math operators",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(math { font-size: 24px }</style><math><mo style="color: red">(</mo><mfrac><mi>)html"
      u8R"html(x</mi><mfrac><mi>x</mi><mi>y</mi></mfrac></mfrac><mo>)</mo><mo>−</mo><mo minsi)html"
      u8R"html(ze="90px">{</mo><mi>a</mi><mo>&#x2062;</mo><mover><mi>xyzxyz</mi><mo>⏞</mo></m)html"
      u8R"html(over></math>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "math large operators",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(math { font-size: 24px }</style><math display=block><munderover><mo style="bac)html"
      u8R"html(kground: gold">∑</mo><mi>i</mi><mn>10</mn></munderover><msubsup><mo>∫</mo><mn>)html"
      u8R"html(0</mn><mn>1</mn></msubsup><mi>x</mi></math>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "math fractions and roots",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(math { font-size: 24px }</style><math style="background: #eee"><mfrac style="c)html"
      u8R"html(olor: red; padding: 3px; border: 1px solid blue"><mi>x</mi><mn>12</mn></mfrac>)html"
      u8R"html(<mfrac linethickness="4px"><mi>x</mi><mn>12</mn></mfrac><mfrac linethickness=0)html"
      u8R"html(><mi>x</mi><mn>12</mn></mfrac><msqrt><mi>x</mi></msqrt><mroot style="color: gr)html"
      u8R"html(een"><mfrac><mi>x</mi><mi>y</mi></mfrac><mn>3</mn></mroot></math><br><math dir)html"
      u8R"html(=rtl><mroot><mi>x</mi><mn>3</mn></mroot></math>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "math visibility",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(math { font-size: 24px }</style><math><msqrt style="visibility: hidden"><mi st)html"
      u8R"html(yle="visibility: visible">x</mi></msqrt><mphantom><mfrac><mi>x</mi><mi>y</mi><)html"
      u8R"html(/mfrac></mphantom><mo style="visibility: hidden">−</mo><menclose notation="box)html"
      u8R"html(" style="visibility: hidden"><mi style="visibility: visible">x</mi></menclose>)html"
      u8R"html(<mi>z</mi></math><div style="opacity: .5"><math><msqrt style="position: relati)html"
      u8R"html(ve; padding: 0 3px 3px"><mi>x</mi></msqrt><mo style="position: relative">−</mo)html"
      u8R"html(></math></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "math fractions with widths",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(math { font-size: 24px }</style><math><mfrac style="width: 100px"><mi>x</mi><m)html"
      u8R"html(n>12</mn></mfrac><mi>y</mi></math>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "math enclosures",
      u8R"html(<!DOCTYPE html><style>body { margin: 8px; font: 16px/20px "Liberation Sans" } )html"
      u8R"html(math { font-size: 24px }</style><math><menclose notation="box"><mi>x</mi></men)html"
      u8R"html(close><menclose notation="roundedbox"><mi>x</mi></menclose><menclose notation=)html"
      u8R"html("circle"><mi>x</mi></menclose><menclose><mi>x</mi></menclose></math><br><math>)html"
      u8R"html(<menclose notation="updiagonalstrike downdiagonalstrike" style="color: red"><m)html"
      u8R"html(i>x</mi></menclose><menclose notation="horizontalstrike verticalstrike"><mi>x<)html"
      u8R"html(/mi></menclose><menclose notation="left bottom" style="padding: 4px"><mi>x</mi)html"
      u8R"html(></menclose></math>)html");
  }

  TEST_CASE("FragmentPainting: SVG shapes match the render tree's", "[FragmentPainting][SVG]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "svg shapes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100><rect x=10 y=10 wid)html"
      u8R"html(th=50 height=30 fill=red /><circle cx=100 cy=40 r=25 fill=blue stroke=lime str)html"
      u8R"html(oke-width=5 /><path d="M130 10L180 60L140 90z" fill=orange stroke=black stroke)html"
      u8R"html(-width=3 /></svg><br><svg width=200 height=100 fill=none stroke=teal stroke-wi)html"
      u8R"html(dth=8><line x1=10 y1=10 x2=80 y2=80 stroke-linecap=round /><polyline points="1)html"
      u8R"html(00,10 130,80 160,10" stroke-linejoin=round /><polygon points="170,10 190,80 17)html"
      u8R"html(5,80" stroke-linejoin=bevel /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg strokes and opacity",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 stroke=purple strok)html"
      u8R"html(e-width=6><rect x=10 y=10 width=60 height=40 fill=gold stroke-dasharray="10 5")html"
      u8R"html( /><circle cx=120 cy=40 r=30 fill=pink stroke-dasharray="3 6" stroke-dashoffse)html"
      u8R"html(t=4 stroke-linecap=round /></svg><br><svg width=200 height=100 fill="rgb(255 0)html"
      u8R"html( 0 / 50%)" stroke="rgb(0 0 255 / 50%)" stroke-width=10><rect x=10 y=10 width=6)html"
      u8R"html(0 height=40 fill-opacity=.5 stroke-opacity=.5 /><rect x=100 y=10 width=60 heig)html"
      u8R"html(ht=40 opacity=.5 /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg groups",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100><g opacity=.5><rect)html"
      u8R"html( x=10 y=10 width=60 height=40 fill=red /><rect x=40 y=30 width=60 height=40 fi)html"
      u8R"html(ll=blue /></g><g transform="translate(100 0) rotate(20)" opacity=.3><rect x=10)html"
      u8R"html( y=10 width=60 height=40 fill=red stroke=black stroke-width=6 /></g></svg><br>)html"
      u8R"html(<svg width=200 height=100 style="background:yellow"><rect x=10 y=10 width=60 h)html"
      u8R"html(eight=40 fill=red style="mix-blend-mode:multiply" /><rect x=40 y=30 width=60 h)html"
      u8R"html(eight=40 fill=cyan style="mix-blend-mode:multiply" /><g style="isolation:isola)html"
      u8R"html(te"><rect x=120 y=30 width=60 height=40 fill=cyan style="mix-blend-mode:multip)html"
      u8R"html(ly" /></g></svg>)html",
      {}, {}, FadedGroupEdges);
    CheckFragmentPaintingMatchesRenderTree(
      "svg fill rules and edges",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100><path fill-rule=eve)html"
      u8R"html(nodd d="M10 10h80v80h-80z M30 30h40v40h-40z" /><path fill-rule=nonzero d="M110)html"
      u8R"html( 10h80v80h-80z M130 30h40v40h-40z" /></svg><br><svg width=200 height=100 shape)html"
      u8R"html(-rendering=crispEdges><circle cx=50 cy=50 r=40 fill=red /><line x1=100.5 y1=10)html"
      u8R"html(.3 x2=190 y2=90 stroke=black /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg paint order and view boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 stroke-width=10 str)html"
      u8R"html(oke=blue fill=red><rect x=10 y=10 width=40 height=40 paint-order=stroke /><rec)html"
      u8R"html(t x=70 y=10 width=40 height=40 paint-order="stroke fill" /><rect x=130 y=10 wi)html"
      u8R"html(dth=40 height=40 paint-order=markers /></svg><br><svg width=200 height=100 vie)html"
      u8R"html(wBox="0 0 100 100"><rect width=100 height=100 fill=red /><circle cx=50 cy=50 r)html"
      u8R"html(=50 fill=blue /></svg><svg width=80 height=100 viewBox="0 0 100 100" preserveA)html"
      u8R"html(spectRatio=none><circle cx=50 cy=50 r=50 fill=blue /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg boxes and rounded corners",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=80 height=60 style="border:3px sol)html"
      u8R"html(id;padding:5px 10px;background:#eee"><rect x=-20 y=-20 width=200 height=200 fi)html"
      u8R"html(ll=orange opacity=.6 /></svg><svg width=60 height=60 style="overflow:visible;b)html"
      u8R"html(order:3px solid;padding:5px 10px"><circle cx=60 cy=60 r=40 fill=green opacity=)html"
      u8R"html(.6 /></svg><br><svg width=100 height=80 style="border-radius:20px"><rect width)html"
      u8R"html(=100 height=80 fill=red /></svg><svg width=80 height=60 style="border-radius:2)html"
      u8R"html(0px;border:5px solid blue;padding:5px"><rect width=100 height=80 fill=red /></)html"
      u8R"html(svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg zoom and viewports",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><div style="zoom:2"><svg width=100 height=60>)html"
      u8R"html(<rect x=5.5 y=5 width=30 height=20 fill=red stroke=blue stroke-width=2 /><circ)html"
      u8R"html(le cx=70 cy=30 r=20 /></svg></div><br><svg width=200 height=100><svg x=10 y=10)html"
      u8R"html( width=50 height=50><circle r=40 fill=red /></svg><svg x=80 y=10 width=50 heig)html"
      u8R"html(ht=50 overflow=visible><circle r=40 fill=blue opacity=.5 /></svg><svg x=140 y=)html"
      u8R"html(10 width=50 height=50 viewBox="0 0 10 10"><rect width=5 height=20 fill=green /)html"
      u8R"html(></svg></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg uses and symbols",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100><defs><rect id=r wi)html"
      u8R"html(dth=30 height=30 stroke=black /></defs><use href=#r x=10 y=10 fill=red /><use )html"
      u8R"html(href=#r x=60 y=10 fill=blue opacity=.5 /><use href=#r x=100 y=10 fill=green tr)html"
      u8R"html(ansform="rotate(10)" /></svg><br><svg width=200 height=100><symbol id=s viewBo)html"
      u8R"html(x="0 0 10 10"><circle cx=5 cy=5 r=7 /></symbol><use href=#s width=50 height=50)html"
      u8R"html( fill=red /><use href=#s x=60 width=50 height=50 fill=blue style="overflow:vis)html"
      u8R"html(ible" /></svg>)html",
      {}, {}, FadedGroupEdges);
    CheckFragmentPaintingMatchesRenderTree(
      "svg colours and visibility",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 color=teal><g fill=)html"
      u8R"html(currentColor><rect width=30 height=30 /></g><rect x=40 width=30 height=30 fill)html"
      u8R"html(=none stroke=currentColor /><rect x=80 width=30 height=30 fill="url(#missing) )html"
      u8R"html(red" /><rect x=120 width=30 height=30 fill="url(#missing)" stroke=blue /><rect)html"
      u8R"html( x=160 width=30 height=30 fill="url(#missing) none" stroke=blue /></svg><br><s)html"
      u8R"html(vg width=200 height=100><g visibility=hidden><rect width=30 height=30 /><rect )html"
      u8R"html(x=40 width=30 height=30 visibility=visible /></g><rect x=80 width=30 height=30)html"
      u8R"html( display=none /><g display=none><rect x=120 width=30 height=30 /></g></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg hidden roots and dots",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 style="visibility:h)html"
      u8R"html(idden"><rect width=30 height=30 /><rect x=40 width=30 height=30 /></svg>)html"
      u8R"html(<svg width=50 height=50 style="visibility:hidden;border:4px solid)html"
      u8R"html("><rect width=30 height=30 /></svg><br><svg width=200 height=100 stroke=red st)html"
      u8R"html(roke-width=20><path d="M20 20h0" stroke-linecap=round /><path d="M60 20h0" str)html"
      u8R"html(oke-linecap=square /><path d="M100 20h0" /><path d="M20 60z M60 60h0 M100 60h3)html"
      u8R"html(0" stroke-linecap=round opacity=.5 /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg non-scaling strokes and outlines",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100><rect x=5 y=5 width)html"
      u8R"html(=20 height=20 transform="scale(3 1)" stroke=red stroke-width=6 vector-effect=n)html"
      u8R"html(on-scaling-stroke /><circle cx=30 cy=20 r=10 transform="translate(60 20) scale)html"
      u8R"html((2)" stroke=blue stroke-width=6 stroke-dasharray=4 fill=none vector-effect=non)html"
      u8R"html(-scaling-stroke /></svg><br><svg width=200 height=100><rect x=20 y=20 width=40)html"
      u8R"html( height=40 fill=red style="outline:4px solid blue" /><g style="outline:4px das)html"
      u8R"html(hed green;outline-offset:3px"><circle cx=100 cy=40 r=20 stroke=black stroke-wi)html"
      u8R"html(dth=6 /><rect x=130 y=60 width=20 height=20 /></g></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg outlines in transforms",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100><rect x=20 y=20 wid)html"
      u8R"html(th=40 height=40 fill=red style="outline:auto" /><g transform="rotate(10)"><rec)html"
      u8R"html(t x=100 y=20 width=40 height=40 fill=red style="outline:4px solid blue" transf)html"
      u8R"html(orm="rotate(10)" /></g></svg><br><svg width=200 height=100><style>rect { trans)html"
      u8R"html(form-box: fill-box; transform-origin: center; rotate: 30deg }</style><rect x=2)html"
      u8R"html(0 y=20 width=40 height=40 fill=red /><rect x=80 y=20 width=60 height=20 fill=b)html"
      u8R"html(lue style="scale:1.5" /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg root effects",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 style="opacity:.5">)html"
      u8R"html(<rect x=10 y=10 width=60 height=40 fill=red /><rect x=40 y=30 width=60 height=)html"
      u8R"html(40 fill=blue /></svg><svg width=60 height=60 style="mix-blend-mode:multiply;ma)html"
      u8R"html(rgin-left:-40px"><rect width=60 height=60 fill=yellow /></svg><br><svg width=2)html"
      u8R"html(00 height=100 style="transform:rotate(10deg) scale(.8)"><rect x=10 y=10 width=)html"
      u8R"html(60 height=40 fill=red /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg root outlines and lines",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 style="outline:3px )html"
      u8R"html(solid red"><rect x=10 y=10 width=60 height=40 /></svg><svg width=20 height=20 )html"
      u8R"html(style="box-shadow:3px 3px 5px"><rect x=5 y=5 width=10 height=10 /></svg><br><p)html"
      u8R"html( style="margin:0">a<svg width=20 height=20><rect width=20 height=20 fill=red /)html"
      u8R"html(></svg>b<span style="position:relative;top:5px"><svg width=20 height=20><rect )html"
      u8R"html(width=20 height=20 fill=blue /></svg></span>c<svg width=20 height=20 style="po)html"
      u8R"html(sition:absolute"><rect width=20 height=20 fill=green /></svg></p>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg fractional and empty boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=100.5 height=80.3 style="margin-le)html"
      u8R"html(ft:0.4px"><rect width=100% height=100% fill=red /></svg><svg width=33.3 height)html"
      u8R"html(=20.7 style="padding:0.3px"><rect width=100% height=100% fill=blue /></svg><br)html"
      u8R"html(><svg width=200 height=100 viewBox="0 0 0 10"><rect width=100 height=100 /></s)html"
      u8R"html(vg><svg width=100 height=0 style="overflow:visible"><rect width=100 height=100)html"
      u8R"html( fill=red /></svg><br><svg width=0 height=50 style="overflow:visible"><rect wi)html"
      u8R"html(dth=100 height=100 fill=red /></svg><svg width=50 height=0 style="border:5px s)html"
      u8R"html(olid"><rect width=100 height=100 fill=red /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg overflowing layers and curves",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 style="overflow:vis)html"
      u8R"html(ible;opacity:.5"><rect x=150 y=50 width=90 height=90 fill=orange /><rect x=120)html"
      u8R"html( y=20 width=90 height=90 fill=blue /></svg><br><svg width=200 height=100><path)html"
      u8R"html( d="M10 80 C 40 10, 65 10, 95 80 S 150 150, 180 80" stroke=black fill=transpar)html"
      u8R"html(ent stroke-width=5 /><path d="M10 10 A 30 50 -45 0 1 162.55 62.45" stroke=red )html"
      u8R"html(fill=none /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg joins and rounded rectangles",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=200 height=100 stroke=black stroke)html"
      u8R"html(-width=10 fill=none><path d="M10 90L50 10L60 90" stroke-miterlimit=2 /><path d)html"
      u8R"html(="M110 90L150 10L160 90" stroke-miterlimit=20 /></svg><br><svg width=200 heigh)html"
      u8R"html(t=100><g transform="skewX(30) scale(1 .5)"><rect x=10 y=10 width=50 height=50 )html"
      u8R"html(fill=red stroke=blue stroke-width=8 /></g></svg><br><svg width=100 height=50><)html"
      u8R"html(rect width=50 height=50 rx=10 fill=red /><rect x=52 width=48 height=50 rx=30 r)html"
      u8R"html(y=10 stroke=blue stroke-width=4 /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg containment and filters",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=100 height=60 style="overflow:visi)html"
      u8R"html(ble;contain:paint"><rect x=-20 y=-20 width=200 height=200 fill=orange opacity=)html"
      u8R"html(.6 /></svg><svg width=50 height=0 style="overflow:visible;border:5px solid"><r)html"
      u8R"html(ect width=60 height=60 fill=red /></svg><br><svg width=100 height=60 style="fi)html"
      u8R"html(lter:grayscale(1)"><rect x=-20 y=-20 width=200 height=200 fill=orange /></svg>)html"
      u8R"html(<br><svg width=100 height=60 style="filter:drop-shadow(5px 5px 2px blue)"><cir)html"
      u8R"html(cle cx=50 cy=30 r=20 fill=orange /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg overflowing filters",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=100 height=60 style="overflow:visi)html"
      u8R"html(ble;margin:20px;filter:grayscale(1)"><rect x=-10 y=-10 width=180 height=100 fi)html"
      u8R"html(ll=orange /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg overflowing filtered boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><div style="filter:grayscale(1)"><svg width=1)html"
      u8R"html(00 height=60 style="overflow:visible;margin:20px"><rect x=-10 y=-10 width=180 )html"
      u8R"html(height=100 fill=orange /></svg></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg positioned boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=60 height=40 style="position:absol)html"
      u8R"html(ute;left:20px;top:30px"><circle cx=30 cy=20 r=18 fill=orange /></svg><svg widt)html"
      u8R"html(h=60 height=40 style="float:right"><circle cx=30 cy=20 r=18 fill=blue /></svg>)html"
      u8R"html(<div style="display:flex"><svg width=60 height=40><circle cx=30 cy=20 r=18 fil)html"
      u8R"html(l=green /></svg></div>)html");
  }

  TEST_CASE("FragmentPainting: replaced boxes clip their content to their rounded corners",
            "[FragmentPainting]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "rounded images",
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><img style="border-radius:20px" width=80 heig)html"
      u8R"html(ht=60 src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncA)html"
      u8R"html(AAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==">)html"
      u8R"html(<img style="border-radius:20px;border:5px solid blue;padding:5px;object-fit:co)html"
      u8R"html(ntain" width=80 height=60 src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAA)html"
      u8R"html(AgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswA)html"
      u8R"html(AAAABJRU5ErkJggg==">)html");
  }

  TEST_CASE("FragmentPainting: an svg clips each axis by its own overflow", "[FragmentPainting][SVG]")
  {
    // The render tree clips both when it clips one (KNOWN-ISSUES.md).
    auto image = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 0; font: 16px/20px "Liberation Sans" } sv)html"
      u8R"html(g { vertical-align: top }</style><svg width=100 height=100 style="overflow-x:c)html"
      u8R"html(lip;overflow-y:visible"><rect width=200 height=200 fill=red /></svg>)html");
    CHECK(image.first.Pixels[50u * image.first.Width + 50u] == Array<uint8, 4> {255, 0, 0, 255});
    CHECK(image.first.Pixels[150u * image.first.Width + 50u] == Array<uint8, 4> {255, 0, 0, 255});
    CHECK(image.first.Pixels[50u * image.first.Width + 150u] == Array<uint8, 4> {255, 255, 255, 255});
  }

  TEST_CASE("FragmentPainting: SVG gradients, patterns and markers match the render tree's",
            "[FragmentPainting][SVG]")
  {
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradients in bounding boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=a><stop offset=0 stop-color=red /><)html"
      u8R"html(stop offset=1 stop-color=blue /></linearGradient><rect x=10 y=10 width=120 hei)html"
      u8R"html(ght=60 fill=url(#a) /><circle cx=200 cy=50 r=40 fill=url(#a) /><path d="M10 10)html"
      u8R"html(0h100v60z" fill=url(#a) /><rect x=140 y=110 width=120 height=60 fill=none stro)html"
      u8R"html(ke=url(#a) stroke-width=12 /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradients in user space",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=a gradientUnits=userSpaceOnUse x1=2)html"
      u8R"html(0 y1=20 x2=50% y2=50%><stop offset=.2 stop-color=lime /><stop offset=.8 stop-c)html"
      u8R"html(olor=navy /></linearGradient><rect x=10 y=10 width=120 height=60 fill=url(#a) )html"
      u8R"html(/><rect x=150 y=10 width=120 height=60 fill=url(#a) /><rect x=10 y=100 width=2)html"
      u8R"html(60 height=80 fill=url(#a) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradient spreads",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=a x1=.3 x2=.6 spreadMethod=reflect>)html"
      u8R"html(<stop offset=0 stop-color=red /><stop offset=1 stop-color=blue /></linearGradi)html"
      u8R"html(ent><linearGradient id=b x1=.3 x2=.6 spreadMethod=repeat><stop offset=0 stop-c)html"
      u8R"html(olor=red /><stop offset=1 stop-color=blue /></linearGradient><linearGradient i)html"
      u8R"html(d=c x1=.3 x2=.6><stop offset=0 stop-color=red /><stop offset=1 stop-color=blue)html"
      u8R"html( /></linearGradient><rect x=10 y=10 width=280 height=50 fill=url(#a) /><rect x)html"
      u8R"html(=10 y=70 width=280 height=50 fill=url(#b) /><rect x=10 y=130 width=280 height=)html"
      u8R"html(50 fill=url(#c) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg radial gradients",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><radialGradient id=a><stop offset=0 stop-color=white /)html"
      u8R"html(><stop offset=1 stop-color=green /></radialGradient><radialGradient id=b fx=.3)html"
      u8R"html( fy=.3 fr=.1 r=.4><stop offset=0 stop-color=yellow /><stop offset=1 stop-color)html"
      u8R"html(=purple /></radialGradient><rect x=10 y=10 width=130 height=80 fill=url(#a) />)html"
      u8R"html(<circle cx=220 cy=60 r=50 fill=url(#b) /><ellipse cx=100 cy=150 rx=90 ry=40 fi)html"
      u8R"html(ll=url(#b) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg transformed gradients",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><radialGradient id=a gradientUnits=userSpaceOnUse cx=1)html"
      u8R"html(00 cy=80 r=40 spreadMethod=repeat gradientTransform="rotate(20) scale(1.5 1)">)html"
      u8R"html(<stop offset=0 stop-color=white /><stop offset=1 stop-color=green /></radialGr)html"
      u8R"html(adient><rect x=10 y=10 width=280 height=180 fill=url(#a) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradient templates",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=base gradientTransform="rotate(45 .)html"
      u8R"html(5 .5)" spreadMethod=reflect><stop offset=0 stop-color=red stop-opacity=.5 /><s)html"
      u8R"html(top offset=.5 stop-color=yellow /><stop offset=1 stop-color=blue /></linearGra)html"
      u8R"html(dient><linearGradient id=a href=#base x2=.5 /><radialGradient id=b href=#a r=.)html"
      u8R"html(3 /><rect x=10 y=10 width=120 height=80 fill=url(#a) /><rect x=150 y=10 width=)html"
      u8R"html(120 height=80 fill=url(#b) /><rect x=10 y=110 width=120 height=80 fill=url(#ba)html"
      u8R"html(se) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradients on lines, and fallbacks",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=a><stop offset=0 stop-color=red /><)html"
      u8R"html(stop offset=1 stop-color=blue /></linearGradient><line x1=10 y1=20 x2=200 y2=2)html"
      u8R"html(0 stroke=url(#a) stroke-width=10 /><line x1=10 y1=50 x2=200 y2=50 stroke="url()html"
      u8R"html(#a) green" stroke-width=10 /><path d="M10 80L200 100" stroke=url(#a) stroke-wi)html"
      u8R"html(dth=10 /><rect x=10 y=120 width=50 height=50 fill="url(#none) orange" /><rect )html"
      u8R"html(x=80 y=120 width=50 height=50 fill="url(#none) none" /><rect x=150 y=120 width)html"
      u8R"html(=50 height=50 fill=url(#none) stroke=black /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradients with few stops or no length",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=none /><linearGradient id=one><stop)html"
      u8R"html( offset=.5 stop-color=teal /></linearGradient><linearGradient id=flat gradient)html"
      u8R"html(Transform=scale(0)><stop offset=0 stop-color=red /><stop offset=1 stop-color=b)html"
      u8R"html(lue /></linearGradient><linearGradient id=same x1=.5 x2=.5><stop offset=0 stop)html"
      u8R"html(-color=red /><stop offset=1 stop-color=blue /></linearGradient><radialGradient)html"
      u8R"html( id=r0 r=0><stop offset=0 stop-color=red /><stop offset=1 stop-color=blue /></)html"
      u8R"html(radialGradient><rect x=10 y=10 width=50 height=50 fill="url(#none) gold" strok)html"
      u8R"html(e=black /><rect x=70 y=10 width=50 height=50 fill=url(#one) /><rect x=130 y=10)html"
      u8R"html( width=50 height=50 fill="url(#flat) gold" /><rect x=190 y=10 width=50 height=)html"
      u8R"html(50 fill=url(#same) /><rect x=10 y=80 width=50 height=50 fill=url(#r0) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradient opacities and dots",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=a><stop offset=0 stop-color=red /><)html"
      u8R"html(stop offset=1 stop-color=blue /></linearGradient><g opacity=.5><rect x=10 y=10)html"
      u8R"html( width=120 height=60 fill=url(#a) fill-opacity=.5 stroke=url(#a) stroke-width=)html"
      u8R"html(10 stroke-opacity=.7 /></g><path d="M20 100h60v60h-60zM40 120h20v20h-20z" fill)html"
      u8R"html(=url(#a) fill-rule=evenodd /><path d="M150 120h0M200 120h0" stroke=url(#a) str)html"
      u8R"html(oke-width=30 stroke-linecap=round /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradients on non-scaling strokes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200 viewBox="0 0 30 20"><linearGradient id=a><stop offset=)html"
      u8R"html(0 stop-color=red /><stop offset=1 stop-color=blue /></linearGradient><rect x=2)html"
      u8R"html( y=2 width=10 height=6 fill=none stroke=url(#a) stroke-width=8 vector-effect=n)html"
      u8R"html(on-scaling-stroke /><ellipse cx=20 cy=10 rx=6 ry=8 fill=url(#a) stroke=url(#a))html"
      u8R"html( stroke-width=10 vector-effect=non-scaling-stroke transform="rotate(20 20 10)")html"
      u8R"html( /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg patterns",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=a width=20 height=20 patternUnits=userSpac)html"
      u8R"html(eOnUse><rect width=10 height=10 fill=red /><circle cx=15 cy=15 r=5 fill=blue /)html"
      u8R"html(></pattern><rect x=10 y=10 width=120 height=80 fill=url(#a) /><circle cx=220 c)html"
      u8R"html(y=60 r=50 fill=url(#a) /><rect x=20 y=120 width=200 height=60 fill=none stroke)html"
      u8R"html(=url(#a) stroke-width=20 /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg patterns in bounding boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=a width=.25 height=.5><rect width=10 heigh)html"
      u8R"html(t=10 fill=red /><circle cx=15 cy=15 r=5 fill=blue /></pattern><rect x=10 y=10 )html"
      u8R"html(width=120 height=80 fill=url(#a) /><circle cx=220 cy=60 r=50 fill=url(#a) /></)html"
      u8R"html(svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg pattern contents in bounding boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=a width=.25 height=.25 patternContentUnits)html"
      u8R"html(=objectBoundingBox><rect width=.1 height=.1 fill=red /><circle cx=.15 cy=.15 r)html"
      u8R"html(=.05 fill=blue /></pattern><rect x=10 y=10 width=120 height=80 fill=url(#a) />)html"
      u8R"html(<circle cx=220 cy=60 r=50 fill=url(#a) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg pattern view boxes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=a width=30 height=20 patternUnits=userSpac)html"
      u8R"html(eOnUse viewBox="0 0 10 10"><path d="M0 0L10 10M10 0L0 10" stroke=green /></pat)html"
      u8R"html(tern><pattern id=b width=30 height=20 patternUnits=userSpaceOnUse viewBox="0 0)html"
      u8R"html( 10 10" preserveAspectRatio=none><path d="M0 0L10 10M10 0L0 10" stroke=green /)html"
      u8R"html(></pattern><rect x=10 y=10 width=120 height=80 fill=url(#a) /><rect x=150 y=10)html"
      u8R"html( width=120 height=80 fill=url(#b) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg transformed patterns",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=a x=5 y=5 width=20 height=20 patternUnits=)html"
      u8R"html(userSpaceOnUse patternTransform="rotate(30) scale(1.5)"><rect width=10 height=)html"
      u8R"html(10 fill=red /></pattern><rect x=10 y=10 width=280 height=180 fill=url(#a) /></)html"
      u8R"html(svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg pattern templates",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=base width=20 height=20 patternUnits=userS)html"
      u8R"html(paceOnUse><rect width=10 height=10 fill=red /></pattern><pattern id=a href=#ba)html"
      u8R"html(se width=30 /><pattern id=b href=#a patternTransform=skewX(20)><title>t</title)html"
      u8R"html(></pattern><pattern id=c href=#base><circle cx=10 cy=10 r=8 fill=orange /></pa)html"
      u8R"html(ttern><rect x=10 y=10 width=80 height=80 fill=url(#a) /><rect x=100 y=10 width)html"
      u8R"html(=80 height=80 fill=url(#b) /><rect x=190 y=10 width=80 height=80 fill=url(#c) )html"
      u8R"html(/></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg gradients and patterns in patterns",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><linearGradient id=g><stop offset=0 stop-color=red /><)html"
      u8R"html(stop offset=1 stop-color=blue /></linearGradient><pattern id=in width=4 height)html"
      u8R"html(=4 patternUnits=userSpaceOnUse><rect width=2 height=2 fill=black /></pattern><)html"
      u8R"html(pattern id=a width=40 height=40 patternUnits=userSpaceOnUse><rect width=30 hei)html"
      u8R"html(ght=30 fill=url(#g) /><circle cx=15 cy=15 r=10 fill=url(#in) /></pattern><rect)html"
      u8R"html( x=10 y=10 width=280 height=180 fill=url(#a) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg patterns without effect",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=none width=10 height=10 /><pattern id=zero)html"
      u8R"html( width=0 height=10 patternUnits=userSpaceOnUse><rect width=10 height=10 /></pa)html"
      u8R"html(ttern><pattern id=empty width=10 height=10 patternUnits=userSpaceOnUse viewBox)html"
      u8R"html(="0 0 0 10"><rect width=10 height=10 /></pattern><pattern id=flat width=10 hei)html"
      u8R"html(ght=10 patternUnits=userSpaceOnUse patternTransform=scale(0)><rect width=10 he)html"
      u8R"html(ight=10 /></pattern><rect x=10 y=10 width=50 height=50 fill="url(#none) gold" )html"
      u8R"html(/><rect x=70 y=10 width=50 height=50 fill="url(#zero) gold" /><rect x=130 y=10)html"
      u8R"html( width=50 height=50 fill="url(#empty) gold" /><rect x=190 y=10 width=50 height)html"
      u8R"html(=50 fill="url(#flat) gold" /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg pattern units",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=a width=20 height=20 patternUnits=userSpac)html"
      u8R"html(eOnUse viewBox="0 0 20 20" patternContentUnits=objectBoundingBox><rect width=1)html"
      u8R"html(0 height=10 fill=red /></pattern><pattern id=b width=20 height=20 patternUnits)html"
      u8R"html(=userSpaceOnUse patternContentUnits=objectBoundingBox><rect width=.1 height=.1)html"
      u8R"html( fill=red /></pattern><rect x=10 y=10 width=100 height=80 fill=url(#a) /><rect)html"
      u8R"html( x=130 y=10 width=100 height=80 fill=url(#b) /><line x1=10 y1=120 x2=200 y2=12)html"
      u8R"html(0 stroke="url(#b) lime" stroke-width=10 /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg patterns on non-scaling strokes",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200 viewBox="0 0 60 40"><pattern id=a width=5 height=5 pat)html"
      u8R"html(ternUnits=userSpaceOnUse><rect width=3 height=3 fill=red opacity=.5 /></patter)html"
      u8R"html(n><g transform="rotate(10)"><rect x=5 y=5 width=40 height=20 fill=url(#a) stro)html"
      u8R"html(ke=url(#a) stroke-width=20 vector-effect=non-scaling-stroke fill-opacity=.8 />)html"
      u8R"html(</g></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg markers",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=m viewBox="0 0 10 10" refX=5 refY=5 markerW)html"
      u8R"html(idth=6 markerHeight=6 orient=auto><path d="M0 0L10 5L0 10z" fill=red /></marke)html"
      u8R"html(r><path d="M20 20L80 20L80 80L20 80" fill=none stroke=black stroke-width=3 mar)html"
      u8R"html(ker-start=url(#m) marker-mid=url(#m) marker-end=url(#m) /><polyline points="12)html"
      u8R"html(0,20 180,40 150,90" fill=none stroke=black marker-mid=url(#m) marker-end=url(#)html"
      u8R"html(m) /><line x1=200 y1=20 x2=280 y2=80 stroke=blue stroke-width=4 marker-end=url)html"
      u8R"html((#m) /><polygon points="40,110 100,120 60,170" fill=none stroke=black marker-s)html"
      u8R"html(tart=url(#m) marker-mid=url(#m) marker-end=url(#m) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg marker directions",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=m refX=5 refY=5 markerWidth=10 markerHeight)html"
      u8R"html(=10 orient=auto-start-reverse markerUnits=userSpaceOnUse><path d="M0 0L10 5L0 )html"
      u8R"html(10z" fill=green /></marker><marker id=n markerWidth=10 markerHeight=10 orient=)html"
      u8R"html(45 markerUnits=userSpaceOnUse><rect width=20 height=6 fill=blue /></marker><ma)html"
      u8R"html(rker id=o style="overflow:visible" markerWidth=10 markerHeight=10 orient=1rad>)html"
      u8R"html(<rect width=20 height=6 fill=orange opacity=.5 /></marker><path d="M20 20h80v6)html"
      u8R"html(0" fill=none stroke=black stroke-width=5 style="marker:url(#m)" /><path d="M15)html"
      u8R"html(0 20h80v60" fill=none stroke=black style="marker:url(#n)" /><path d="M20 120h8)html"
      u8R"html(0v60" fill=none stroke=black style="marker:url(#o)" /></svg>)html",
      {}, {}, FadedGroupEdges);
    CheckFragmentPaintingMatchesRenderTree(
      "svg marker reference points",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=m viewBox="0 0 20 10" refX=center refY=bott)html"
      u8R"html(om markerWidth=30 markerHeight=10 markerUnits=userSpaceOnUse preserveAspectRat)html"
      u8R"html(io="xMinYMid slice"><rect width=20 height=10 fill=red /><circle cx=10 cy=5 r=5)html"
      u8R"html( fill=blue /></marker><marker id=p refX=50% refY=100% markerWidth=20 markerHei)html"
      u8R"html(ght=10 markerUnits=userSpaceOnUse opacity=.5><rect width=30 height=10 fill=red)html"
      u8R"html( /><circle cx=10 cy=5 r=5 fill=blue /></marker><path d="M50 50h80v60" fill=non)html"
      u8R"html(e stroke=black style="marker:url(#m)" /><path d="M180 50h80v60" fill=none stro)html"
      u8R"html(ke=black style="marker:url(#p)" /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg markers in markers",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=in markerWidth=4 markerHeight=4 refX=2 refY)html"
      u8R"html(=2 markerUnits=userSpaceOnUse><circle cx=2 cy=2 r=2 fill=lime /></marker><mark)html"
      u8R"html(er id=m markerWidth=20 markerHeight=20 refX=10 refY=10 markerUnits=userSpaceOn)html"
      u8R"html(Use><path d="M4 4h12v12" fill=none stroke=red style="marker:url(#in)" /></mark)html"
      u8R"html(er><path d="M50 50h80v60" fill=none stroke=black style="marker:url(#m)" /></sv)html"
      u8R"html(g>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg markers on curves and closed paths",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=m markerWidth=10 markerHeight=10 refX=5 ref)html"
      u8R"html(Y=5><circle cx=5 cy=5 r=4 fill=red /></marker><path d="M20 20h40v40z M100 20h4)html"
      u8R"html(0v40z" fill=none stroke=black style="marker:url(#m)" /><path d="M20 100h40v40M)html"
      u8R"html(100 100c20 20 40 20 60 0q20 40 40 0" fill=none stroke=black style="marker:url()html"
      u8R"html(#m)" /><path d="M240 40h0h20h0v30" fill=none stroke=black stroke-width=2 style)html"
      u8R"html(="marker:url(#m)" /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg marker painting orders",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=m markerWidth=10 markerHeight=10 refX=5 ref)html"
      u8R"html(Y=5><circle cx=5 cy=5 r=4 fill=red /></marker><path d="M20 20h40v40" fill=none)html"
      u8R"html( stroke-width=2 style="marker:url(#m)" /><path d="M100 20h40v40" fill=none str)html"
      u8R"html(oke=black stroke-width=6 paint-order=markers style="marker:url(#m)" /><path d=)html"
      u8R"html("M180 20h40v40" fill=teal stroke=black stroke-width=6 style="paint-order:strok)html"
      u8R"html(e markers;marker:url(#m)" fill-opacity=.5 /><path d="M20 100h40v40" fill=none )html"
      u8R"html(stroke=black visibility=hidden style="marker:url(#m)" /><rect x=100 y=100 widt)html"
      u8R"html(h=40 height=40 style="marker:url(#m)" /><path d="M180 100h40v40" fill=none str)html"
      u8R"html(oke=black opacity=.5 stroke-width=3 style="marker:url(#m)" /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg markers without a viewport or view box",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=z markerWidth=0 markerHeight=10 style=overf)html"
      u8R"html(low:visible><rect width=10 height=10 /></marker><marker id=e viewBox="0 0 0 10)html"
      u8R"html(" style=overflow:visible><rect width=10 height=10 /></marker><path d="M20 20h4)html"
      u8R"html(0v40" fill=none stroke=black style="marker:url(#z)" /><path d="M100 20h40v40" )html"
      u8R"html(fill=none stroke=black style="marker:url(#e)" /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg marker outlines",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><marker id=m markerWidth=10 markerHeight=10 refX=5 ref)html"
      u8R"html(Y=5 style="outline:2px solid blue"><circle cx=5 cy=5 r=4 fill=red /></marker><)html"
      u8R"html(path d="M40 40h80v40" fill=none stroke=black style="outline:1px solid green;ma)html"
      u8R"html(rker:url(#m)" /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg resources in another svg",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=60><rect x=10 y=10 width=100 height=40 fill=url(#later) />)html"
      u8R"html(<path d="M150 30h80" stroke=black marker-end=url(#m) /></svg><br><svg width=30)html"
      u8R"html(0 height=60><linearGradient id=later><stop offset=0 stop-color=red /><stop off)html"
      u8R"html(set=1 stop-color=blue /></linearGradient><marker id=m markerWidth=20 markerHei)html"
      u8R"html(ght=20 refX=10 refY=10><circle cx=10 cy=10 r=8 fill=orange /></marker></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg resources that are not displayed",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><defs style="display:none"><linearGradient id=a style=)html"
      u8R"html("display:none"><stop offset=0 stop-color=red /><stop offset=1 stop-color=blue )html"
      u8R"html(style="display:none" /></linearGradient></defs><g display=none><pattern id=p w)html"
      u8R"html(idth=10 height=10 patternUnits=userSpaceOnUse><rect width=5 height=5 fill=gree)html"
      u8R"html(n /></pattern><marker id=m style="display:none" markerWidth=10 markerHeight=10)html"
      u8R"html(><rect width=8 height=8 fill=orange /></marker></g><rect x=10 y=10 width=100 h)html"
      u8R"html(eight=60 fill=url(#a) /><rect x=130 y=10 width=100 height=60 fill=url(#p) /><p)html"
      u8R"html(ath d="M20 120h80" stroke=black marker-end=url(#m) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg resources in uses",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><symbol id=s viewBox="0 0 50 50"><linearGradient id=a>)html"
      u8R"html(<stop offset=0 stop-color=currentColor /><stop offset=1 stop-color=blue /></li)html"
      u8R"html(nearGradient><rect width=50 height=50 fill=url(#a) /></symbol><g id=g><pattern)html"
      u8R"html( id=p width=10 height=10 patternUnits=userSpaceOnUse><rect width=5 height=5 fi)html"
      u8R"html(ll=green /></pattern><rect width=40 height=40 fill=url(#p) /></g><use href=#s )html"
      u8R"html(x=60 width=50 height=80 style="color:red" /><use href=#g x=150 y=20 /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg resources and currentcolor",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200 style="color:purple"><pattern id=p width=20 height=20 )html"
      u8R"html(patternUnits=userSpaceOnUse><rect width=10 height=10 fill=currentColor /></pat)html"
      u8R"html(tern><linearGradient id=a color=orange><stop offset=0 stop-color=currentColor )html"
      u8R"html(/><stop offset=1 stop-color=currentColor stop-opacity=0 /></linearGradient><re)html"
      u8R"html(ct x=10 y=10 width=100 height=60 fill=url(#p) color=red /><rect x=130 y=10 wid)html"
      u8R"html(th=100 height=60 fill=url(#a) color=red /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg circular resources",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=p width=20 height=20 patternUnits=userSpac)html"
      u8R"html(eOnUse><rect width=20 height=20 fill="url(#p) gold" /><rect width=10 height=10)html"
      u8R"html( fill=red /></pattern><marker id=m markerWidth=20 markerHeight=20 refX=10 refY)html"
      u8R"html(=10><path d="M2 10h14v6" stroke=green fill=none style="marker:url(#m)" /></mar)html"
      u8R"html(ker><rect x=10 y=10 width=100 height=60 fill=url(#p) /><path d="M150 50h80" st)html"
      u8R"html(roke=black marker-end=url(#m) /></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg pattern percentages",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><pattern id=p width=10% height=10% patternUnits=userSp)html"
      u8R"html(aceOnUse><rect width=5% height=5% fill=red /></pattern><rect x=10 y=10 width=2)html"
      u8R"html(80 height=100 fill=url(#p) /><svg x=20 y=120 width=200 height=60 viewBox="0 0 )html"
      u8R"html(100 30"><pattern id=q width=10% height=10% patternUnits=userSpaceOnUse><rect w)html"
      u8R"html(idth=5% height=5% fill=blue /></pattern><rect width=100 height=30 fill=url(#q))html"
      u8R"html( /></svg></svg>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg patterns and gradients in a scaled box",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><d)html"
      u8R"html(iv style="width:200px;height:150px;overflow:hidden;transform:scale(1.5);transf)html"
      u8R"html(orm-origin:0 0"><svg width=200 height=133><pattern id=p width=7 height=7 patte)html"
      u8R"html(rnUnits=userSpaceOnUse><circle cx=3.5 cy=3.5 r=3 fill=red /></pattern><linearG)html"
      u8R"html(radient id=a><stop offset=0 stop-color=red /><stop offset=1 stop-color=blue />)html"
      u8R"html(</linearGradient><rect x=10 y=10 width=80 height=100 fill=url(#p) /><rect x=10)html"
      u8R"html(0 y=10 width=80 height=100 fill=url(#a) /></svg></div>)html");
    CheckFragmentPaintingMatchesRenderTree(
      "svg outlines of groups with outlines in them",
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=200><svg x=20 y=20 width=100 height=80 style="outline:2px )html"
      u8R"html(solid green"><rect x=40 y=40 width=100 height=100 fill=gold style="outline:3px)html"
      u8R"html( solid blue" /></svg><svg x=150 y=20 width=100 height=80 style="outline:2px so)html"
      u8R"html(lid green;overflow:visible"><rect x=40 y=40 width=100 height=100 fill=gold sty)html"
      u8R"html(le="outline:3px solid blue" /></svg></svg>)html");
  }

  TEST_CASE("FragmentPainting: SVG groups' layers show the outlines in them", "[FragmentPainting][SVG]")
  {
    // The render tree clips them (KNOWN-ISSUES.md).
    auto image = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=300 height=100><g opacity=.5><rect x=20 y=20 width=40 height=40 fill=)html"
      u8R"html(gold style="outline:3px solid blue;outline-offset:6px" /></g><rect x=120 y=20 )html"
      u8R"html(width=40 height=40 fill=gold style="outline:3px solid blue;outline-offset:6px;)html"
      u8R"html(opacity:.5" /><marker id=m markerWidth=8 markerHeight=8 refX=4 refY=4 markerUn)html"
      u8R"html(its=userSpaceOnUse style="outline:3px solid blue;outline-offset:1px"><rect wid)html"
      u8R"html(th=8 height=8 fill=red /></marker><path d="M210 40h40" stroke=black marker-sta)html"
      u8R"html(rt=url(#m) opacity=.5 /></svg>)html");
    auto pixel = [&](size_t x, size_t y)
    {
      return image.first.Pixels[y * image.first.Width + x];
    };
    // A translucent group's shape has its outline 6 pixels out, as translucent as the group.
    CHECK(pixel(12, 40) == Array<uint8, 4> {127, 127, 255, 255});
    // A translucent shape's own isn't part of what's translucent.
    CHECK(pixel(112, 40) == Array<uint8, 4> {0, 0, 255, 255});
    // A translucent path's marker has its outline past its viewport.
    CHECK(pixel(203, 40) == Array<uint8, 4> {127, 127, 255, 255});
    CHECK(pixel(216, 40) == Array<uint8, 4> {127, 127, 255, 255});
  }

  TEST_CASE("FragmentPainting: SVG patterns' content units", "[FragmentPainting][SVG]")
  {
    // Fractions of the bounding box, unless it has a view box, even one that changes nothing.
    // @see https://svgwg.org/svg2-draft/pservers.html#PatternElementPatternContentUnitsAttribute
    auto [painted, renderTree] = PaintFragmentsAndRenderTree(
      u8R"html(<!DOCTYPE html><style>body { margin: 0 } svg { vertical-align: top }</style><s)html"
      u8R"html(vg width=200 height=100><pattern id=a width=20 height=20 patternUnits=userSpac)html"
      u8R"html(eOnUse patternContentUnits=objectBoundingBox viewBox="0 0 20 20"><rect width=1)html"
      u8R"html(0 height=10 fill=red /></pattern><pattern id=b width=20 height=20 patternUnits)html"
      u8R"html(=userSpaceOnUse patternContentUnits=objectBoundingBox><rect width=10 height=10)html"
      u8R"html( fill=blue /></pattern><rect width=100 height=40 fill=url(#a) /><rect y=50 wid)html"
      u8R"html(th=100 height=40 fill=url(#b) /></svg>)html");
    for (const auto &image : {painted, renderTree})
    {
      auto pixel = [&](size_t x, size_t y)
      {
        return image.Pixels[y * image.Width + x];
      };
      CHECK(pixel(5, 5) == Array<uint8, 4> {255, 0, 0, 255});
      CHECK(pixel(15, 5) == Array<uint8, 4> {255, 255, 255, 255});
      CHECK(pixel(5, 55) == Array<uint8, 4> {0, 0, 255, 255});
      CHECK(pixel(15, 55) == Array<uint8, 4> {0, 0, 255, 255});
    }
  }

  TEST_CASE("FragmentPainting: SVG clip paths match the render tree's",
            "[FragmentPainting][SVG][css-masking:the-clip-path]")
  {
    // Of one path, or shapes with or without clip paths of their own, `use`s of them, in user space or the
    // bounding box, on shapes, groups, inner `<svg>`s, markers and an outermost one. One with nothing in it
    // clips everything, and a reference to anything else nothing.
    CheckScenesMatchRenderTree(
      "svg-clip-paths",
      {u8R"html(<svg width=280 height=180><clipPath id=c><rect x=20 y=20 width=50 height=40 />)html"
       u8R"html(</clipPath><rect width=100 height=80 fill=gold clip-path=url(#c) />)html"
       u8R"html(<g transform=translate(120) clip-path=url(#c)><rect width=60 height=80 fill=teal />)html"
       u8R"html(<circle cx=70 cy=40 r=30 fill=tomato /></g>)html"
       u8R"html(<rect y=90 width=100 height=80 fill=gold transform="rotate(10)" clip-path=url(#d) />)html"
       u8R"html(<clipPath id=d clipPathUnits=objectBoundingBox><circle cx=.5 cy=.5 r=.5 /></clipPath>)html"
       u8R"html(</svg>)html",
       u8R"html(<svg width=280 height=180><clipPath id=c><rect x=10 y=10 width=50 height=40 />)html"
       u8R"html(<circle cx=60 cy=50 r=30 /></clipPath>)html"
       u8R"html(<rect width=130 height=80 fill=gold clip-path=url(#c) />)html"
       u8R"html(<g transform=translate(120) clip-path=url(#c)><rect width=60 height=80 fill=teal />)html"
       u8R"html(<circle cx=70 cy=40 r=30 fill=tomato /></g><clipPath id=e clip-rule=evenodd>)html"
       u8R"html(<path d="M10 100h80v60h-80zM30 110h40v40h-40z" /></clipPath>)html"
       u8R"html(<rect y=90 width=200 height=80 fill=purple clip-path=url(#e) /></svg>)html",
       u8R"html(<svg width=280 height=180><clipPath id=a><rect x=30 y=20 width=50 height=40 />)html"
       u8R"html(</clipPath><clipPath id=b clip-path=url(#a)><circle cx=50 cy=50 r=30 /></clipPath>)html"
       u8R"html(<rect width=100 height=80 fill=gold clip-path=url(#b) /><clipPath id=k>)html"
       u8R"html(<circle cx=50 cy=50 r=30 clip-path=url(#a) /><rect x=80 y=50 width=20 height=20 />)html"
       u8R"html(</clipPath><rect x=0 width=100 height=80 fill=teal clip-path=url(#k) )html"
       u8R"html(transform=translate(110) /></svg>)html",
       u8R"html(<svg width=280 height=180><defs><circle id=s cx=40 cy=40 r=30 /></defs><clipPath id=c>)html"
       u8R"html(<use href=#s x=10 y=5 /></clipPath>)html"
       u8R"html(<rect width=100 height=80 fill=gold clip-path=url(#c) /><clipPath id=d>)html"
       u8R"html(<use href=#s transform=scale(.5) /><use href=#s x=60 y=10 /></clipPath>)html"
       u8R"html(<rect width=130 height=80 fill=teal clip-path=url(#d) transform=translate(110) />)html"
       u8R"html(<clipPath id=f><g><rect width=300 height=300 /></g></clipPath>)html"
       u8R"html(<rect y=90 width=100 height=80 fill=red clip-path=url(#f) /></svg>)html",
       u8R"html(<svg width=280 height=180><clipPath id=e></clipPath>)html"
       u8R"html(<rect width=100 height=80 fill=gold clip-path=url(#e) />)html"
       u8R"html(<rect x=110 width=50 height=80 fill=gold clip-path=url(#missing) />)html"
       u8R"html(<linearGradient id=g /><rect x=170 width=50 height=80 fill=gold clip-path=url(#g) />)html"
       u8R"html(<clipPath id=h><rect width=40 height=40 visibility=hidden y=90 />)html"
       u8R"html(<rect x=50 y=100 width=40 height=40 />)html"
       u8R"html(<rect x=0 y=100 width=40 height=40 display=none /></clipPath>)html"
       u8R"html(<rect y=90 width=200 height=80 fill=teal clip-path=url(#h) /></svg>)html",
       u8R"html(<svg width=280 height=180><rect width=280 height=60 y=30 fill=lightblue />)html"
       u8R"html(<clipPath id=c><circle cx=50 cy=50 r=40 /></clipPath><clipPath id=c2>)html"
       u8R"html(<circle cx=50 cy=50 r=40 /><rect width=30 height=30 /></clipPath>)html"
       u8R"html(<g opacity=.5 clip-path=url(#c)><rect width=60 height=60 fill=red />)html"
       u8R"html(<rect x=30 y=30 width=60 height=60 fill=blue /></g>)html"
       u8R"html(<g opacity=.5 clip-path=url(#c2) transform=translate(100)>)html"
       u8R"html(<rect width=60 height=60 fill=red /><rect x=30 y=30 width=60 height=60 fill=blue />)html"
       u8R"html(</g><rect x=200 width=80 height=90 fill=gold style="mix-blend-mode:multiply;)html"
       u8R"html(clip-path:circle(30px)" /></svg>)html",
       u8R"html(<svg width=280 height=180><clipPath id=c><rect x=5 y=5 width=30 height=50 />)html"
       u8R"html(<rect x=30 y=20 width=30 height=50 /></clipPath>)html"
       u8R"html(<svg x=20 y=10 width=100 height=80 viewBox="0 0 50 40" clip-path=url(#c)>)html"
       u8R"html(<rect width=50 height=40 fill=gold /></svg>)html"
       u8R"html(<marker id=m markerWidth=20 markerHeight=20 refX=10 refY=10 )html"
       u8R"html(markerUnits=userSpaceOnUse clip-path=url(#cm)><rect width=20 height=20 fill=red />)html"
       u8R"html(</marker><clipPath id=cm><circle cx=10 cy=10 r=8 /></clipPath>)html"
       u8R"html(<path d="M150 40h60v60" fill=none stroke=black style=marker:url(#m) /></svg>)html",
       u8R"html(<svg width=280 height=180>)html"
       u8R"html(<rect width=90 height=70 x=10 y=10 fill=gold style="clip-path:circle()" />)html"
       u8R"html(<rect width=70 height=50 x=120 y=20 fill=gold stroke=teal stroke-width=20 )html"
       u8R"html(style="clip-path:inset(5px round 10px)" />)html"
       u8R"html(<rect width=70 height=50 x=20 y=110 fill=gold stroke=teal stroke-width=20 )html"
       u8R"html(style="clip-path:inset(5px round 10px) fill-box" />)html"
       u8R"html(<rect x=120 y=100 width=150 height=70 fill=purple style="clip-path:ellipse(25% 25%) )html"
       u8R"html(view-box" /></svg>)html",
       u8R"html(<svg width=120 height=90 style="background:lightblue;clip-path:url(#c)">)html"
       u8R"html(<clipPath id=c><circle cx=60 cy=50 r=35 /></clipPath>)html"
       u8R"html(<rect width=100 height=70 fill=gold />)html"
       u8R"html(</svg> <svg width=120 height=90 style="background:lightblue;clip-path:circle(40px)">)html"
       u8R"html(<rect width=100 height=70 fill=gold /></svg>)html"});
    // On boxes, in their border boxes, zoomed with them.
    CheckScenesMatchRenderTree(
      "svg-clip-paths-on-boxes",
      {u8R"html(<svg width=0 height=0 style=position:absolute><clipPath id=c>)html"
       u8R"html(<circle cx=50 cy=40 r=35 /></clipPath><clipPath id=o clipPathUnits=objectBoundingBox>)html"
       u8R"html(<circle cx=.5 cy=.5 r=.5 /></clipPath></svg>)html"
       u8R"html(<div style="width:100px;height:80px;background:gold;clip-path:url(#c);border:5px )html"
       u8R"html(solid teal"></div><div style="width:100px;height:50px;background:gold;)html"
       u8R"html(clip-path:url(#o);margin:10px 20px"></div>)html",
       u8R"html(<svg width=0 height=0 style=position:absolute><clipPath id=c>)html"
       u8R"html(<circle cx=50 cy=40 r=35 /><rect width=30 height=30 /></clipPath></svg>)html"
       u8R"html(<div style="width:100px;height:80px;background:gold;clip-path:url(#c);border:5px )html"
       u8R"html(solid teal"></div><div style="zoom:1.5">)html"
       u8R"html(<div style="width:100px;height:50px;background:gold;clip-path:url(#c);margin:0 )html"
       u8R"html(60px">text in the box</div></div>)html"});
  }

  TEST_CASE("FragmentPainting: SVG masks match the render tree's",
            "[FragmentPainting][SVG][css-masking:the-mask-image]")
  {
    // By luminance or alpha, in their regions, on shapes, groups, masks and boxes, with clip paths and
    // opacity.
    CheckScenesMatchRenderTree(
      "svg-masks",
      {u8R"html(<svg width=280 height=180><mask id=m><rect width=60 height=60 fill=white />)html"
       u8R"html(<circle cx=70 cy=50 r=30 fill=gray /></mask>)html"
       u8R"html(<rect width=110 height=80 fill=gold mask=url(#m) />)html"
       u8R"html(<g transform=translate(130) mask=url(#m)><rect width=60 height=80 fill=teal />)html"
       u8R"html(<circle cx=70 cy=40 r=30 fill=tomato /></g></svg>)html",
       u8R"html(<svg width=280 height=180><mask id=m maskContentUnits=objectBoundingBox>)html"
       u8R"html(<circle cx=.5 cy=.5 r=.5 fill=white /></mask>)html"
       u8R"html(<rect width=100 height=80 fill=gold mask=url(#m) />)html"
       u8R"html(<mask id=n x=0 y=0 width=.5 height=.5><rect width=400 height=400 fill=white /></mask>)html"
       u8R"html(<rect x=120 width=100 height=80 fill=teal mask=url(#n) />)html"
       u8R"html(<mask id=u maskUnits=userSpaceOnUse x=20 y=100 width=50 height=50>)html"
       u8R"html(<rect width=400 height=400 fill=white /></mask>)html"
       u8R"html(<rect y=90 width=100 height=80 fill=purple mask=url(#u) /></svg>)html",
       u8R"html(<svg width=280 height=180><mask id=m style=mask-type:alpha>)html"
       u8R"html(<rect width=60 height=60 fill=black />)html"
       u8R"html(<circle cx=70 cy=50 r=30 fill=black fill-opacity=.5 /></mask>)html"
       u8R"html(<rect width=110 height=80 fill=gold mask=url(#m) /><linearGradient id=g>)html"
       u8R"html(<stop stop-color=white /><stop offset=1 stop-color=black /></linearGradient>)html"
       u8R"html(<mask id=n><rect width=400 height=80 fill=url(#g) /></mask>)html"
       u8R"html(<rect x=120 width=150 height=80 fill=teal mask=url(#n) opacity=.8 /></svg>)html",
       u8R"html(<svg width=280 height=180><mask id=a><circle cx=50 cy=40 r=35 fill=white /></mask>)html"
       u8R"html(<mask id=b><rect width=60 height=60 fill=white mask=url(#a) /></mask>)html"
       u8R"html(<rect width=110 height=80 fill=gold mask=url(#b) /><clipPath id=c>)html"
       u8R"html(<rect x=20 y=20 width=60 height=60 /></clipPath>)html"
       u8R"html(<rect width=110 height=80 fill=teal mask=url(#a) clip-path=url(#c) )html"
       u8R"html(transform=translate(120) />)html"
       u8R"html(<rect width=100 height=80 y=90 fill=purple mask=url(#missing) /></svg>)html",
       u8R"html(<svg width=280 height=180><mask id=m><rect width=400 height=400 fill=white /></mask>)html"
       u8R"html(<path d="M20 20h80v60h-80z" fill=gold stroke=teal stroke-width=30 mask=url(#m) />)html"
       u8R"html(<path d="M140 20h80v60h-80z" fill=gold stroke=teal stroke-width=10 mask=url(#m) />)html"
       u8R"html(</svg>)html",
       u8R"html(<svg width=0 height=0 style=position:absolute><mask id=m style=mask-type:alpha>)html"
       u8R"html(<circle cx=50 cy=40 r=35 /></mask></svg>)html"
       u8R"html(<div style="width:100px;height:80px;background:gold;mask:url(#m);border:5px solid )html"
       u8R"html(teal"></div>)html"});
  }

  TEST_CASE("FragmentPainting: SVG clip paths and masks where the render tree is wrong",
            "[FragmentPainting][SVG][css-masking:the-clip-path]")
  {
    // A basic shape is in the element's own space.
    CheckScenesPaintLike(
      "svg-clip-path-scaled",
      {{u8R"html(<svg width=200 height=100>)html"
        u8R"html(<rect width=60 height=60 fill=gold transform=scale(1.5) )html"
        u8R"html(style="clip-path:circle(20px)" /></svg>)html",
        u8R"html(<svg width=200 height=100><circle cx=45 cy=45 r=30 fill=gold /></svg>)html"}});
    // A clip path of several shapes leaves strokes past the bounding box.
    CheckScenesPaintLike(
      "svg-clip-path-strokes",
      {{u8R"html(<svg width=200 height=100><clipPath id=c><rect width=60 height=60 />)html"
        u8R"html(<rect x=70 y=70 width=20 height=20 /></clipPath>)html"
        u8R"html(<path d="M10 10h70v70h-70z" fill=gold stroke=teal stroke-width=20 clip-path=url(#c) )html"
        u8R"html(/></svg>)html",
        u8R"html(<svg width=200 height=100><clipPath id=c>)html"
        u8R"html(<path d="M0 0h60v60h-60zM70 70h20v20h-20z" /></clipPath>)html"
        u8R"html(<path d="M10 10h70v70h-70z" fill=gold stroke=teal stroke-width=20 clip-path=url(#c) )html"
        u8R"html(/></svg>)html"}});
    // Images mask SVG elements, and so do several layers.
    CheckScenesPaintLike(
      "svg-image-masks",
      {{u8R"html(<svg width=200 height=100>)html"
        u8R"html(<rect width=100 height=80 fill=gold style="mask:linear-gradient(to )html"
        u8R"html(right,black,transparent)" /></svg>)html",
        u8R"html(<div style="width:100px;height:80px;background:gold;mask:linear-gradient(to )html"
        u8R"html(right,black,transparent)"></div>)html"},
       {u8R"html(<svg width=200 height=100><mask id=m><rect width=60 height=60 fill=white /></mask>)html"
        u8R"html(<mask id=n><rect x=30 width=60 height=60 fill=white /></mask>)html"
        u8R"html(<rect width=100 height=80 fill=gold style="mask:url(#m) intersect,url(#n)" /></svg>)html",
        u8R"html(<svg width=200 height=100><rect x=30 width=30 height=60 fill=gold /></svg>)html"}});
    // A `<mask>` masks other boxes by its luminance too, wherever the mask layer's properties would place an
    // image; and its luminance is of its colours in its own interpolation space.
    CheckScenesPaintLike(
      "luminance-masks",
      {{u8R"html(<svg width=0 height=0 style="position:absolute"><mask id=m>)html"
        u8R"html(<rect width=400 height=400 fill="#808080" /></mask></svg>)html"
        u8R"html(<div style="width:100px;height:80px;background:gold;mask:url(#m)"></div>)html",
        u8R"html(<div style="width:100px;height:80px;background:gold;opacity:.50196"></div>)html"},
       {u8R"html(<svg width=0 height=0 style="position:absolute"><mask id=m>)html"
        u8R"html(<rect width=400 height=400 fill="#808080" /></mask></svg>)html"
        u8R"html(<div style="width:100px;height:80px;background:gold;)html"
        u8R"html(mask:url(#m) 30px 30px/20px no-repeat content-box"></div>)html",
        u8R"html(<div style="width:100px;height:80px;background:gold;opacity:.50196"></div>)html"},
       {u8R"html(<svg width=200 height=100><mask id=m style="color-interpolation:linearRGB">)html"
        u8R"html(<rect width=400 height=400 fill="#808080" /></mask>)html"
        u8R"html(<rect width=100 height=80 fill=gold mask=url(#m) /></svg>)html",
        u8R"html(<svg width=200 height=100><rect width=100 height=80 fill=gold opacity=.2159 /></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: clip paths of inline boxes", "[FragmentPainting][css-masking:the-clip-path]")
  {
    // In the boxes of the first piece, the whole inline box at once, as Chrome does. (The render tree takes
    // the bounds of all of its pieces, and ignores which box.)
    CheckScenesPaintLike(
      "inline-clip-paths",
      {{u8R"html(<style>i{display:inline-block;width:50px;height:10px}</style><p style="margin:0">)html"
        u8R"html(<span style="background:gold;clip-path:inset(0 10px)"><i></i><br><i></i><i></i></span></p>)html",
        u8R"html(<style>i{display:inline-block;width:50px;height:10px}</style><p style="margin:0">)html"
        u8R"html(<span style="margin-left:10px;background:gold"><i style="width:30px"></i></span></p>)html"},
       {u8R"html(<style>i{display:inline-block;width:50px;height:10px}</style><p style="margin:0">)html"
        u8R"html(<span style="background:gold;border:5px solid teal;padding:3px;clip-path:inset(0) )html"
        u8R"html(padding-box"><i></i></span></p>)html",
        u8R"html(<style>i{display:inline-block;width:50px;height:10px}</style><p style="margin:0">)html"
        u8R"html(<span style="background:gold;border:5px solid transparent;)html"
        u8R"html(background-clip:padding-box;padding:3px"><i></i></span></p>)html"},
       {u8R"html(<style>i{display:inline-block;width:50px;height:10px}</style>)html"
        u8R"html(<p style="width:160px;margin:0"><i></i>)html"
        u8R"html(<span style="background:gold;clip-path:circle()"><i></i><i></i><i></i></span></p>)html",
        u8R"html(<style>i{display:inline-block;width:50px;height:10px}</style>)html"
        u8R"html(<p style="width:160px;margin:0"><i></i><span style="display:inline-block;width:100px;)html"
        u8R"html(height:17px;vertical-align:-3px;background:gold;clip-path:circle()"></span></p>)html"}});
  }

  TEST_CASE("FragmentPainting: mask layers combine and clip as specified",
            "[FragmentPainting][css-masking:the-mask-composite][css-masking:the-mask-clip]")
  {
    // What a layer's image doesn't cover is transparent when it's intersected with or subtracted from those
    // under it, all of it for `none`.
    CheckScenesPaintLike(
      "mask-composite",
      {{u8R"html(<div style="width:100px;height:80px;background:gold;)html"
        u8R"html(mask:linear-gradient(black,black) 10px 10px/30px 30px no-repeat )html"
        u8R"html(intersect,linear-gradient(black,black)"></div>)html",
        u8R"html(<div style="width:30px;height:30px;margin:10px;position:absolute;background:gold">)html"
        u8R"html(</div>)html"},
       {u8R"html(<div style="width:100px;height:80px;background:gold;)html"
        u8R"html(mask:linear-gradient(black,black) 10px 10px/30px 30px no-repeat )html"
        u8R"html(intersect,linear-gradient(black,black) 20px 20px/50px 50px no-repeat"></div>)html",
        u8R"html(<div style="width:20px;height:20px;margin:20px;position:absolute;background:gold">)html"
        u8R"html(</div>)html"},
       {u8R"html(<div style="width:100px;height:80px;background:gold;)html"
        u8R"html(mask:linear-gradient(black,black) 10px 10px/30px 30px no-repeat )html"
        u8R"html(subtract,linear-gradient(black,black)"></div>)html",
        u8R"html(text<style>body{color:transparent}</style>)html"},
       {u8R"html(<div style="width:100px;height:80px;background:gold;)html"
        u8R"html(mask:linear-gradient(black,black) subtract,linear-gradient(black,black) 0 0/40px )html"
        u8R"html(no-repeat"></div>)html",
        u8R"html(<div style="width:60px;height:80px;margin-left:40px;background:gold"></div>)html"},
       {u8R"html(<div style="width:100px;height:80px;background:gold;padding:10px;)html"
        u8R"html(mask:linear-gradient(black,black) content-box )html"
        u8R"html(intersect,linear-gradient(black,black)"></div>)html",
        u8R"html(<div style="width:100px;height:80px;margin:10px;position:absolute;background:gold">)html"
        u8R"html(</div>)html"},
       {u8R"html(<div style="width:100px;height:80px;background:gold;mask:none )html"
        u8R"html(intersect,linear-gradient(black,black)"></div>)html",
        u8R"html(text<style>body{color:transparent}</style>)html"}});
    // Excluded, it isn't.
    CheckScenesMatchRenderTree(
      "mask-exclude",
      {u8R"html(<div style="width:100px;height:80px;background:gold;mask:linear-gradient(black,black) )html"
       u8R"html(10px 10px/30px 30px no-repeat exclude,linear-gradient(black,black)"></div>)html"});
    // `no-clip` leaves what's outside the box to the mask.
    CheckScenesPaintLike(
      "mask-no-clip",
      {{u8R"html(<div style="width:60px;height:40px;margin:20px;background:gold;box-shadow:0 0 0 10px )html"
        u8R"html(red;mask:linear-gradient(black,transparent) no-clip"></div>)html",
        u8R"html(<div style="position:absolute;inset:0;mask:linear-gradient(black,transparent) 28px )html"
        u8R"html(20px/60px 40px"><div style="width:60px;height:40px;margin:20px 28px;background:gold;)html"
        u8R"html(box-shadow:0 0 0 10px red"></div></div>)html"},
       {u8R"html(<div style="width:60px;height:40px;margin:20px;background:gold;outline:10px solid )html"
        u8R"html(red;mask:linear-gradient(black,transparent) no-clip">)html"
        u8R"html(<div style="width:80px;height:80px;background:blue"></div></div>)html",
        u8R"html(<div style="position:absolute;inset:0;mask:linear-gradient(black,transparent) 28px )html"
        u8R"html(20px/60px 40px"><div style="width:60px;height:40px;margin:20px 28px;background:gold;)html"
        u8R"html(outline:10px solid red"><div style="width:80px;height:80px;background:blue"></div>)html"
        u8R"html(</div></div>)html"}});
  }

  TEST_CASE("FragmentPainting: effects apply to the positioned boxes in them",
            "[FragmentPainting][css-position-4:painting-order]")
  {
    // A stacking context's opacity, filter, clip path, mask and blend mode are for all the layers in it.
    CheckScenesMatchRenderTree(
      "effects",
      {u8R"html(<div style="opacity:.5;background:red;width:100px;height:50px">)html"
       u8R"html(<div style="position:absolute;left:50px;top:30px;width:50px;height:50px;)html"
       u8R"html(background:blue"></div></div>)html",
       u8R"html(<div style="clip-path:inset(20px);background:red;width:100px;height:50px">)html"
       u8R"html(<div style="position:absolute;left:50px;top:30px;width:50px;height:50px;)html"
       u8R"html(background:blue"></div></div>)html",
       u8R"html(<div style="mix-blend-mode:multiply;background:red;width:100px;height:50px">)html"
       u8R"html(<div style="position:absolute;left:50px;top:30px;width:50px;height:50px;)html"
       u8R"html(background:yellow"></div></div>)html",
       u8R"html(<div style="isolation:isolate;background:red;width:100px;height:50px">)html"
       u8R"html(<div style="position:absolute;z-index:-1;left:50px;top:30px;width:50px;height:50px;)html"
       u8R"html(background:blue"></div></div>)html",
       u8R"html(<div style="opacity:.5;transform:translate(10px);width:60px;height:40px;)html"
       u8R"html(background:gold;position:relative">)html"
       u8R"html(<div style="position:fixed;left:20px;top:20px;width:60px;height:40px;background:teal">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="will-change:transform;width:60px;height:40px;background:gold">)html"
       u8R"html(<div style="position:fixed;left:20px;top:20px;width:60px;height:40px;background:teal">)html"
       u8R"html(</div></div>)html"});
  }

  TEST_CASE("FragmentPainting: the root element's effects apply to its canvas",
            "[FragmentPainting][css-backgrounds-3:special-backgrounds]")
  {
    // They apply to the fixed and absolutely positioned boxes in it too. Its background is the canvas's
    // whatever it's clipped to.
    CheckScenesMatchRenderTree(
      "root-effects",
      {u8R"html(<style>html{opacity:.5}</style><div style="background:red;width:100px;height:50px">)html"
       u8R"html(<div style="position:absolute;left:50px;top:30px;width:50px;height:50px;)html"
       u8R"html(background:blue"></div></div>)html",
       u8R"html(<style>html{opacity:.5}</style><div style="background:red;width:100px;height:50px">)html"
       u8R"html(<div style="position:fixed;left:50px;top:30px;width:50px;height:50px;background:blue;)html"
       u8R"html(z-index:-1"></div></div>)html",
       u8R"html(<style>html{clip-path:inset(20px)}</style>)html"
       u8R"html(<div style="background:red;width:100px;height:50px">)html"
       u8R"html(<div style="position:absolute;left:50px;top:30px;width:50px;height:50px;)html"
       u8R"html(background:blue"></div></div>)html",
       u8R"html(<style>html{background:linear-gradient(to right,red,blue) fixed;)html"
       u8R"html(transform:translate(50px,20px)}</style><p>text</p>)html",
       u8R"html(<style>html{background:linear-gradient(to right,red,blue);background-clip:content-box;)html"
       u8R"html(padding:20px;border:5px solid}</style><p>text</p>)html",
       u8R"html(<style>html{background:linear-gradient(to right,red,blue);background-clip:text;)html"
       u8R"html(padding:20px;border:5px solid}</style><p>text</p>)html"});
    // The canvas covers the view however the root element is moved, and shows though the element is hidden;
    // the view's own background isn't part of it. (The render tree has all of these wrong.)
    CheckScenesPaintLike(
      "root-effects-canvas",
      {{u8R"html(<style>html{visibility:hidden;background:gold}</style>)html"
        u8R"html(<p style="visibility:visible">text</p>)html",
        u8R"html(<style>html{background:gold}</style><p>text</p>)html"},
       {u8R"html(<style>html{background:gold;margin:20px;transform:translate(10px)}</style>)html",
        u8R"html(<style>html{background:gold}</style>)html"},
       {u8R"html(<style>html{background:gold;margin:20px;filter:invert(1)}</style>)html",
        u8R"html(<style>html{background:#0028ff}</style>)html"},
       {u8R"html(<style>html{filter:invert(1)}</style><p style="background:gold;height:20px">text</p>)html",
        u8R"html(<p style="background:#0028ff;color:white;height:20px">text</p>)html"},
       {u8R"html(<style>html{background:gold;height:100%;mask:linear-gradient(to )html"
        u8R"html(right,black,transparent)}</style>)html",
        u8R"html(<style>html,body{height:100%;margin:0}</style>)html"
        u8R"html(<div style="height:100%;background:linear-gradient(to right,gold,transparent)"></div>)html"}});
  }

  TEST_CASE("FragmentPainting: fixed backgrounds in transformed boxes scroll with them",
            "[FragmentPainting][css-backgrounds-3:background-attachment]")
  {
    // As in Chrome. (The render tree fixes them to the viewport.)
    CheckScenesPaintLike(
      "fixed-background-in-transform",
      {{u8R"html(<div style="transform:translate(50px,20px)">)html"
        u8R"html(<div style="width:100px;height:80px;background:linear-gradient(to right,red,blue) )html"
        u8R"html(fixed"></div></div>)html",
        u8R"html(<div style="transform:translate(50px,20px)">)html"
        u8R"html(<div style="width:100px;height:80px;background:linear-gradient(to right,red,blue)">)html"
        u8R"html(</div></div>)html"}});
    // So does the transformed box's own.
    CheckScenesMatchRenderTree(
      "fixed-background-with-transform",
      {u8R"html(<div style="transform:translate(50px,20px);width:100px;height:80px;)html"
       u8R"html(background:linear-gradient(to right,red,blue) fixed"></div>)html"});
  }

  TEST_CASE("FragmentPainting: inline boxes' images in vertical and right-to-left text",
            "[FragmentPainting][css-break-3:break-decoration]")
  {
    // Backgrounds, border images and shadows run along the strip that an inline box's pieces make, from
    // where its line starts.
    CheckScenesMatchRenderTree(
      "inline-images-vertical",
      {u8R"html(<p style="writing-mode:vertical-rl;height:120px;margin:0">)html"
       u8R"html(<span style="background:linear-gradient(to bottom,red,blue)">some text on a few lines )html"
       u8R"html(of it</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-lr;height:120px;margin:0">)html"
       u8R"html(<span style="background:linear-gradient(to bottom,red,blue);padding:10%">some text on )html"
       u8R"html(a few lines of it</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-rl;direction:rtl;height:120px;margin:0">)html"
       u8R"html(<span style="background:linear-gradient(to bottom,red,blue)">some text on a few lines )html"
       u8R"html(of it</span></p>)html",
       u8R"html(<p style="width:120px;direction:rtl;margin:0">)html"
       u8R"html(<span style="background:linear-gradient(to right,red,blue)">some text on a few lines )html"
       u8R"html(of it</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-rl;height:120px;margin:0">)html"
       u8R"html(<span style="border:10px solid;border-image:linear-gradient(to bottom,red,blue) )html"
       u8R"html(10">some text on a few lines of it</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-rl;height:120px;margin:0">)html"
       u8R"html(<span style="border-radius:20px;background:gold;padding:5px">some text on a few lines )html"
       u8R"html(of it</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-rl;height:120px;margin:0">)html"
       u8R"html(<span style="border-radius:20px;background:gold;box-shadow:4px 4px red;)html"
       u8R"html(padding:5px">some text on a few lines of it</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-rl;height:120px;margin:0">)html"
       u8R"html(<span style="border-radius:20px;background:gold;box-shadow:inset 4px 4px red;)html"
       u8R"html(padding:5px">some text on a few lines of it</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-rl;height:120px;margin:0">)html"
       u8R"html(<span style="background:gold;padding:10%">some text on a few lines</span></p>)html",
       u8R"html(<p style="writing-mode:vertical-rl;height:120px;margin:0">)html"
       u8R"html(<span style="background:linear-gradient(to bottom,red,blue) content-box;)html"
       u8R"html(padding:10%">some</span></p>)html",
       u8R"html(<p style="width:120px;margin:0">)html"
       u8R"html(<span style="background:linear-gradient(to right,red,blue) content-box;)html"
       u8R"html(padding:10%">some text on a few</span></p>)html"});
    // In `sideways-lr` that's from the bottom, and in right-to-left text from the right. (The render tree
    // starts from the top, and slices border images in the order of the lines.)
    CheckScenesPaintLike(
      "inline-images-strips",
      {{u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="writing-mode:sideways-lr;height:120px;margin:0">)html"
        u8R"html(<span style="background:linear-gradient(to bottom,red,blue)"><i></i><i></i><i></i><i>)html"
        u8R"html(</i></span></p>)html",
        u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="width:120px;margin:0;transform-origin:0 0;transform:translateY(120px) )html"
        u8R"html(rotate(-90deg)"><span style="background:linear-gradient(to left,red,blue)"><i></i><i>)html"
        u8R"html(</i><i></i><i></i></span></p>)html"},
       {u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="writing-mode:sideways-lr;height:120px;margin:0">)html"
        u8R"html(<span style="border:10px solid;border-image:linear-gradient(to bottom,red,blue) 10">)html"
        u8R"html(<i></i><i></i><i></i><i></i></span></p>)html",
        u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="width:120px;margin:0;transform-origin:0 0;transform:translateY(120px) )html"
        u8R"html(rotate(-90deg)"><span style="border:10px solid;border-image:linear-gradient(to )html"
        u8R"html(left,red,blue) 10"><i></i><i></i><i></i><i></i></span></p>)html"},
       {u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="width:120px;margin:0;direction:rtl">)html"
        u8R"html(<span style="border:10px solid;border-image:linear-gradient(to right,red,blue) 10">)html"
        u8R"html(<i></i><i></i><i></i><i></i></span></p>)html",
        u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="width:120px;margin:0;transform:scaleX(-1)">)html"
        u8R"html(<span style="border:10px solid;border-image:linear-gradient(to left,red,blue) 10"><i>)html"
        u8R"html(</i><i></i><i></i><i></i></span></p>)html"}});
    // Masks reach the pieces' edges, cloned pieces have borders of their own, and text clips backgrounds in
    // vertical text too.
    CheckScenesPaintLike(
      "inline-images-other",
      {{u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="writing-mode:vertical-lr;height:120px;margin:0">)html"
        u8R"html(<span style="background:gold;mask:linear-gradient(to bottom,black,transparent)"><i>)html"
        u8R"html(</i><i></i><i></i><i></i></span></p>)html",
        u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style>)html"
        u8R"html(<p style="writing-mode:vertical-lr;height:120px;margin:0">)html"
        u8R"html(<span style="background:linear-gradient(to bottom,gold,transparent)"><i></i><i></i>)html"
        u8R"html(<i></i><i></i></span></p>)html"},
       {u8R"html(<p style="writing-mode:vertical-lr;height:120px;margin:0">)html"
        u8R"html(<span style="border:10px solid;border-image:linear-gradient(to bottom,red,blue) 10;)html"
        u8R"html(box-decoration-break:clone">some<br>text of it</span></p>)html",
        u8R"html(<p style="writing-mode:vertical-lr;height:120px;margin:0">)html"
        u8R"html(<span style="border:10px solid;border-image:linear-gradient(to bottom,red,blue) )html"
        u8R"html(10">some</span><br><span style="border:10px solid;border-image:linear-gradient(to )html"
        u8R"html(bottom,red,blue) 10">text of it</span></p>)html"},
       {u8R"html(<p style="writing-mode:vertical-rl;margin:0">)html"
        u8R"html(<span style="background:linear-gradient(to bottom,red,blue);background-clip:text;)html"
        u8R"html(color:transparent">some text</span></p>)html",
        u8R"html(<p style="writing-mode:vertical-rl;margin:0">)html"
        u8R"html(<span style="display:inline-block;background:linear-gradient(to bottom,red,blue);)html"
        u8R"html(background-clip:text;color:transparent">some text</span></p>)html"}});
  }

  TEST_CASE("FragmentPainting: individual transforms and perspective match the render tree's",
            "[FragmentPainting][css-transforms-2:individual-transforms]")
  {
    // With `transform`, `offset-path`, `perspective`, `preserve-3d` and `backface-visibility`, on blocks,
    // inline-blocks and table parts, and none on inline boxes.
    CheckScenesMatchRenderTree(
      "individual-transforms",
      {u8R"html(<div style="translate:20px 10px;width:60px;height:40px;background:gold"></div>)html",
       u8R"html(<div style="rotate:20deg;width:60px;height:40px;background:gold"></div>)html",
       u8R"html(<div style="scale:1.5;width:60px;height:40px;background:gold"></div>)html",
       u8R"html(<div style="translate:20px 10px;rotate:20deg;scale:1.5;transform:skew(10deg);)html"
       u8R"html(width:60px;height:40px;background:gold"></div>)html",
       u8R"html(<div style="offset-path:path('M50 50h100');offset-distance:50%;width:60px;height:40px;)html"
       u8R"html(background:gold"></div>)html",
       u8R"html(<div style="perspective:100px;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="transform:rotateY(45deg);width:60px;height:40px;background:gold"></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="transform:perspective(100px) rotateY(45deg);width:60px;height:40px;)html"
       u8R"html(background:gold"></div>)html",
       u8R"html(<div style="transform-style:preserve-3d;transform:rotateY(45deg);width:100px;)html"
       u8R"html(height:80px;background:silver">)html"
       u8R"html(<div style="transform:rotateY(45deg);width:60px;height:40px;background:gold"></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div style="transform:rotateY(180deg);backface-visibility:hidden;width:60px;)html"
       u8R"html(height:40px;background:gold"></div>)html",
       u8R"html(<div style="transform-box:content-box;transform-origin:0 0;padding:20px;)html"
       u8R"html(transform:rotate(20deg);width:60px;height:40px;background:gold"></div>)html",
       u8R"html(<span style="translate:20px 10px;background:gold">inline</span>)html",
       u8R"html(<div style="display:inline-block;translate:20px 10px;background:gold">inline-block)html"
       u8R"html(</div>)html",
       u8R"html(<table style="translate:20px 10px;background:gold"><tr style="translate:10px">)html"
       u8R"html(<td style="background:teal;translate:0 20px">cell</table>)html",
       u8R"html(<div style="overflow:hidden;width:60px;height:40px;background:silver">)html"
       u8R"html(<div style="translate:20px 10px;width:60px;height:40px;background:gold"></div></div>)html"});
  }

  TEST_CASE("FragmentPainting: containing blocks match the render tree's",
            "[FragmentPainting][css-position-3:def-cb]")
  {
    // Boxes with transforms, perspective, filters, paint containment or `will-change` for them contain
    // fixed boxes too.
    CheckScenesMatchRenderTree(
      "containing-blocks",
      {u8R"html(<div style="translate:20px 10px;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="position:fixed;left:20px;top:20px;width:60px;height:40px;background:teal">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="filter:invert(1);margin:20px;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="position:fixed;left:20px;top:20px;width:60px;height:40px;background:teal">)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="filter:invert(1);margin:20px;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="position:absolute;right:20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="backdrop-filter:invert(1);margin:20px;width:100px;height:80px;)html"
       u8R"html(background:silver"><div style="position:absolute;right:20px;top:20px;width:60px;)html"
       u8R"html(height:40px;background:teal"></div></div>)html",
       u8R"html(<div style="contain:paint;margin:20px;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="position:fixed;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="perspective:100px;margin:20px;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="position:fixed;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="transform-style:preserve-3d;margin:20px;width:100px;height:80px;)html"
       u8R"html(background:silver"><div style="position:fixed;right:-20px;top:20px;width:60px;)html"
       u8R"html(height:40px;background:teal"></div></div>)html",
       u8R"html(<div style="will-change:filter;margin:20px;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="position:fixed;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="will-change:position;margin:20px;width:100px;height:80px;)html"
       u8R"html(background:silver"><div style="position:absolute;right:-20px;top:20px;width:60px;)html"
       u8R"html(height:40px;background:teal"></div></div>)html",
       u8R"html(<div style="will-change:position;margin:20px;width:100px;height:80px;)html"
       u8R"html(background:silver"><div style="position:fixed;right:-20px;top:20px;width:60px;)html"
       u8R"html(height:40px;background:teal"></div></div>)html",
       u8R"html(<div style="margin:20px">some <span style="transform:translate(9px);background:silver;)html"
       u8R"html(padding:5px">inline text)html"
       u8R"html(<b style="position:absolute;right:0;top:20px;width:60px;height:40px;background:teal">)html"
       u8R"html(</b></span></div>)html",
       u8R"html(<div style="display:flex;margin:20px;scale:.5;width:100px;height:80px;)html"
       u8R"html(background:silver"><div style="position:fixed;right:-20px;top:20px;width:60px;)html"
       u8R"html(height:40px;background:teal"></div></div>)html",
       u8R"html(<div style="display:grid;margin:20px;rotate:10deg;width:100px;height:80px;)html"
       u8R"html(background:silver"><div style="position:absolute;right:-20px;top:20px;width:60px;)html"
       u8R"html(height:40px;background:teal"></div></div>)html",
       u8R"html(<div style="columns:2;margin:20px;rotate:10deg;width:100px;height:80px;)html"
       u8R"html(background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<fieldset style="margin:20px;rotate:10deg;width:100px;height:80px;)html"
       u8R"html(background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></fieldset>)html",
       u8R"html(<button style="margin:20px;rotate:10deg;width:100px;height:80px;)html"
       u8R"html(background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></button>)html",
       u8R"html(<img style="margin:20px;rotate:10deg;width:100px;height:80px;background:silver">)html",
       u8R"html(<input style="margin:20px;rotate:10deg;width:100px" value="text">)html",
       u8R"html(<div style="overflow:auto;width:100px;height:80px;background:silver">)html"
       u8R"html(<div style="translate:0 60px;width:60px;height:40px;background:teal"></div></div>)html"});
    // The root element's filters don't.
    CheckScenesMatchRenderTree(
      "containing-blocks-root",
      {u8R"html(<style>html{will-change:filter;margin:20px;height:100px;background:silver}</style>)html"
       u8R"html(<div style="position:absolute;right:20px;bottom:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div>)html"});
    // The boxes positioned by a multi-column container aren't in its columns.
    CheckScenesMatchRenderTree(
      "containing-blocks-columns",
      {u8R"html(<div style="columns:2;margin:20px;position:relative;width:100px;height:80px;)html"
       u8R"html(background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="columns:2;margin:20px;position:relative;rotate:10deg;width:100px;)html"
       u8R"html(height:80px;background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="columns:2;margin:20px;transform:translate(10px);width:100px;height:80px;)html"
       u8R"html(background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="columns:2;margin:20px;opacity:.5;position:relative;width:100px;)html"
       u8R"html(height:80px;background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="columns:2;margin:20px;contain:paint;width:100px;height:80px;)html"
       u8R"html(background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html",
       u8R"html(<div style="columns:2;margin:20px;filter:invert(1);width:100px;height:80px;)html"
       u8R"html(background:silver">text)html"
       u8R"html(<div style="position:absolute;right:-20px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal"></div></div>)html"});
    // A table, row group, row, cell or caption contains them too, by its own box, with a table's captions.
    CheckScenesMatchRenderTree(
      "containing-blocks-tables",
      {u8R"html(<table style="margin:20px;background:silver">)html"
       u8R"html(<tr style="transform:translate(5px);background:gold"><td>one<td>two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver">)html"
       u8R"html(<tbody style="translate:5px;background:gold"><tr><td>one<td>two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold"><td>one)html"
       u8R"html(<td style="scale:1.5">two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver;translate:10px"><caption>caption</caption>)html"
       u8R"html(<tr style="background:gold"><td>one<td>two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver">)html"
       u8R"html(<tr style="filter:invert(1);background:gold"><td>one<td>two)html"
       u8R"html(<div style="position:fixed;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver;position:relative"><caption>caption)html"
       u8R"html(</caption><tr style="background:gold"><td>one<td>two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver;transform:translate(10px)">)html"
       u8R"html(<caption>caption</caption><tr style="background:gold"><td>one<td>two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver;filter:invert(1)"><caption>caption)html"
       u8R"html(</caption><tr style="background:gold"><td>one<td>two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver;position:relative;translate:10px">)html"
       u8R"html(<caption>caption</caption><tr style="background:gold"><td>one<td>two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold"><td>one)html"
       u8R"html(<td style="translate:5px;background:pink">two)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></table>)html",
       u8R"html(<table style="margin:20px;background:silver">)html"
       u8R"html(<caption style="translate:5px;background:pink">caption)html"
       u8R"html(<div style="position:absolute;right:-10px;top:10px;width:20px;height:20px;)html"
       u8R"html(background:teal"></div></caption><tr style="background:gold"><td>one<td>two</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="height:80px">)html"
       u8R"html(<td style="position:relative;background:gold;vertical-align:top">one)html"
       u8R"html(<div style="position:absolute;right:0;bottom:0;width:20px;height:20px;)html"
       u8R"html(background:teal"></div><td>two</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="height:80px">)html"
       u8R"html(<td style="position:relative;background:gold;vertical-align:middle;width:60px">one)html"
       u8R"html(<div style="position:absolute;right:0;top:0;width:20px;height:100%;background:teal">)html"
       u8R"html(</div><td>two</table>)html",
       u8R"html(<div style="margin:20px;width:100px;height:60px;overflow:auto;background:silver">)html"
       u8R"html(<table><tr><td><div style="width:40px;height:20px;background:teal">)html"
       u8R"html(<div style="width:150px;height:90px;background:pink"></div></div></table></div>)html"});
  }

  TEST_CASE("FragmentPainting: filtered inline boxes contain positioned boxes",
            "[FragmentPainting][filter-effects-1:FilterProperty]")
  {
    // Ones that will be filtered do too. (The render tree misplaces the boxes in the first, and has the
    // second contain none.)
    CheckScenesPaintLike(
      "filtered-inline-boxes",
      {{u8R"html(<div style="margin:20px">some <span style="filter:invert(1);)html"
        u8R"html(background:silver">inline text)html"
        u8R"html(<b style="position:absolute;right:0;top:20px;width:60px;height:40px;background:teal">)html"
        u8R"html(</b></span></div>)html",
        u8R"html(<div style="margin:20px">some <span style="position:relative;background:#3f3f3f;)html"
        u8R"html(color:white">inline text)html"
        u8R"html(<b style="position:absolute;right:0;top:20px;width:60px;height:40px;)html"
        u8R"html(background:#ff7f7f"></b></span></div>)html"},
       {u8R"html(<div style="margin:20px">some <span style="filter:invert(1);)html"
        u8R"html(background:silver">inline text)html"
        u8R"html(<b style="position:fixed;right:0;top:20px;width:60px;height:40px;background:teal">)html"
        u8R"html(</b></span></div>)html",
        u8R"html(<div style="margin:20px">some <span style="position:relative;background:#3f3f3f;)html"
        u8R"html(color:white">inline text)html"
        u8R"html(<b style="position:absolute;right:0;top:20px;width:60px;height:40px;)html"
        u8R"html(background:#ff7f7f"></b></span></div>)html"},
       {u8R"html(<div style="margin:20px">some <span style="will-change:filter;)html"
        u8R"html(background:silver">inline text)html"
        u8R"html(<b style="position:fixed;right:0;top:20px;width:60px;height:40px;background:teal">)html"
        u8R"html(</b></span></div>)html",
        u8R"html(<div style="margin:20px">some <span style="position:relative;)html"
        u8R"html(background:silver">inline text)html"
        u8R"html(<b style="position:absolute;right:0;top:20px;width:60px;height:40px;background:teal">)html"
        u8R"html(</b></span></div>)html"}});
  }

  TEST_CASE("FragmentPainting: table parts painted as layers match the render tree's",
            "[FragmentPainting][css2:table-layers]")
  {
    // A layer of a row or cell takes its own background with it, and leaves the backgrounds of what it's in
    // under it.
    CheckScenesMatchRenderTree(
      "table-part-layers",
      {u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold"><td>one)html"
       u8R"html(<td style="opacity:.5">two</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold"><td>one)html"
       u8R"html(<td style="filter:invert(1)">two</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold;opacity:.5">)html"
       u8R"html(<td>one<td style="scale:1.5">two</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tbody style="background:gold"><tr>)html"
       u8R"html(<td>one<td style="scale:1.5">two</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><col style="background:gold">)html"
       u8R"html(<col style="background:pink"><tr><td>one<td style="scale:1.5">two</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold">)html"
       u8R"html(<td rowspan="2">one<td>two<tr style="background:pink"><td>three</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold">)html"
       u8R"html(<td style="border-radius:8px">one)html"
       u8R"html(<td style="border-radius:8px;border:2px solid teal">two</table>)html",
       u8R"html(<table style="margin:20px;background:silver;direction:rtl">)html"
       u8R"html(<col style="background:gold"><col style="background:pink"><tr><td>one<td>two<td>three)html"
       u8R"html(</table>)html",
       u8R"html(<table style="margin:20px;background:silver"><col span="2" style="background:gold">)html"
       u8R"html(<col style="background:pink"><tr><td>one<td>two<td>three</table>)html",
       u8R"html(<table style="margin:20px;background:silver">)html"
       u8R"html(<caption style="position:relative;top:10px;left:10px;background:pink">caption)html"
       u8R"html(</caption><tr><td>one<td>two</table>)html"});
  }

  TEST_CASE("FragmentPainting: table parts where the render tree is wrong",
            "[FragmentPainting][css2:table-layers]")
  {
    // Rows and row groups are offset by `position: relative`, and a cell offset by it takes its row's
    // background with it.
    CheckScenesPaintLike(
      "relative-rows",
      {{u8R"html(<table style="margin:20px;background:silver">)html"
        u8R"html(<tr style="background:gold;position:relative;top:10px;left:10px"><td>one<td>two<tr>)html"
        u8R"html(<td>three<td>four</table>)html",
        u8R"html(<table style="margin:20px;background:silver"><tr>)html"
        u8R"html(<td style="position:relative;background:gold;top:10px;left:10px">one)html"
        u8R"html(<td style="position:relative;background:gold;top:10px;left:10px">two<tr><td>three)html"
        u8R"html(<td>four</table>)html"},
       {u8R"html(<table style="margin:20px;background:silver"><tr style="background:gold"><td>one)html"
        u8R"html(<td style="position:relative;left:10px">two</table>)html",
        u8R"html(<table style="margin:20px;background:silver"><tr><td style="background:gold">one)html"
        u8R"html(<td style="position:relative;left:10px;background:gold">two</table>)html"}});
    // A hidden row has no background in its visible cells.
    CheckScenesPaintLike(
      "hidden-rows",
      {{u8R"html(<table style="margin:20px;background:silver">)html"
        u8R"html(<tr style="visibility:hidden;background:gold"><td>one)html"
        u8R"html(<td style="visibility:visible">two<tr style="background:pink"><td>three)html"
        u8R"html(<td style="visibility:hidden">four</table>)html",
        u8R"html(<table style="margin:20px;background:silver"><tr style="color:transparent"><td>one)html"
        u8R"html(<td style="color:black">two<tr><td style="background:pink">three)html"
        u8R"html(<td style="color:transparent">four</table>)html"}});
    // An image is positioned once in the whole of a row, row group, column or column group.
    CheckScenesPaintLike(
      "row-and-column-images",
      {{u8R"html(<style>td{width:50px;height:20px;padding:0}table{border-spacing:10px}</style>)html"
        u8R"html(<table style="background:silver">)html"
        u8R"html(<tr style="background:linear-gradient(90deg,red,blue)"><td><td><td>)html"
        u8R"html(<tr style="background:linear-gradient(45deg,red,blue)"><td colspan=2><td></table>)html",
        u8R"html(<style>b{position:absolute;width:50px;height:20px}</style>)html"
        u8R"html(<div style="position:relative;background:silver;width:190px;height:70px">)html"
        u8R"html(<b style="left:10px;top:10px;width:50px;background:linear-gradient(90deg,red,blue) )html"
        u8R"html(0px 0px/170px 20px no-repeat"></b>)html"
        u8R"html(<b style="left:70px;top:10px;width:50px;background:linear-gradient(90deg,red,blue) )html"
        u8R"html(-60px 0px/170px 20px no-repeat"></b>)html"
        u8R"html(<b style="left:130px;top:10px;width:50px;background:linear-gradient(90deg,red,blue) )html"
        u8R"html(-120px 0px/170px 20px no-repeat"></b>)html"
        u8R"html(<b style="left:10px;top:40px;width:110px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(0 0/170px 20px"></b><b style="left:130px;top:40px;)html"
        u8R"html(background:linear-gradient(45deg,red,blue) -120px 0/170px 20px"></b></div>)html"},
       {u8R"html(<style>td{width:50px;height:20px;padding:0}table{border-spacing:10px}</style>)html"
        u8R"html(<table style="background:silver">)html"
        u8R"html(<tbody style="background:linear-gradient(45deg,red,blue)"><tr><td><td><tr>)html"
        u8R"html(<td colspan=2></table>)html",
        u8R"html(<style>b{position:absolute;width:50px;height:20px}</style>)html"
        u8R"html(<div style="position:relative;background:silver;width:130px;height:70px">)html"
        u8R"html(<b style="left:10px;top:10px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(0px 0px/110px 50px no-repeat"></b>)html"
        u8R"html(<b style="left:70px;top:10px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(-60px 0px/110px 50px no-repeat"></b>)html"
        u8R"html(<b style="left:10px;top:40px;width:110px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(0px -30px/110px 50px no-repeat"></b></div>)html"},
       {u8R"html(<style>td{width:50px;height:20px;padding:0}table{border-spacing:10px}</style>)html"
        u8R"html(<table style="background:silver">)html"
        u8R"html(<col style="background:linear-gradient(45deg,red,blue)">)html"
        u8R"html(<col style="background:linear-gradient(red,blue)"><tr><td><td><tr><td><td></table>)html",
        u8R"html(<style>b{position:absolute;width:50px;height:20px}</style>)html"
        u8R"html(<div style="position:relative;background:silver;width:130px;height:70px">)html"
        u8R"html(<b style="left:10px;top:10px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(0px 0px/50px 50px no-repeat"></b>)html"
        u8R"html(<b style="left:10px;top:40px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(0px -30px/50px 50px no-repeat"></b>)html"
        u8R"html(<b style="left:70px;top:10px;background:linear-gradient(red,blue) 0 0/50px 50px"></b>)html"
        u8R"html(<b style="left:70px;top:40px;background:linear-gradient(red,blue) 0 -30px/50px 50px">)html"
        u8R"html(</b></div>)html"},
       {u8R"html(<style>td{width:50px;height:20px;padding:0}table{border-spacing:10px}</style>)html"
        u8R"html(<table style="background:silver">)html"
        u8R"html(<colgroup style="background:linear-gradient(45deg,red,blue)"><col><col></colgroup>)html"
        u8R"html(<tr><td><td><tr><td><td></table>)html",
        u8R"html(<style>b{position:absolute;width:50px;height:20px}</style>)html"
        u8R"html(<div style="position:relative;background:silver;width:130px;height:70px">)html"
        u8R"html(<b style="left:10px;top:10px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(0px 0px/110px 50px no-repeat"></b>)html"
        u8R"html(<b style="left:70px;top:10px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(-60px 0px/110px 50px no-repeat"></b>)html"
        u8R"html(<b style="left:10px;top:40px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(0px -30px/110px 50px no-repeat"></b>)html"
        u8R"html(<b style="left:70px;top:40px;width:50px;background:linear-gradient(45deg,red,blue) )html"
        u8R"html(-60px -30px/110px 50px no-repeat"></b></div>)html"}});
  }

  TEST_CASE("FragmentPainting: blended elements in groups match the render tree's",
            "[FragmentPainting][compositing-1:isolation]")
  {
    // An element blends with what's in the stacking context it's in, and no further.
    CheckScenesMatchRenderTree(
      "isolated-blending",
      {u8R"html(<div style="background:gold;padding:20px"><div style="isolation:isolate;padding:10px">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="background:gold;padding:20px"><div style="translate:5px;padding:10px">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="background:gold;padding:20px">)html"
       u8R"html(<div style="position:relative;z-index:0;padding:10px">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="background:gold;padding:20px"><div style="position:relative;padding:10px">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="background:gold;padding:20px">)html"
       u8R"html(<div style="will-change:opacity;padding:10px">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="background:gold;padding:10px;display:flex">)html"
       u8R"html(<div style="z-index:0;padding:10px">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="background:gold;padding:10px">)html"
       u8R"html(<div style="mask:linear-gradient(black,transparent)">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div></div>)html",
       u8R"html(<div style="background:gold;padding:10px"><div style="position:fixed">)html"
       u8R"html(<div style="mix-blend-mode:multiply;background:teal;width:60px;height:60px"></div>)html"
       u8R"html(</div>text</div>)html"});
    // In SVG too, where a transform doesn't make one.
    CheckScenesMatchRenderTree(
      "isolated-blending-svg",
      {u8R"html(<div style="background:gold;padding:20px">)html"
       u8R"html(<svg width="100" height="80" style="background:pink;display:block">)html"
       u8R"html(<rect x="10" y="10" width="60" height="60" fill="teal" )html"
       u8R"html(style="mix-blend-mode:multiply"/></svg></div>)html",
       u8R"html(<div style="background:gold;padding:20px">)html"
       u8R"html(<svg width="100" height="80" style="background:pink;float:left">)html"
       u8R"html(<rect x="10" y="10" width="60" height="60" fill="teal" )html"
       u8R"html(style="mix-blend-mode:multiply"/></svg></div>)html",
       u8R"html(<div style="background:gold;padding:20px">)html"
       u8R"html(<svg width="100" height="80" style="background:pink;position:relative">)html"
       u8R"html(<rect x="10" y="10" width="60" height="60" fill="teal" )html"
       u8R"html(style="mix-blend-mode:multiply"/></svg></div>)html",
       u8R"html(<svg width="200" height="150"><rect width="200" height="150" fill="gold"/>)html"
       u8R"html(<g transform="translate(20)">)html"
       u8R"html(<rect x="10" y="10" width="60" height="60" fill="teal" )html"
       u8R"html(style="mix-blend-mode:multiply"/></g></svg>)html",
       u8R"html(<svg width="200" height="150"><rect width="200" height="150" fill="gold"/>)html"
       u8R"html(<svg width="100" height="100" style="overflow:visible">)html"
       u8R"html(<rect x="10" y="10" width="60" height="60" fill="teal" )html"
       u8R"html(style="mix-blend-mode:multiply"/></svg></svg>)html"});
  }

  TEST_CASE("FragmentPainting: SVG's stacking contexts isolate the blending in them",
            "[FragmentPainting][SVG][svg2:EstablishingStackingContex]")
  {
    // An outermost `<svg>`, a clipped group, a `use` and an inner `<svg>` that clips. (The render tree and
    // Chrome don't isolate them all.)
    CheckScenesPaintLike(
      "svg-isolation",
      {{u8R"html(<div style="background:gold;padding:20px">)html"
        u8R"html(<svg width="100" height="80" style="background:pink">)html"
        u8R"html(<rect x="10" y="10" width="60" height="60" fill="teal" )html"
        u8R"html(style="mix-blend-mode:multiply"/></svg></div>)html",
        u8R"html(<div style="background:gold;padding:20px">)html"
        u8R"html(<svg width="100" height="80" style="background:pink">)html"
        u8R"html(<rect x="10" y="10" width="60" height="60" fill="rgb(0 96 102)"/></svg></div>)html"},
       {u8R"html(<div style="background:gold;padding:20px">)html"
        u8R"html(<svg width=100 height=80 style=display:block>)html"
        u8R"html(<rect x=10 y=10 width=60 height=60 fill=teal style=mix-blend-mode:multiply /></svg>)html"
        u8R"html(</div>)html",
        u8R"html(<div style="background:gold;padding:20px">)html"
        u8R"html(<svg width=100 height=80 style=display:block>)html"
        u8R"html(<rect x=10 y=10 width=60 height=60 fill=teal /></svg></div>)html"},
       {u8R"html(<svg width=200 height=150><rect width=200 height=150 fill=gold />)html"
        u8R"html(<g style=clip-path:inset(0)>)html"
        u8R"html(<rect x=10 y=10 width=60 height=60 fill=teal style=mix-blend-mode:multiply /></g>)html"
        u8R"html(</svg>)html",
        u8R"html(<svg width=200 height=150><rect width=200 height=150 fill=gold />)html"
        u8R"html(<g style=clip-path:inset(0)><rect x=10 y=10 width=60 height=60 fill=teal /></g></svg>)html"},
       {u8R"html(<svg width=200 height=150><rect width=200 height=150 fill=gold />)html"
        u8R"html(<svg width=100 height=100>)html"
        u8R"html(<rect x=10 y=10 width=60 height=60 fill=teal style=mix-blend-mode:multiply /></svg>)html"
        u8R"html(</svg>)html",
        u8R"html(<svg width=200 height=150><rect width=200 height=150 fill=gold />)html"
        u8R"html(<svg width=100 height=100><rect x=10 y=10 width=60 height=60 fill=teal /></svg></svg>)html"},
       {u8R"html(<svg width=200 height=150><defs>)html"
        u8R"html(<rect id=r x=10 y=10 width=60 height=60 fill=teal style=mix-blend-mode:multiply />)html"
        u8R"html(</defs><rect width=200 height=150 fill=gold /><use href=#r x=50 /></svg>)html",
        u8R"html(<svg width=200 height=150><rect width=200 height=150 fill=gold />)html"
        u8R"html(<rect x=60 y=10 width=60 height=60 fill=teal /></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: a hidden svg paints what's visible in it",
            "[FragmentPainting][SVG][svg2:VisibilityControl]")
  {
    // The render tree paints none of it.
    CheckScenesPaintLike(
      "hidden-svg",
      {{u8R"html(<svg width="200" height="150" style="visibility:hidden;background:pink">)html"
        u8R"html(<rect x="10" y="10" width="60" height="60" fill="teal"/>)html"
        u8R"html(<rect x="80" y="10" width="60" height="60" fill="gold" visibility="visible"/></svg>)html",
        u8R"html(<svg width="200" height="150">)html"
        u8R"html(<rect x="80" y="10" width="60" height="60" fill="gold"/></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: inline boxes painted as layers hold what's in them",
            "[FragmentPainting][css-position-4:painting-order]")
  {
    // An inline box's opacity, filter, blend mode or mask is for the blocks and floats in it too, and the
    // blocks' outlines. (The render tree leaves floats out, and cuts a pixel off the bottom.)
    CheckScenesPaintLike(
      "inline-layer-effects",
      {{u8R"html(<div style="background:gold;padding:10px;color:transparent">)html"
        u8R"html(<span style="opacity:.5;padding:10px">)html"
        u8R"html(<span style="mix-blend-mode:multiply;background:teal">text</span></span></div>)html",
        u8R"html(<div style="background:gold;padding:10px;color:transparent">)html"
        u8R"html(<span style="padding:10px"><span style="background:rgb(0 128 128/50%)">text</span>)html"
        u8R"html(</span></div>)html"},
       {u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div>some <span style="opacity:.5;background:gold">text)html"
        u8R"html(<div style="background:teal;height:20px">block</div>more</span> after</div>)html",
        u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div>some <span style="background:rgb(255 215 0/50%)">text)html"
        u8R"html(<div style="background:rgb(0 128 128/50%);height:20px">block</div>more</span> after)html"
        u8R"html(</div>)html"},
       {u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div>some <span style="filter:invert(1);background:gold">text)html"
        u8R"html(<div style="background:teal;height:20px">block</div>more</span> after</div>)html",
        u8R"html(<style>body{color:transparent}</style><div>some <span style="background:#0028ff">text)html"
        u8R"html(<div style="background:#ff7f7f;height:20px">block</div>more</span> after</div>)html"},
       {u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div style="background:pink">some <span style="mix-blend-mode:multiply;)html"
        u8R"html(background:gold">text<div style="background:teal;height:20px">block</div>more)html"
        u8R"html(</span> after</div>)html",
        u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div style="background:pink">some <span style="background:rgb(255 162 0)">text)html"
        u8R"html(<div style="background:rgb(0 96 102);height:20px">block</div>more</span> after</div>)html"},
       {u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div>some <span style="mask:linear-gradient(black,black);background:gold">text)html"
        u8R"html(<div style="background:teal;height:20px">block</div>more</span> after</div>)html",
        u8R"html(<style>body{color:transparent}</style><div>some <span style="background:gold">text)html"
        u8R"html(<div style="background:teal;height:20px">block</div>more</span> after</div>)html"},
       {u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div>some <span style="opacity:.5;background:gold">text)html"
        u8R"html(<div style="float:left;background:teal;height:20px">block</div>more</span> after)html"
        u8R"html(</div>)html",
        u8R"html(<style>body{color:transparent}</style>)html"
        u8R"html(<div>some <span style="background:rgb(255 215 0/50%)">text)html"
        u8R"html(<div style="float:left;background:rgb(0 128 128/50%);height:20px">block</div>more)html"
        u8R"html(</span> after</div>)html"},
       {u8R"html(<style>body{color:transparent}</style><div><span style="opacity:.5">)html"
        u8R"html(<div style="background:teal;height:30px;outline:2px solid red;)html"
        u8R"html(outline-offset:-4px">block)html"
        u8R"html(<div style="float:right;background:blue;width:20px;height:18px"></div></div></span>)html"
        u8R"html(</div>)html",
        u8R"html(<style>body{color:transparent}</style><div>)html"
        u8R"html(<div style="background:rgb(127 191 191);height:30px;outline:2px solid rgb(255 127 )html"
        u8R"html(127);outline-offset:-4px">block)html"
        u8R"html(<div style="float:right;background:rgb(127 127 255);width:20px;height:18px"></div>)html"
        u8R"html(</div></div>)html"}});
    // They move with a relatively positioned one. (Floats don't in the render tree.)
    CheckScenesPaintLike(
      "inline-layer-offsets",
      {{u8R"html(<div><span style="position:relative;left:20px">)html"
        u8R"html(<div style="float:left;background:teal;width:30px;height:20px"></div>x</span></div>)html",
        u8R"html(<div><span style="position:relative;left:20px">x</span>)html"
        u8R"html(<div style="position:absolute;left:28px;top:8px;background:teal;width:30px;)html"
        u8R"html(height:20px"></div></div><style>span{padding-left:30px}</style>)html"},
       {u8R"html(<div><span style="position:relative;left:20px">x)html"
        u8R"html(<div style="position:relative;left:30px;background:teal;width:30px;height:20px">)html"
        u8R"html(</div></span></div>)html",
        u8R"html(<div><span style="position:relative;left:20px">x</span>)html"
        u8R"html(<div style="margin-left:50px;background:teal;width:30px;height:20px"></div></div>)html"},
       {u8R"html(<div style="width:200px">)html"
        u8R"html(<span style="position:relative;left:10px;background:gold">text)html"
        u8R"html(<div style="background:teal;height:20px">block)html"
        u8R"html(<div style="float:right;background:blue;width:20px;height:30px"></div></div></span>)html"
        u8R"html(</div>)html",
        u8R"html(<div style="width:200px"><span style="background:gold;margin-left:10px">text</span>)html"
        u8R"html(<div style="background:teal;height:20px;margin:0 -10px 0 10px">block)html"
        u8R"html(<div style="float:right;background:blue;width:20px;height:30px"></div></div></div>)html"}});
    // One inside another that isn't a stacking context is its stacking context's. (The render tree doesn't
    // paint the first.)
    CheckScenesPaintLike(
      "nested-inline-layers",
      {{u8R"html(<style>body{color:transparent}</style><div>)html"
        u8R"html(<span style="position:relative;background:gold">aa)html"
        u8R"html(<span style="opacity:.5;background:teal">bb</span>cc</span></div>)html",
        u8R"html(<style>body{color:transparent}</style><div><span style="background:gold">aa)html"
        u8R"html(<span style="background:rgb(0 128 128/50%)">bb</span>cc</span></div>)html"},
       {u8R"html(<style>body{color:transparent}</style><div>)html"
        u8R"html(<span style="opacity:.5;background:gold">aa)html"
        u8R"html(<span style="position:relative;background:teal">bb)html"
        u8R"html(<span style="position:relative;background:red">dd</span></span>cc</span></div>)html",
        u8R"html(<style>body{color:transparent}</style><div>)html"
        u8R"html(<span style="background:rgb(255 215 0/50%)">aa)html"
        u8R"html(<span style="background:rgb(127 191 191)">bb)html"
        u8R"html(<span style="background:rgb(255 127 127)">dd</span></span>cc</span></div>)html"}});
  }

  TEST_CASE("FragmentPainting: layers on lines match the render tree's",
            "[FragmentPainting][css-position-4:painting-order]")
  {
    // Those of the inline boxes, inline-blocks, floats, blocks and absolutely positioned boxes on a block
    // container's lines are painted in tree order.
    CheckScenesMatchRenderTree(
      "line-layers",
      {u8R"html(<div><span style="display:inline-block;position:relative;background:gold">AAAA</span>)html"
       u8R"html(<span style="position:relative;left:-20px;background:teal">BBBB</span></div>)html",
       u8R"html(<div><span style="position:relative;background:teal">BBBB</span>)html"
       u8R"html(<span style="display:inline-block;position:relative;left:-20px;background:gold">AAAA)html"
       u8R"html(</span></div>)html",
       u8R"html(<div><div style="position:relative;float:left;background:gold;width:60px;height:20px">)html"
       u8R"html(</div><span style="display:inline-block;position:relative;left:-20px;)html"
       u8R"html(background:teal">BBBB</span></div>)html",
       u8R"html(<div><div style="position:absolute;background:gold;width:60px;height:20px"></div>)html"
       u8R"html(<span style="display:inline-block;position:relative;left:40px;background:teal">BBBB)html"
       u8R"html(</span></div>)html",
       u8R"html(<div><div style="position:absolute;background:gold;width:60px;height:20px"></div>)html"
       u8R"html(<span style="position:relative;left:40px;background:teal">BBBB</span></div>)html",
       u8R"html(<div><span style="position:relative;left:40px;background:teal">BBBB</span>)html"
       u8R"html(<div style="position:absolute;background:gold;width:60px;height:20px"></div></div>)html",
       u8R"html(<div><span style="display:inline-block;position:relative;background:teal">BBBB</span>)html"
       u8R"html(<div style="position:absolute;top:8px;background:gold;width:20px;height:20px"></div>)html"
       u8R"html(</div>)html",
       u8R"html(<div><span>x<div style="position:relative;background:gold;height:20px;)html"
       u8R"html(margin-bottom:-10px">block</div></span>)html"
       u8R"html(<span style="position:relative;background:teal">BBBB</span></div>)html",
       u8R"html(<div><span>x<span style="position:relative;background:teal">BBBB</span>)html"
       u8R"html(<div style="position:relative;background:gold;height:20px;margin-top:-10px">block)html"
       u8R"html(</div></span></div>)html",
       u8R"html(<div dir="rtl"><span style="display:inline-block;position:relative;)html"
       u8R"html(background:gold">AAAA</span>)html"
       u8R"html(<span style="display:inline-block;position:relative;right:-20px;background:teal">BBBB)html"
       u8R"html(</span></div>)html",
       u8R"html(<div><span style="position:relative;left:20px">x)html"
       u8R"html(<span style="position:relative;left:30px">y)html"
       u8R"html(<div style="position:absolute;background:teal;width:30px;height:20px"></div></span>)html"
       u8R"html(</span></div>)html",
       u8R"html(<div><span style="position:relative;left:20px">x)html"
       u8R"html(<div style="position:relative;left:30px;background:teal;width:30px;height:20px"></div>)html"
       u8R"html(</span></div>)html",
       u8R"html(<div><span style="position:relative;background:gold">aa)html"
       u8R"html(<span style="position:relative;background:teal">bb</span>cc</span></div>)html",
       u8R"html(<div><span style="position:relative;background:gold">aa)html"
       u8R"html(<span style="position:relative;top:5px;z-index:-1;background:teal">bb</span>cc</span>)html"
       u8R"html(</div>)html",
       u8R"html(<div><span style="position:relative;background:gold">aa)html"
       u8R"html(<span style="position:relative;background:teal">bb)html"
       u8R"html(<span style="position:relative;background:red">dd</span></span>cc</span></div>)html",
       u8R"html(<div><span style="position:relative;background:gold">aa)html"
       u8R"html(<div style="float:left;opacity:.5;background:teal">bb</div>cc</span></div>)html",
       u8R"html(<div><span style="position:relative;background:gold">aa)html"
       u8R"html(<span style="display:inline-block;position:relative;background:teal">bb</span>cc)html"
       u8R"html(</span></div>)html",
       u8R"html(<div><span style="position:relative;z-index:1;background:gold">aa)html"
       u8R"html(<span style="position:relative;z-index:-1;left:-10px;background:teal">bb</span>cc)html"
       u8R"html(</span></div>)html",
       u8R"html(<div>some <span style="position:relative;background:gold">text)html"
       u8R"html(<div style="background:teal;height:20px">block)html"
       u8R"html(<div style="position:absolute;right:0;top:0;background:blue;width:20px;height:30px">)html"
       u8R"html(</div></div>more</span> after</div>)html"});
  }

  TEST_CASE("FragmentPainting: flex and grid items' layers are painted in their order",
            "[FragmentPainting][css-flexbox-1:painting]")
  {
    // The render tree paints them in tree order.
    CheckScenesPaintLike(
      "ordered-layers",
      {{u8R"html(<div style="display:flex">)html"
        u8R"html(<div style="position:relative;order:2;background:gold;width:60px;height:20px;)html"
        u8R"html(margin-left:-20px"></div>)html"
        u8R"html(<div style="position:relative;order:1;background:teal;width:60px;height:20px"></div>)html"
        u8R"html(</div>)html",
        u8R"html(<div style="display:flex">)html"
        u8R"html(<div style="position:relative;background:teal;width:60px;height:20px"></div>)html"
        u8R"html(<div style="position:relative;background:gold;width:60px;height:20px;)html"
        u8R"html(margin-left:-20px"></div></div>)html"},
       {u8R"html(<div style="display:grid;grid:20px/60px 60px">)html"
        u8R"html(<div style="position:relative;order:2;background:gold;margin-left:-20px"></div>)html"
        u8R"html(<div style="position:relative;order:1;background:teal"></div></div>)html",
        u8R"html(<div style="display:grid;grid:20px/60px 60px">)html"
        u8R"html(<div style="position:relative;background:teal"></div>)html"
        u8R"html(<div style="position:relative;background:gold;margin-left:-20px"></div></div>)html"}});
  }

  TEST_CASE("FragmentPainting: blocks in inline boxes are painted between the lines around them",
            "[FragmentPainting][css2:painting-order]")
  {
    // The background of the line after it covers its text.
    CheckScenesMatchRenderTree(
      "block-between-lines",
      {u8R"html(<div>some <span style="position:relative;z-index:-1;background:gold">text)html"
       u8R"html(<div style="background:teal;height:20px;margin-bottom:-10px">block</div>more)html"
       u8R"html(</span> after</div>)html"});
  }

  TEST_CASE("FragmentPainting: an inline box's background leaves out the lines of the blocks in it",
            "[FragmentPainting][css-break-3:break-decoration]")
  {
    // Its borders and padding go on its first or last piece, or on every piece when they're cloned.
    CheckScenesMatchRenderTree(
      "inline-box-around-block",
      {u8R"html(<div><span style="border:2px solid blue;padding:0 5px;border-radius:8px;)html"
       u8R"html(background:gold">aaaa<div style="height:10px"></div>bbbb</span></div>)html",
       u8R"html(<div><span style="box-decoration-break:clone;border:2px solid blue;padding:0 5px;)html"
       u8R"html(background:linear-gradient(to right,red,blue)">aaaaaaaa<div style="height:10px">)html"
       u8R"html(</div>bbbbbbbb</span></div>)html"});
    // An image runs along its own pieces only. (The render tree counts the block's line too.)
    CheckScenesPaintLike(
      "inline-strip-around-block",
      {{u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style><div>)html"
        u8R"html(<span style="background:linear-gradient(to right,red,blue)"><i></i>)html"
        u8R"html(<div style="height:10px"></div><i></i></span></div>)html",
        u8R"html(<style>i{display:inline-block;inline-size:50px;block-size:10px}</style><div>)html"
        u8R"html(<span style="background:linear-gradient(to right,red,#7f007f)"><i></i></span>)html"
        u8R"html(<div style="height:10px"></div>)html"
        u8R"html(<span style="background:linear-gradient(to right,#7f007f,blue)"><i></i></span></div>)html"}});
  }

  TEST_CASE("FragmentPainting: root elements out of flow match the render tree's",
            "[FragmentPainting][css-position-3:abspos-layout]")
  {
    // Absolutely positioned, fixed and floated ones, and of every kind.
    CheckScenesMatchRenderTree(
      "root-out-of-flow",
      {u8R"html(<style>html{display:flex;position:absolute;left:10px;right:20px;top:30px;bottom:40px;)html"
       u8R"html(border:5px dashed black}</style>text)html",
       u8R"html(<style>html{display:flex}</style>text)html",
       u8R"html(<style>html{display:flex;position:relative}</style>text)html",
       u8R"html(<style>html{position:absolute;left:10px;right:20px;top:30px;bottom:40px;border:5px )html"
       u8R"html(dashed black}</style>text)html",
       u8R"html(<style>html{display:grid;position:fixed;left:10px;right:20px;top:30px;bottom:40px;)html"
       u8R"html(border:5px dashed black}</style>text)html",
       u8R"html(<style>html{display:inline-block}</style>text)html",
       u8R"html(<style>html{float:left;background:gold}</style>text)html",
       u8R"html(<style>html{display:table;background:gold}</style>text)html"});
  }

  TEST_CASE("FragmentPainting: canvases match the render tree's",
            "[FragmentPainting][html:the-canvas-element][css-images-3:the-object-fit]")
  {
    // Four colours in a canvas of 8 by 4 pixels, or the size it says, in its content box as `object-fit` and
    // `object-position` have it, scaled as `image-rendering` says. A canvas nothing asked a context of is
    // transparent.
    auto draw = [](web::Document &document)
    {
      auto canvases = document.GetElementsByTagName(u8"canvas");
      for (size_t index = 0; index < canvases->Length(); ++index)
      {
        auto &canvas = Downcast<web::HTMLCanvasElement>(*canvases->Item(index));
        if (canvas.HasAttribute(u8"empty"))
        {
          continue;
        }
        auto context = canvas.GetContext2d();
        REQUIRE(context);
        auto width = canvas.Width() / 2.;
        auto height = canvas.Height() / 2.;
        context->SetFillStyle(web::DOMString(u8"red"));
        context->FillRect(0, 0, width, height);
        context->SetFillStyle(web::DOMString(u8"lime"));
        context->FillRect(width, 0, width, height);
        context->SetFillStyle(web::DOMString(u8"blue"));
        context->FillRect(0, height, width, height);
        context->SetFillStyle(web::DOMString(u8"rgb(0 0 0 / 50%)"));
        context->FillRect(width, height, width, height);
      }
    };
    CheckFragmentPaintingMatchesRenderTree(
      "canvases",
      u8R"html(<!DOCTYPE html><style>canvas { background: silver }</style><canvas width=40 height=40></canvas>)html"
      u8R"html(<canvas width=8 height=4 style="width: 60px; height: 60px"></canvas><canvas width=8 height=4 )html"
      u8R"html(style="width: 60px; height: 60px; image-rendering: pixelated"></canvas><canvas empty width=40 )html"
      u8R"html(height=40></canvas><br><canvas width=40 height=40 style="border: 3px solid; padding: 5px; )html"
      u8R"html(border-radius: 15px"></canvas><canvas width=40 height=40 style="opacity: .5"></canvas>)html"
      u8R"html(<canvas width=40 height=40 style="visibility: hidden"></canvas><canvas width=40 height=40 )html"
      u8R"html(style="transform: rotate(20deg); margin: 10px"></canvas>)html",
      {}, draw);
    CheckFragmentPaintingMatchesRenderTree(
      "canvases fitted",
      u8R"html(<!DOCTYPE html><style>canvas { width: 50px; height: 60px; background: silver; image-rendering: )html"
      u8R"html(pixelated }</style><canvas width=8 height=4 style="object-fit: contain"></canvas><canvas width=8 )html"
      u8R"html(height=4 style="object-fit: cover"></canvas><canvas width=80 height=40 style="object-fit: none">)html"
      u8R"html(</canvas><canvas width=80 height=40 style="object-fit: scale-down"></canvas><canvas width=20 )html"
      u8R"html(height=10 style="object-fit: scale-down"></canvas><br><canvas width=8 height=4 )html"
      u8R"html(style="object-fit: contain; object-position: 0 0"></canvas><canvas width=80 height=40 )html"
      u8R"html(style="object-fit: none; object-position: right 10px bottom 5px; padding: 4px"></canvas><canvas )html"
      u8R"html(width=80 height=40 style="object-fit: none; object-position: 50px 0; border-radius: 20px"></canvas>)html",
      {}, draw);
    CheckFragmentPaintingMatchesRenderTree(
      "canvases positioned",
      u8R"html(<!DOCTYPE html><style>body { margin: 4.4px } canvas { background: silver }</style><canvas width=40 )html"
      u8R"html(height=20 style="float: right; margin: 3.3px"></canvas><canvas width=40 height=20 )html"
      u8R"html(style="position: absolute; top: 50.5px; left: 60.3px"></canvas><div style="display: flex; height: )html"
      u8R"html(40px"><canvas width=8 height=4></canvas><canvas width=8 height=4 style="flex: 1"></canvas></div>)html"
      u8R"html(<div style="writing-mode: vertical-rl"><canvas width=40 height=20 style="display: block; margin: )html"
      u8R"html(5px; outline: 2px solid lime"></canvas></div>)html",
      {}, draw);
  }

  TEST_CASE("FragmentPainting: right-to-left inline boxes' edges match the render tree's",
            "[FragmentPainting][css-writing-modes-4]")
  {
    CheckScenesMatchRenderTree(
      "right-to-left inline edges",
      {u8R"html(<style>i { background: lime; border: solid; border-width: 1px 6px 3px 2px; border-color: red blue )html"
       u8R"html(green orange; border-radius: 4px 0 0 9px; padding: 0 9px 0 3px; margin: 0 2px 0 12px }</style><div )html"
       u8R"html(dir=rtl style="width: 90px">aa <i>bb cc dd ee ff</i> gg</div>)html",
       u8R"html(<style>i { background: linear-gradient(to right, yellow, lime); border: solid; border-width: 1px 6px )html"
       u8R"html(3px 2px; padding: 0 9px 0 3px; margin: 0 2px 0 12px }</style><div style="width: 90px">aa <i dir=rtl>)html"
       u8R"html(bb cc dd ee ff</i> gg</div><div dir=rtl style="width: 90px">aa <i dir=ltr>bb cc dd ee ff</i> gg</div>)html",
       u8R"html(<style>i { background: lime; border: solid; border-width: 1px 6px 3px 2px; padding: 0 9px 0 3px; )html"
       u8R"html(box-decoration-break: clone; box-shadow: 2px 2px gray }</style><div dir=rtl style="width: 120px">aa )html"
       u8R"html(<i>bb cc dd ee ff</i> gg</div>)html",
       u8R"html(<style>i { background: lime; border: solid; border-width: 6px 1px 2px 3px; padding: 9px 0 3px }</style>)html"
       u8R"html(<div dir=rtl style="writing-mode: vertical-rl; height: 90px">aa <i>bb cc dd ee</i> gg</div>)html"});
  }

  TEST_CASE("FragmentPainting: CSS filters match the render tree's",
            "[FragmentPainting][filter-effects-1:FilterProperty]")
  {
    // Of a box's shadows, outlines, border images, text and its decorations, emphasis marks and annotations,
    // markers, columns and rules, fieldsets, inline boxes, and the layers and clipped content in it.
    CheckScenesMatchRenderTree(
      "filters",
      {u8R"html(<div style="filter:blur(1px);width:60px;height:40px;margin:40px;background:gold;)html"
       u8R"html(box-shadow:0 0 20px 5px red"></div>)html",
       u8R"html(<div style="filter:blur(1px);margin:40px"><div style="width:60px;height:40px;)html"
       u8R"html(background:gold;box-shadow:20px 20px 5px red"></div></div>)html",
       u8R"html(<div style="filter:opacity(.5);width:60px;height:40px;margin:40px;background:gold;)html"
       u8R"html(outline:10px solid teal"></div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:40px;font:italic 60px 'Liberation Serif';)html"
       u8R"html(line-height:20px;width:60px">fjg</div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:40px;font:30px 'Liberation Serif';width:160px;)html"
       u8R"html(text-shadow:30px 30px 2px red">Shadow</div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:40px;font:30px 'Liberation Serif';width:160px;)html"
       u8R"html(text-decoration:underline 8px red;text-underline-offset:12px">Under</div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:40px;border:10px solid;)html"
       u8R"html(border-image:linear-gradient(red,blue) 10 / 10px / 20px;width:60px;height:40px">)html"
       u8R"html(</div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:10px;width:60px;height:40px;overflow:hidden;)html"
       u8R"html(background:gold"><div style="width:200px;height:200px;background:teal"></div></div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:10px;width:200px;columns:3;column-gap:10px;)html"
       u8R"html(height:60px;background:gold">Some text in the columns of a filtered box that has )html"
       u8R"html(more columns than it can fit in its width, of course, by some way</div>)html",
       u8R"html(<div style="filter:drop-shadow(10px 10px 0 red);margin:40px;width:60px;height:40px;)html"
       u8R"html(background:gold;outline:4px solid teal;outline-offset:6px"></div>)html",
       u8R"html(<div style="filter:blur(3px);margin:40px"><p style="margin:0;)html"
       u8R"html(font:20px 'Liberation Sans'"><span style="outline:6px solid teal;)html"
       u8R"html(box-shadow:10px 10px red">Inline</span></p></div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:40px;width:60px;height:40px;background:gold;)html"
       u8R"html(position:relative"><div style="position:absolute;left:80px;top:-20px;width:40px;)html"
       u8R"html(height:30px;background:red;box-shadow:5px 5px teal"></div></div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:40px;width:60px;height:40px">)html"
       u8R"html(<ul style="margin:0;padding:0;font:16px 'Liberation Sans'"><li>Item</ul></div>)html",
       u8R"html(<div style="filter:grayscale(1);margin:40px;width:100px;)html"
       u8R"html(font:20px/1 'Liberation Sans'"><ruby>base<rt>annotation</ruby> <em )html"
       u8R"html(style="text-emphasis:sesame red;font-style:normal">marks</em></div>)html",
       u8R"html(<fieldset style="filter:drop-shadow(5px 5px 0 red);margin:20px;width:100px;)html"
       u8R"html(overflow:hidden;height:40px;font:16px 'Liberation Sans'"><legend>Legend</legend>)html"
       u8R"html(<div style="width:200px;height:100px;background:gold"></div></fieldset>)html",
       u8R"html(<div style="filter:drop-shadow(10px 10px 0 red);margin:20px;width:200px;columns:3;)html"
       u8R"html(column-gap:20px;column-rule:4px solid teal;)html"
       u8R"html(font:16px 'Liberation Sans'">Some text in the columns of a filtered box</div>)html",
       u8R"html(<div style="position:relative;z-index:0;filter:drop-shadow(10px 10px 0 red);)html"
       u8R"html(width:60px;height:40px;margin:30px;background:gold">)html"
       u8R"html(<div style="position:absolute;left:30px;top:20px;width:60px;height:40px;)html"
       u8R"html(background:teal;z-index:-1"></div><div style="position:relative;left:80px;width:20px;)html"
       u8R"html(height:20px;background:blue"></div></div>)html"});
  }

  TEST_CASE("FragmentPainting: filters apply to all that their box paints",
            "[FragmentPainting][filter-effects-1:FilterProperty]")
  {
    // The render tree cuts off transformed children, what they cast, and an inline box's shadows and
    // outlines.
    CheckScenesPaintLike(
      "filtered-overflow",
      {{u8R"html(<div style="filter:opacity(.5);margin:40px;width:60px">)html"
        u8R"html(<div style="width:60px;height:40px;background:gold;transform:scale(1.5)"></div>)html"
        u8R"html(</div>)html",
        u8R"html(<div style="opacity:.5;margin:40px;width:60px">)html"
        u8R"html(<div style="width:60px;height:40px;background:gold;transform:scale(1.5)"></div>)html"
        u8R"html(</div>)html"},
       {u8R"html(<div style="filter:opacity(.5);margin:40px;width:60px">)html"
        u8R"html(<div style="width:60px;height:40px;background:gold;transform:translate(80px,20px)">)html"
        u8R"html(</div></div>)html",
        u8R"html(<div style="opacity:.5;margin:40px;width:60px">)html"
        u8R"html(<div style="width:60px;height:40px;background:gold;transform:translate(80px,20px)">)html"
        u8R"html(</div></div>)html"},
       {u8R"html(<div style="filter:grayscale(1);margin:40px;width:60px">)html"
        u8R"html(<div style="width:60px;height:40px;background:gold;)html"
        u8R"html(filter:drop-shadow(50px 30px 0 red)"></div></div>)html",
        u8R"html(<div style="margin:40px;width:60px"><div style="width:60px;height:40px;)html"
        u8R"html(background:#d0d0d0;filter:drop-shadow(50px 30px 0 #363636)"></div></div>)html"},
       {u8R"html(<span style="filter:grayscale(1);font:20px 'Liberation Sans';)html"
        u8R"html(box-shadow:10px 10px red;outline:5px solid teal">Inline filter</span>)html",
        u8R"html(<span style="font:20px 'Liberation Sans';box-shadow:10px 10px #363636;)html"
        u8R"html(outline:5px solid #656565">Inline filter</span>)html"}});
    // What's clipped off is filtered too, and may show once it's moved or blurred.
    CheckScenesMatchRenderTree(
      "filtered-clipped-content",
      {u8R"html(<div style="overflow:hidden;width:100px;height:100px">)html"
       u8R"html(<div style="filter:drop-shadow(-105px 0 0 green)">)html"
       u8R"html(<div style="width:50px;height:50px;position:relative;left:105px;background:red">)html"
       u8R"html(</div></div></div>)html",
       u8R"html(<div style="width:100px;height:100px;overflow:hidden">)html"
       u8R"html(<div style="width:200px;height:200px;margin-top:-50px;margin-left:-50px;)html"
       u8R"html(background:green;filter:blur(10px)"></div></div>)html",
       u8R"html(<div style="width:100px;height:60px;overflow:hidden">)html"
       u8R"html(<div style="width:80px;height:200px;margin-top:-50px;margin-left:-40px;)html"
       u8R"html(background:green;filter:drop-shadow(20px 0 5px red) grayscale(.5)"></div></div>)html",
       u8R"html(<div style="margin:-20px 0 0 -20px;width:60px;height:60px;)html"
       u8R"html(background:linear-gradient(red,blue);filter:blur(6px)"></div>)html"});
    // The clip's corners apply to what comes out. (The render tree leaves them square, and in another filter
    // only filters what shows.)
    CheckScenesPaintLike(
      "filtered-under-rounded-corners",
      {{u8R"html(<div style="width:100px;height:60px;overflow:hidden;border-radius:20px">)html"
        u8R"html(<div style="width:80px;height:200px;margin-top:-50px;margin-left:-40px;)html"
        u8R"html(background:green;filter:blur(8px)"></div></div>)html",
        u8R"html(<div style="width:100px;height:60px;overflow:hidden;border-radius:20px">)html"
        u8R"html(<div style="width:80px;height:200px;margin-top:-50px;margin-left:-40px;)html"
        u8R"html(position:relative;left:-500px;box-shadow:500px 0 16px green"></div></div>)html"},
       {u8R"html(<div style="width:100px;height:60px;overflow:hidden;border-radius:20px">)html"
        u8R"html(<div style="filter:blur(4px)"><div style="width:80px;height:200px;margin-top:-50px;)html"
        u8R"html(margin-left:-40px;background:green;filter:blur(4px)"></div></div></div>)html",
        u8R"html(<div style="width:100px;height:60px;overflow:hidden;border-radius:20px">)html"
        u8R"html(<div style="width:80px;height:200px;margin-top:-50px;margin-left:-40px;)html"
        u8R"html(position:relative;left:-500px;box-shadow:500px 0 11.3137px green"></div></div>)html"},
       {u8R"html(<div style="width:62px;height:60px;overflow:hidden;border-radius:0 20px 20px 0">)html"
        u8R"html(<div style="width:80px;height:200px;margin-top:-50px;margin-left:-40px;)html"
        u8R"html(background:green;filter:drop-shadow(20px 0 5px red)"></div></div>)html",
        u8R"html(<div style="width:62px;height:60px;overflow:hidden;border-radius:0 20px 20px 0">)html"
        u8R"html(<div style="width:80px;height:200px;margin-top:-50px;margin-left:-40px;)html"
        u8R"html(background:green;box-shadow:20px 0 10px red"></div></div>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG filters on SVG elements match the render tree's",
            "[FragmentPainting][filter-effects-1:FilterElement]")
  {
    // On shapes, groups, a `<use>`, an inner and an outermost `<svg>`, in patterns, markers, clip paths and
    // masks, under transforms and view boxes, with a clip path, mask and opacity; in chains, in box units,
    // with regions and subregions, and with invalid values.
    CheckScenesMatchRenderTree(
      "svg-filters",
      {u8R"html(<svg width="200" height="120"><rect x="20" y="20" width="60" height="40" fill="gold" )html"
       u8R"html(style="filter:blur(3px)"/><circle cx="140" cy="50" r="25" fill="teal" )html"
       u8R"html(style="filter:drop-shadow(8px 6px 2px red)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feFlood flood-color="teal" )html"
       u8R"html(flood-opacity=".5"/></filter><rect x="40" y="20" width="60" height="40" fill="gold" )html"
       u8R"html(filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" x="0" y="0" width="1" height="1">)html"
       u8R"html(<feGaussianBlur stdDeviation="6"/></filter><rect x="40" y="20" width="60" )html"
       u8R"html(height="40" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" filterUnits="userSpaceOnUse" x="10%" )html"
       u8R"html(y="10" width="50%" height="80"><feOffset dx="20" dy="10" result="o"/><feMerge>)html"
       u8R"html(<feMergeNode in="o"/><feMergeNode in="SourceGraphic"/></feMerge></filter>)html"
       u8R"html(<rect x="40" y="20" width="60" height="40" fill="gold" stroke="teal" )html"
       u8R"html(stroke-width="6" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" primitiveUnits="objectBoundingBox">)html"
       u8R"html(<feFlood x=".25" y=".25" width=".5" height=".5" flood-color="red" result="a"/>)html"
       u8R"html(<feMerge><feMergeNode in="SourceGraphic"/><feMergeNode in="a"/></feMerge></filter>)html"
       u8R"html(<rect x="40" y="20" width="80" height="60" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" primitiveUnits="objectBoundingBox">)html"
       u8R"html(<feOffset dx=".2" dy=".5"/></filter><rect x="40" y="20" width="80" height="60" )html"
       u8R"html(fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="10" dy="10"/></filter>)html"
       u8R"html(<g filter="url(#f)"><rect x="20" y="20" width="40" height="40" fill="gold"/>)html"
       u8R"html(<circle cx="100" cy="60" r="20" fill="teal"/></g></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" filterUnits="userSpaceOnUse" x="20" )html"
       u8R"html(y="20" width="60" height="40"><feFlood flood-color="teal"/></filter>)html"
       u8R"html(<g filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" filterUnits="userSpaceOnUse" x="20" )html"
       u8R"html(y="20" width="60" height="40"><feFlood flood-color="teal"/></filter>)html"
       u8R"html(<rect x="20" y="20" width="0" height="40" filter="url(#f)"/>)html"
       u8R"html(<rect x="100" y="20" width="20" height="40" visibility="hidden" filter="url(#f)"/>)html"
       u8R"html(</svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"/><rect x="20" y="20" width="60" )html"
       u8R"html(height="40" fill="gold" filter="url(#f)"/><rect x="100" y="20" width="60" )html"
       u8R"html(height="40" fill="teal"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feColorMatrix type="saturate" )html"
       u8R"html(values="0"/></filter><g transform="rotate(20) scale(1.5)">)html"
       u8R"html(<rect x="40" y="10" width="60" height="30" fill="gold" filter="url(#f)"/></g></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feGaussianBlur stdDeviation="4"/>)html"
       u8R"html(</filter><clipPath id="c"><circle cx="70" cy="40" r="25"/></clipPath>)html"
       u8R"html(<rect x="40" y="20" width="60" height="40" fill="gold" filter="url(#f)" )html"
       u8R"html(clip-path="url(#c)" opacity=".5"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feGaussianBlur stdDeviation="4"/>)html"
       u8R"html(</filter><mask id="m"><rect x="0" y="0" width="200" height="40" fill="white"/>)html"
       u8R"html(</mask><rect x="40" y="20" width="60" height="40" fill="gold" filter="url(#f)" )html"
       u8R"html(mask="url(#m)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="5" dy="5"/></filter>)html"
       u8R"html(<g style="filter:url(#f) blur(2px) url(#f)"><rect x="40" y="20" width="60" )html"
       u8R"html(height="40" fill="gold"/></g></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="5"/></filter>)html"
       u8R"html(<pattern id="p" width="20" height="20" patternUnits="userSpaceOnUse">)html"
       u8R"html(<rect width="10" height="10" fill="red" filter="url(#f)"/></pattern>)html"
       u8R"html(<rect x="40" y="20" width="80" height="60" fill="url(#p)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="5"/></filter>)html"
       u8R"html(<marker id="m" markerWidth="20" markerHeight="20" refX="5" refY="5" )html"
       u8R"html(markerUnits="userSpaceOnUse"><rect width="10" height="10" fill="red" )html"
       u8R"html(filter="url(#f)"/></marker><path d="M40 40H120V80" fill="none" stroke="teal" )html"
       u8R"html(marker-start="url(#m)" marker-end="url(#m)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="5"/></filter>)html"
       u8R"html(<clipPath id="c"><rect x="40" y="20" width="40" height="40" filter="url(#f)"/>)html"
       u8R"html(</clipPath><rect x="20" y="10" width="160" height="100" fill="gold" )html"
       u8R"html(clip-path="url(#c)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="15"/></filter>)html"
       u8R"html(<mask id="c"><rect x="40" y="20" width="40" height="40" fill="white" )html"
       u8R"html(filter="url(#f)"/></mask><rect x="20" y="10" width="160" height="100" fill="gold" )html"
       u8R"html(mask="url(#c)"/></svg>)html",
       u8R"html(<svg width="200" height="120" style="filter:drop-shadow(10px 10px 0 red)">)html"
       u8R"html(<rect x="20" y="10" width="60" height="50" fill="gold"/></svg>)html",
       u8R"html(<svg width="100" height="60" style="overflow:visible;)html"
       u8R"html(filter:drop-shadow(10px 10px 0 red)"><rect x="50" y="30" width="100" height="50" )html"
       u8R"html(fill="gold"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feTurbulence baseFrequency=".05" )html"
       u8R"html(numOctaves="2" seed="3"/></filter><rect x="20" y="10" width="100" height="80" )html"
       u8R"html(filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feDiffuseLighting )html"
       u8R"html(lighting-color="gold" surfaceScale="3"><fePointLight x="60" y="40" z="30"/>)html"
       u8R"html(</feDiffuseLighting></filter><rect x="20" y="10" width="100" height="80" )html"
       u8R"html(filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feSpecularLighting )html"
       u8R"html(lighting-color="teal" specularExponent="4"><feSpotLight x="0" y="0" z="60" )html"
       u8R"html(pointsAtX="80" pointsAtY="60"/></feSpecularLighting></filter>)html"
       u8R"html(<rect x="20" y="10" width="100" height="80" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feMorphology operator="dilate" )html"
       u8R"html(radius="4"/></filter><path d="M20 20h60l-30 60z" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feFlood x="25" y="15" width="8" )html"
       u8R"html(height="8" flood-color="red"/><feTile/></filter>)html"
       u8R"html(<rect x="20" y="10" width="100" height="80" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feDropShadow dx="6" dy="4" )html"
       u8R"html(stdDeviation="2" flood-color="red" flood-opacity=".8"/></filter>)html"
       u8R"html(<rect x="20" y="10" width="100" height="80" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feFlood flood-color="red" )html"
       u8R"html(flood-opacity=".5"/><feComposite in2="SourceGraphic" operator="in" result="x"/>)html"
       u8R"html(<feBlend in="SourceGraphic" in2="x" mode="multiply"/></filter>)html"
       u8R"html(<circle cx="60" cy="50" r="30" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" color-interpolation-filters="sRGB">)html"
       u8R"html(<feComponentTransfer><feFuncR type="table" tableValues="1 0"/>)html"
       u8R"html(<feFuncA type="linear" slope=".5" intercept=".2"/></feComponentTransfer></filter>)html"
       u8R"html(<circle cx="60" cy="50" r="30" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feConvolveMatrix order="3" )html"
       u8R"html(kernelMatrix="1 0 0 0 1 0 0 0 1"/></filter><circle cx="60" cy="50" r="30" )html"
       u8R"html(fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="20" x="40"/></filter>)html"
       u8R"html(<use href="#r" x="20" filter="url(#f)"/><defs><rect id="r" x="20" y="10" width="60" )html"
       u8R"html(height="50" fill="gold"/></defs></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feOffset dx="10"/></filter>)html"
       u8R"html(<svg x="20" y="10" width="80" height="60" filter="url(#f)">)html"
       u8R"html(<rect width="100" height="40" fill="gold"/></svg></svg>)html",
       u8R"html(<svg width="200" height="120" viewBox="0 0 400 240">)html"
       u8R"html(<rect x="40" y="40" width="120" height="80" fill="gold" )html"
       u8R"html(style="filter:drop-shadow(16px 12px 4px red)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><rect x="40" y="40" width="60" height="40" fill="gold" )html"
       u8R"html(style="filter:blur(0) opacity(1)"/><rect x="120" y="40" width="60" height="40" )html"
       u8R"html(fill="gold" style="filter:none"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feGaussianBlur stdDeviation="-2"/>)html"
       u8R"html(</filter><rect x="40" y="40" width="60" height="40" fill="gold" filter="url(#f)"/>)html"
       u8R"html(</svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" width="0"><feOffset/></filter>)html"
       u8R"html(<filter id="g" height="-1"><feOffset/></filter>)html"
       u8R"html(<rect x="40" y="40" width="60" height="40" fill="gold" filter="url(#f)"/>)html"
       u8R"html(<rect x="120" y="40" width="60" height="40" fill="gold" filter="url(#g)"/></svg>)html"});
    // `<feImage>`s of elements, ones that aren't there, ones in `<defs>`, and of images.
    CheckScenesMatchRenderTree(
      "svg-filter-images",
      {u8R"html(<svg width="200" height="120"><filter id="f" filterUnits="userSpaceOnUse" x="0" )html"
       u8R"html(y="0" width="200" height="120"><feImage href="#i"/></filter>)html"
       u8R"html(<circle id="i" cx="20" cy="20" r="15" fill="teal"/>)html"
       u8R"html(<rect x="100" y="40" width="60" height="40" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f" filterUnits="userSpaceOnUse" x="0" )html"
       u8R"html(y="0" width="200" height="120"><feImage href="#i" x="50" y="30" width="60" )html"
       u8R"html(height="50"/></filter><circle id="i" cx="20" cy="20" r="15" fill="teal"/>)html"
       u8R"html(<rect x="100" y="40" width="60" height="40" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feImage href="#none" result="i"/>)html"
       u8R"html(<feMerge><feMergeNode in="SourceGraphic"/><feMergeNode in="i"/></feMerge></filter>)html"
       u8R"html(<rect x="100" y="40" width="60" height="40" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feImage href="data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAIAAAACCAYAAABytg0kAAAAFElEQVR4nGP8z8Dwn4GBgYGJAQoAHx)html"
       u8R"html(cCAk+Uzr4AAAAASUVORK5CYII=" preserveAspectRatio="none"/></filter>)html"
       u8R"html(<rect x="100" y="40" width="60" height="40" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feImage href="#d"/></filter><defs>)html"
       u8R"html(<rect id="d" width="30" height="30" fill="gold"/></defs>)html"
       u8R"html(<rect x="100" y="40" width="60" height="40" fill="gold" filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120" viewBox="0 0 100 60">)html"
       u8R"html(<filter id="f" filterUnits="userSpaceOnUse" x="0" y="0" width="100" height="60">)html"
       u8R"html(<feImage href="#i"/></filter><circle id="i" cx="20" cy="20" r="15" fill="teal"/>)html"
       u8R"html(<rect x="50" y="20" width="30" height="20" filter="url(#f)"/></svg>)html"});
    // Lighting without a light source is transparent black, and a kernel of the wrong size does nothing.
    CheckScenesMatchRenderTree(
      "svg-filter-invalid-primitives",
      {u8R"html(<svg width="200" height="120"><filter id="f"><feDiffuseLighting )html"
       u8R"html(lighting-color="blue"/><feColorMatrix values="1 0 0 0 0 0 1 0 0 .5 0 0 1 0 0 0 0 0 1 )html"
       u8R"html(1"/></filter><rect x="20" y="10" width="100" height="80" fill="gold" )html"
       u8R"html(filter="url(#f)"/></svg>)html",
       u8R"html(<svg width="200" height="120"><filter id="f"><feFlood flood-color="teal" )html"
       u8R"html(result="t"/><feConvolveMatrix in="SourceGraphic" kernelMatrix="1 2"/>)html"
       u8R"html(<feBlend in2="t"/></filter><rect x="20" y="10" width="100" height="80" fill="gold" )html"
       u8R"html(filter="url(#f)"/></svg>)html"});
  }

  TEST_CASE("FragmentPainting: SVG filters on boxes match the render tree's",
            "[FragmentPainting][filter-effects-1:FilterElement]")
  {
    // Of blocks, inline-blocks, tables, empty boxes and ones with layers in them, alone and in chains, and a
    // missing filter, which leaves them unfiltered.
    CheckScenesMatchRenderTree(
      "box-svg-filters",
      {u8R"html(<svg width="0" height="0"><filter id="f"><feFlood flood-color="teal"/></filter>)html"
       u8R"html(</svg><div style="filter:url(#f);width:60px;height:40px;margin:40px;)html"
       u8R"html(background:gold"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feFlood flood-color="teal" )html"
       u8R"html(flood-opacity=".4" result="a"/><feMerge><feMergeNode in="SourceGraphic"/>)html"
       u8R"html(<feMergeNode in="a"/></feMerge></filter></svg><div style="filter:url(#f);width:60px;)html"
       u8R"html(height:40px;margin:40px;background:gold;box-shadow:20px 20px 0 red"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feOffset dx="20" dy="10"/></filter></svg>)html"
       u8R"html(<div style="filter:url(#f) blur(2px);width:100px;height:60px;margin:20px;)html"
       u8R"html(background:gold;border:4px solid teal;border-radius:12px"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feFlood flood-color="teal" )html"
       u8R"html(flood-opacity=".4" result="a"/><feMerge><feMergeNode in="SourceGraphic"/>)html"
       u8R"html(<feMergeNode in="a"/></feMerge></filter></svg><div style="filter:url(#f);)html"
       u8R"html(position:relative;width:60px;height:40px;margin:40px;background:gold">)html"
       u8R"html(<div style="position:absolute;left:100px;top:-20px;width:40px;height:40px;)html"
       u8R"html(background:red"></div></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feFlood flood-color="teal" )html"
       u8R"html(flood-opacity=".4" result="a"/><feMerge><feMergeNode in="SourceGraphic"/>)html"
       u8R"html(<feMergeNode in="a"/></feMerge></filter></svg><div style="filter:url(#f);width:60px;)html"
       u8R"html(height:40px;margin:40px;overflow:hidden;background:gold">)html"
       u8R"html(<div style="width:200px;height:100px;background:red"></div></div>)html",
       u8R"html(<div style="filter:url(#f);width:60px;height:40px;margin:40px;background:gold"></div>)html",
       u8R"html(<div style="filter:url(#f) blur(5px);width:60px;height:40px;margin:40px;)html"
       u8R"html(background:gold"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feFlood flood-color="teal"/></filter>)html"
       u8R"html(</svg><div style="filter:url(#f)"></div><div style="width:50px;height:20px;)html"
       u8R"html(background:gold"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feOffset dx="10"/></filter></svg>)html"
       u8R"html(<div style="filter:url(#f);clip-path:inset(0 0 10px 0);opacity:.5;width:60px;)html"
       u8R"html(height:40px;margin:40px;background:gold"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f" primitiveUnits="objectBoundingBox">)html"
       u8R"html(<feOffset dx=".5" dy=".25"/></filter></svg><div style="filter:url(#f);width:60px;)html"
       u8R"html(height:40px;margin:40px;background:gold"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feOffset dx="10" dy="10"/></filter></svg>)html"
       u8R"html(<div style="filter:url(#f);display:inline-block;margin:20px;border:3px solid">)html"
       u8R"html(<div style="filter:url(#f);width:50px;height:30px;background:gold;margin:5px"></div>)html"
       u8R"html(</div>)html",
       u8R"html(<table style="filter:drop-shadow(5px 5px 0 red);border-collapse:collapse;)html"
       u8R"html(margin:20px"><tr><td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html"});
    // Only what shows of a large filtered box is drawn, from all that it's made from.
    CheckScenesMatchRenderTree(
      "box-svg-filters-clipped",
      {u8R"html(<svg width="0" height="0"><filter id="f" x="0" y="0" width="999999" height="99999">)html"
       u8R"html(<feColorMatrix type="saturate" values="0"/></filter></svg>)html"
       u8R"html(<div style="filter:url(#f)"><div style="position:absolute;left:-100000px">x</div>)html"
       u8R"html(<div style="width:100px;height:60px;background:gold;)html"
       u8R"html(font:italic 30px 'Liberation Serif'">Sharp</div></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feGaussianBlur stdDeviation="2"/></filter>)html"
       u8R"html(</svg><div style="filter:url(#f);width:200px;height:9000px;)html"
       u8R"html(background:linear-gradient(red,blue) 0 0/100% 40px"></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feOffset dy="-3000"/></filter></svg>)html"
       u8R"html(<div style="height:100px;overflow:hidden"><div style="filter:url(#f);height:9000px">)html"
       u8R"html(<div style="height:3010px"></div><div style="width:50px;height:20px;)html"
       u8R"html(background:teal"></div></div></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feMorphology operator="dilate" )html"
       u8R"html(radius="5"/></filter></svg><div style="height:40px;width:60px;overflow:hidden">)html"
       u8R"html(<div style="filter:url(#f);height:900px;margin:-10px 0 0 -30px">)html"
       u8R"html(<div style="width:26px;height:300px;background:teal"></div></div></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feDiffuseLighting lighting-color="gold" )html"
       u8R"html(surfaceScale="3"><feDistantLight azimuth="45" elevation="45"/></feDiffuseLighting>)html"
       u8R"html(</filter></svg><div style="height:40px;width:60px;overflow:hidden">)html"
       u8R"html(<div style="filter:url(#f);height:900px;width:900px;margin:-10px 0 0 -30px">)html"
       u8R"html(<div style="width:56px;height:300px;background:teal"></div></div></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feFlood x="0" y="0" width="10" height="10" )html"
       u8R"html(flood-color="red"/><feTile/></filter></svg><div style="height:40px;width:60px;)html"
       u8R"html(overflow:hidden"><div style="filter:url(#f);height:900px;width:900px;)html"
       u8R"html(margin:-105px 0 0 -35px"></div></div>)html",
       u8R"html(<svg width="0" height="0"><filter id="f"><feConvolveMatrix order="5" kernelMatrix="1 )html"
       u8R"html(0 0 0 0 0 1 0 0 0 0 0 1 0 0 0 0 0 1 0 0 0 0 0 1"/></filter></svg>)html"
       u8R"html(<div style="height:60px;width:90px;overflow:hidden">)html"
       u8R"html(<div style="filter:url(#f);height:900px;width:900px;margin:-105px 0 0 -35px;)html"
       u8R"html(background:linear-gradient(red,blue) 0 0/100% 20px"></div></div>)html"});
  }

  TEST_CASE("FragmentPainting: SVG filters where the render tree is wrong",
            "[FragmentPainting][filter-effects-1:FilterElement][filter-effects-1:feImageElement]")
  {
    // A reference to nothing, or to another element, leaves an element unfiltered, and so does a filter in
    // box units on a line with no height.
    CheckScenesPaintLike(
      "element-filter-references",
      {{u8R"html(<svg width="200" height="120"><rect x="20" y="20" width="60" height="40" )html"
        u8R"html(fill="gold" filter="url(#none)"/><rect x="100" y="20" width="60" height="40" )html"
        u8R"html(fill="teal" id="r" style="filter:url(#r)"/></svg>)html",
        u8R"html(<svg width="200" height="120"><rect x="20" y="20" width="60" height="40" )html"
        u8R"html(fill="gold"/><rect x="100" y="20" width="60" height="40" fill="teal"/></svg>)html"},
       {u8R"html(<svg width="200" height="120"><filter id="f" x="-1" y="-1" width="3" height="3">)html"
        u8R"html(<feOffset dx="5"/></filter><line x1="20" y1="20" x2="120" y2="20" stroke="red" )html"
        u8R"html(stroke-width="10" filter="url(#f)"/><line x1="20" y1="60" x2="120" y2="100" )html"
        u8R"html(stroke="teal" stroke-width="10" filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="200" height="120"><line x1="20" y1="20" x2="120" y2="20" stroke="red" )html"
        u8R"html(stroke-width="10"/><line x1="25" y1="60" x2="125" y2="100" stroke="teal" )html"
        u8R"html(stroke-width="10"/></svg>)html"}});
    // On boxes, a filter's user space starts at their border box's corner and is zoomed with them, its box
    // units are of all that they paint, and an empty filter hides them.
    CheckScenesPaintLike(
      "box-filter-regions",
      {{u8R"html(<svg width="0" height="0"><filter id="f" color-interpolation-filters="sRGB" )html"
        u8R"html(filterUnits="userSpaceOnUse" x="-10" y="-10" width="50%" height="50">)html"
        u8R"html(<feFlood flood-color="teal" flood-opacity=".4" result="a"/><feMerge>)html"
        u8R"html(<feMergeNode in="SourceGraphic"/><feMergeNode in="a"/></feMerge></filter></svg>)html"
        u8R"html(<div style="filter:url(#f);width:100px;height:60px;margin:40px;background:gold">)html"
        u8R"html(</div>)html",
        u8R"html(<svg width="0" height="0"></svg><div style="position:relative;width:40px;)html"
        u8R"html(height:40px;margin:40px;background:gold"><div style="position:absolute;left:-10px;)html"
        u8R"html(top:-10px;width:50px;height:50px;background:rgb(0 128 128/.4)"></div></div>)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f"><feOffset dx="20" dy="10"/></filter></svg>)html"
        u8R"html(<div style="filter:url(#f);width:100px;height:60px;margin:20px;background:gold;)html"
        u8R"html(zoom:1.5"></div>)html",
        u8R"html(<svg width="0" height="0"></svg><div style="width:135px;height:84px;)html"
        u8R"html(margin:45px 60px 0;background:gold"></div>)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f" color-interpolation-filters="sRGB">)html"
        u8R"html(<feFlood flood-color="teal" flood-opacity=".4" result="a"/><feMerge>)html"
        u8R"html(<feMergeNode in="SourceGraphic"/><feMergeNode in="a"/></feMerge></filter></svg>)html"
        u8R"html(<div style="filter:url(#f);width:60px;height:40px;margin:40px">)html"
        u8R"html(<div style="width:60px;height:40px;background:gold;transform:translate(80px,20px)">)html"
        u8R"html(</div></div>)html",
        u8R"html(<svg width="0" height="0"></svg><div style="position:relative;width:60px;)html"
        u8R"html(height:40px;margin:40px"><div style="position:absolute;left:80px;top:20px;)html"
        u8R"html(width:60px;height:40px;background:gold"></div><div style="position:absolute;)html"
        u8R"html(left:-14px;top:-6px;width:168px;height:72px;background:rgb(0 128 128/.4)"></div>)html"
        u8R"html(</div>)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f" color-interpolation-filters="sRGB" )html"
        u8R"html(filterUnits="userSpaceOnUse" x="10" y="2" width="60" height="10">)html"
        u8R"html(<feFlood flood-color="teal" flood-opacity=".4" result="a"/><feMerge>)html"
        u8R"html(<feMergeNode in="SourceGraphic"/><feMergeNode in="a"/></feMerge></filter></svg>)html"
        u8R"html(<p style="margin:40px">Text <span style="filter:url(#f);)html"
        u8R"html(color:transparent">filtered inline</span> more</p>)html",
        u8R"html(<svg width="0" height="0"></svg><p style="margin:40px">Text <span )html"
        u8R"html(style="position:relative;color:transparent">filtered inline<b )html"
        u8R"html(style="position:absolute;left:10px;top:2px;width:60px;height:10px;)html"
        u8R"html(background:rgb(0 128 128/.4)"></b></span> more</p>)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f"/></svg>)html"
        u8R"html(<div style="filter:url(#f);width:60px;height:40px;margin:40px;background:gold">)html"
        u8R"html(</div>x)html",
        u8R"html(<svg width="0" height="0"></svg><div style="width:60px;height:40px;margin:40px">)html"
        u8R"html(</div>x)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f" filterUnits="userSpaceOnUse" x="10" y="10" )html"
        u8R"html(width="50" height="50"><feFlood flood-color="teal"/></filter></svg>)html"
        u8R"html(<div style="filter:url(#f)"></div>)html",
        u8R"html(<svg width="0" height="0"></svg><div style="position:relative">)html"
        u8R"html(<div style="position:absolute;left:10px;top:10px;width:50px;height:50px;)html"
        u8R"html(background:teal"></div></div>)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f" color-interpolation-filters="sRGB">)html"
        u8R"html(<feFlood flood-color="teal" flood-opacity=".4" result="a"/><feMerge>)html"
        u8R"html(<feMergeNode in="SourceGraphic"/><feMergeNode in="a"/></feMerge></filter></svg>)html"
        u8R"html(<div style="filter:url(#f);width:200px;columns:2;column-gap:20px;margin:30px;)html"
        u8R"html(font:16px/20px 'Liberation Sans';background:gold">Some text in the columns of a )html"
        u8R"html(filtered box to show</div>)html",
        u8R"html(<svg width="0" height="0"></svg><div style="position:relative;width:200px;)html"
        u8R"html(margin:30px;font:16px/20px 'Liberation Sans'"><div style="columns:2;column-gap:20px;)html"
        u8R"html(background:gold">Some text in the columns of a filtered box to show</div>)html"
        u8R"html(<div style="position:absolute;left:-10%;top:-10%;width:120%;height:120%;)html"
        u8R"html(background:rgb(0 128 128/.4)"></div></div>)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f"><feOffset dx="10" dy="10"/></filter></svg>)html"
        u8R"html(<svg width="100" height="60" style="filter:url(#f);margin:20px">)html"
        u8R"html(<rect width="60" height="40" fill="gold"/></svg>)html",
        u8R"html(<svg width="0" height="0"></svg><svg width="100" height="60" style="margin:20px">)html"
        u8R"html(<rect x="10" y="10" width="60" height="40" fill="gold"/></svg>)html"}});
    // An `<feImage>`'s element is drawn from its subregion's corner, wherever it is itself. If it's the one
    // that's filtered, or has that in it, the `<feImage>` is empty, and the rest of the filter goes on.
    CheckScenesPaintLike(
      "filter-image-elements",
      {{u8R"html(<svg width="200" height="120"><filter id="f"><feImage href="#i"/></filter>)html"
        u8R"html(<g id="i" transform="translate(10,5)"><rect width="20" height="20" fill="teal"/>)html"
        u8R"html(<rect x="25" width="20" height="20" fill="red"/></g>)html"
        u8R"html(<rect x="100" y="40" width="60" height="40" filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="200" height="120"><g id="i" transform="translate(10,5)">)html"
        u8R"html(<rect width="20" height="20" fill="teal"/><rect x="25" width="20" height="20" )html"
        u8R"html(fill="red"/></g><rect x="104" y="41" width="20" height="20" fill="teal"/>)html"
        u8R"html(<rect x="129" y="41" width="20" height="20" fill="red"/></svg>)html"},
       {u8R"html(<svg width="200" height="120"><filter id="f"><feImage href="#r"/></filter>)html"
        u8R"html(<rect id="r" x="100" y="40" width="60" height="40" fill="gold" filter="url(#f)"/>)html"
        u8R"html(</svg>)html",
        u8R"html(<svg width="200" height="120"></svg>)html"},
       {u8R"html(<svg width="200" height="120"><filter id="f"><feImage href="#r"/>)html"
        u8R"html(<feOffset in="SourceGraphic" dx="5"/></filter><g id="r"><rect x="100" y="40" )html"
        u8R"html(width="60" height="40" fill="gold" filter="url(#f)"/></g></svg>)html",
        u8R"html(<svg width="200" height="120"><rect x="105" y="40" width="60" height="40" )html"
        u8R"html(fill="gold"/></svg>)html"},
       {u8R"html(<svg width="100" height="20"><filter id="f" filterUnits="userSpaceOnUse" x="0" )html"
        u8R"html(y="0" width="50" height="50"><feImage href="#i"/></filter></svg>)html"
        u8R"html(<svg width="100" height="50"><circle id="i" cx="20" cy="20" r="15" fill="teal"/>)html"
        u8R"html(</svg><div style="width:50px;height:20px;background:gold;filter:url(#f)"></div>)html",
        u8R"html(<svg width="100" height="20"></svg><svg width="100" height="50">)html"
        u8R"html(<circle id="i" cx="20" cy="20" r="15" fill="teal"/></svg>)html"
        u8R"html(<div style="width:50px;height:20px"><svg width="50" height="50" )html"
        u8R"html(style="display:block"><circle cx="20" cy="20" r="15" fill="teal"/></svg></div>)html"}});
    // Noise starts from the box's corner, whatever shows of it.
    CheckScenesPaintLike(
      "box-filter-noise",
      {{u8R"html(<svg width="0" height="0"><filter id="f"><feTurbulence baseFrequency=".05"/>)html"
        u8R"html(</filter></svg><div style="height:60px;width:90px;overflow:hidden">)html"
        u8R"html(<div style="filter:url(#f);height:900px;width:900px;margin:-105px 0 0 -35px"></div>)html"
        u8R"html(</div>)html",
        u8R"html(<svg width="0" height="0"></svg><div style="height:60px;width:90px;)html"
        u8R"html(overflow:hidden"><svg style="display:block;margin:-105px 0 0 -35px" width="900" )html"
        u8R"html(height="900"><filter id="f"><feTurbulence baseFrequency=".05"/></filter>)html"
        u8R"html(<rect width="900" height="900" filter="url(#f)"/></svg></div>)html"},
       {u8R"html(<svg width="0" height="0"><filter id="f"><feTurbulence baseFrequency=".05" )html"
        u8R"html(result="t"/><feDisplacementMap in="SourceGraphic" in2="t" scale="30"/></filter>)html"
        u8R"html(</svg><div style="height:60px;width:90px;overflow:hidden">)html"
        u8R"html(<div style="filter:url(#f);height:900px;width:900px;margin:-105px 0 0 -35px;)html"
        u8R"html(background:linear-gradient(red,blue) 0 0/100% 20px"></div></div>)html",
        u8R"html(<svg width="0" height="0"></svg><div style="height:60px;width:90px;)html"
        u8R"html(overflow:hidden"><svg style="display:block;margin:-105px 0 0 -35px" width="900" )html"
        u8R"html(height="900"><filter id="f"><feTurbulence baseFrequency=".05" result="t"/>)html"
        u8R"html(<feDisplacementMap in="SourceGraphic" in2="t" scale="30"/></filter>)html"
        u8R"html(<linearGradient id="g" x2="0" y2="1"><stop stop-color="red"/>)html"
        u8R"html(<stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<pattern id="p" width="900" height="20" patternUnits="userSpaceOnUse">)html"
        u8R"html(<rect width="900" height="20" fill="url(#g)"/></pattern>)html"
        u8R"html(<rect width="900" height="900" fill="url(#p)" filter="url(#f)"/></svg></div>)html"}});
  }

  TEST_CASE("FragmentPainting: tables painted on their own have their collapsed borders",
            "[FragmentPainting][css-tables-3:drawing-collapsed-borders]")
  {
    CheckScenesMatchRenderTree(
      "collapsed-layers",
      {u8R"html(<table style="border-collapse:collapse;margin:20px"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html",
       u8R"html(<table style="filter:drop-shadow(5px 5px 0 red);border-collapse:collapse;margin:20px;)html"
       u8R"html(background:silver"><tr><td style="border:5px solid teal;width:40px;)html"
       u8R"html(height:20px">x</td><td style="border:9px solid gold;width:40px">y</td></tr></table>)html",
       u8R"html(<table style="opacity:.5;border-collapse:collapse;margin:20px"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html",
       u8R"html(<table style="position:relative;border-collapse:collapse;margin:20px"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html",
       u8R"html(<table style="border-collapse:collapse;position:absolute;left:30px;top:20px"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html",
       u8R"html(<table style="border-collapse:collapse;float:left"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html"
       u8R"html(<table style="border-collapse:collapse;float:right"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html",
       u8R"html(text <table style="border-collapse:collapse;display:inline-table"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table> text)html",
       u8R"html(<div style="display:flex;align-items:start"><table style="border-collapse:collapse;)html"
       u8R"html(margin:5px"><tr><td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html"
       u8R"html(<table style="border-collapse:collapse;"><tr><td style="border:5px solid teal;)html"
       u8R"html(width:40px;height:20px"></td><td style="border:9px solid gold;width:40px"></td></tr>)html"
       u8R"html(</table></div>)html",
       u8R"html(<div style="display:grid;grid:auto/1fr 1fr;align-items:start">)html"
       u8R"html(<table style="border-collapse:collapse;margin:5px"><tr>)html"
       u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
       u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html"
       u8R"html(<table style="border-collapse:collapse;"><tr><td style="border:5px solid teal;)html"
       u8R"html(width:40px;height:20px"></td><td style="border:9px solid gold;width:40px"></td></tr>)html"
       u8R"html(</table></div>)html"});
    // Stretched, they're as high as their container. (The render tree makes them their borders higher.)
    CheckScenesPaintLike(
      "collapsed-stretched-items",
      {{u8R"html(<div style="display:flex;height:80px"><table style="border-collapse:collapse;"><tr>)html"
        u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
        u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table></div>)html",
        u8R"html(<div style="display:flex"><table style="border-collapse:collapse;height:80px"><tr>)html"
        u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
        u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table></div>)html"},
       {u8R"html(<div style="display:grid;height:80px"><table style="border-collapse:collapse;"><tr>)html"
        u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
        u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table></div>)html",
        u8R"html(<table style="border-collapse:collapse;width:100%;height:80px"><tr>)html"
        u8R"html(<td style="border:5px solid teal;width:40px;height:20px"></td>)html"
        u8R"html(<td style="border:9px solid gold;width:40px"></td></tr></table>)html"}});
  }

  TEST_CASE("FragmentPainting: outlines and ellipses move with a cell's content",
            "[FragmentPainting][css2:height-layout]")
  {
    CheckScenesMatchRenderTree(
      "aligned-cell-lines",
      {u8R"html(<table style="margin:10px"><tr><td style="height:80px;width:100px;background:gold;)html"
       u8R"html(font:16px 'Liberation Sans'"><span style="outline:3px solid red">middle</span></td>)html"
       u8R"html(</tr></table>)html",
       u8R"html(<table style="margin:10px"><tr><td style="height:80px;width:100px;background:gold;)html"
       u8R"html(font:16px 'Liberation Sans';vertical-align:bottom">)html"
       u8R"html(<div style="width:60px;overflow:hidden;text-overflow:ellipsis;)html"
       u8R"html(white-space:nowrap">cut off text</div></td></tr></table>)html"});
  }

  TEST_CASE("FragmentPainting: upright glyphs run down vertical lines",
            "[FragmentPainting][css-writing-modes-4:text-orientation]")
  {
    // Its glyphs are squares, or a bar under the baseline for `p`, which is halfway along its advance.
    REQUIRE(AddSquareFont());
    // With their shadows and emphasis marks. (Both engines draw the references' boxes.)
    CheckScenesPaintLike(
      "upright-glyphs",
      {{u8R"html(<div style="writing-mode:vertical-rl;text-orientation:upright;)html"
        u8R"html(font:20px/20px 'Ahem CFF'">XpX</div>)html",
        u8R"html(<style>i{position:absolute;left:0;width:20px;background:black}</style>)html"
        u8R"html(<div style="position:relative;height:60px"><i style="top:0;height:20px"></i>)html"
        u8R"html(<i style="top:28px;height:4px"></i><i style="top:40px;height:20px"></i></div>)html"},
       {u8R"html(<div style="writing-mode:vertical-rl;text-orientation:upright;)html"
        u8R"html(font:20px/40px 'Ahem CFF';letter-spacing:5px;color:teal">XpX</div>)html",
        u8R"html(<style>i{position:absolute;left:10px;width:20px;background:teal}</style>)html"
        u8R"html(<div style="position:relative;height:60px"><i style="top:0;height:20px"></i>)html"
        u8R"html(<i style="top:33px;height:4px"></i><i style="top:50px;height:20px"></i></div>)html"},
       {u8R"html(<div style="writing-mode:vertical-lr;text-orientation:upright;)html"
        u8R"html(font:20px/40px 'Ahem CFF';letter-spacing:5px;color:teal">XpX</div>)html",
        u8R"html(<style>i{position:absolute;left:10px;width:20px;background:teal}</style>)html"
        u8R"html(<div style="position:relative;height:60px"><i style="top:0;height:20px"></i>)html"
        u8R"html(<i style="top:33px;height:4px"></i><i style="top:50px;height:20px"></i></div>)html"},
       {u8R"html(<div style="writing-mode:vertical-rl;text-orientation:upright;)html"
        u8R"html(font:20px/20px 'Ahem CFF';text-shadow:30px 5px red">pX</div>)html",
        u8R"html(<style>i{position:absolute;left:0;width:20px;background:black}</style>)html"
        u8R"html(<div style="position:relative;height:60px"><i style="left:30px;top:13px;height:4px;)html"
        u8R"html(background:red"></i><i style="left:30px;top:25px;height:20px;background:red"></i>)html"
        u8R"html(<i style="top:8px;height:4px"></i><i style="top:20px;height:20px"></i></div>)html"},
       {u8R"html(<div style="writing-mode:vertical-rl;text-orientation:upright;)html"
        u8R"html(font:20px/20px 'Ahem CFF';transform:rotate(90deg);transform-origin:10px 10px;)html"
        u8R"html(width:20px">pX</div>)html",
        u8R"html(<style>i{position:absolute;top:0;height:20px;background:black}</style>)html"
        u8R"html(<div style="position:relative;height:60px"><i style="left:8px;width:4px"></i>)html"
        u8R"html(<i style="left:-20px;width:20px"></i></div>)html"},
       {u8R"html(<div style="writing-mode:vertical-rl;font:20px/20px 'Ahem CFF'">XpX</div>)html",
        u8R"html(<style>i{position:absolute;left:0;background:black}</style>)html"
        u8R"html(<div style="position:relative;height:60px"><i style="top:0;height:20px;width:20px">)html"
        u8R"html(</i><i style="top:20px;height:20px;width:4px"></i>)html"
        u8R"html(<i style="top:40px;height:20px;width:20px"></i></div>)html"},
       {u8R"html(<div style="writing-mode:vertical-rl;text-orientation:upright;)html"
        u8R"html(font:20px/20px 'Ahem CFF';text-emphasis:'X' red;margin-left:0">Xp</div>)html",
        u8R"html(<style>i{position:absolute;left:0;width:20px;background:black}</style>)html"
        u8R"html(<div style="position:relative;height:60px"><i style="top:0;height:20px"></i>)html"
        u8R"html(<i style="top:28px;height:4px"></i><i style="left:20px;top:5px;width:10px;)html"
        u8R"html(height:10px;background:red"></i><i style="left:20px;top:25px;width:10px;height:10px;)html"
        u8R"html(background:red"></i></div>)html"}});
  }

  TEST_CASE("FragmentPainting: images as the content of elements match the render tree's",
            "[FragmentPainting][css-content-3:content-property]")
  {
    // They replace blocks, inline boxes, list items, line breaks, checkboxes and `<img>`s, but not controls
    // or fieldsets laid out by rules of their own, nor elements whose content is more than an image.
    CheckScenesMatchRenderTree(
      "content-images",
      {u8R"html(<div style="width:60px;height:60px;background:red;content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)"></div>)html",
       u8R"html(<div>text <span style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);border:2px solid teal">gone</span> )html"
       u8R"html(text</div>)html",
       u8R"html(<p style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLb)html"
       u8R"html(SncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(width:60px;height:30px;object-fit:contain;background:gold;padding:4px">gone</p>)html",
       u8R"html(<ul><li style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIA)html"
       u8R"html(AABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)html"
       u8R"html();width:20px">gone</li><li>next</li></ul>)html",
       u8R"html(<input type="checkbox" style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);width:30px;height:30px">after)html",
       u8R"html(<img src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAIAAAACCAYAAABytg0kAAAAFElEQ)html"
       u8R"html(VR4nGP8z8Dwn4GBgYGJAQoAHxcCAk+Uzr4AAAAASUVORK5CYII=" )html"
       u8R"html(style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSnc)html"
       u8R"html(AAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(width:40px;height:40px"><img style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);width:40px">)html"
       u8R"html(<img alt="Something" style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)">)html",
       u8R"html(<div>before<br style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)">after</div>)html",
       u8R"html(<style>b{counter-increment:c}i::after{content:counter(c)}</style>)html"
       u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)">)html"
       u8R"html(<b></b></div><i></i>)html",
       u8R"html(<div style="content:url(data:image/png,x) / 'alternative'">gone</div>)html"
       u8R"html(<div style="content:url(data:image/png,x)">gone</div>)html"
       u8R"html(<div style="content:url(data:image/png,x);width:50px;)html"
       u8R"html(height:30px" alt="not this">gone</div>)html",
       u8R"html(<button style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIA)html"
       u8R"html(AABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)html"
       u8R"html()">Button</button><select style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)"><option>One</option></select>)html"
       u8R"html(<textarea style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICA)html"
       u8R"html(IAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg)html"
       u8R"html(==)">Text</textarea>)html",
       u8R"html(<div style="display:flex"><div style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);flex:1;height:20px">gone</div>)html"
       u8R"html(<div>item</div></div>)html",
       u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) )html"
       u8R"html('text'">stays</div><div style="content:'text'">stays</div>)html",
       u8R"html(<fieldset style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICA)html"
       u8R"html(IAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg)html"
       u8R"html(==)"><legend>Legend</legend>stays</fieldset>)html",
       u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(zoom:2">gone</div>)html",
       u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(float:left;margin:5px">gone</div>floated <div style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);position:absolute;left:100px;top:50px;)html"
       u8R"html(width:30px;height:30px"></div>)html",
       u8R"html(<style>div::before{content:'before'}</style><div style="content:url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);width:20px;height:20px">gone</div>)html",
       u8R"html(<h1 style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABL)html"
       u8R"html(bSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(display:contents">stays</h1>)html",
       u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(image-rendering:pixelated;width:40px;height:40px;border-radius:10px">gone</div>)html",
       u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(width:40px;height:40px;visibility:hidden"></div>)html"
       u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
       u8R"html(width:40px;height:40px;opacity:.5"></div>)html"});
    // A table cell that one replaces is inline. The render tree shows gradients, `image-set()`s and
    // `filter()` images as broken images, or not at all, and leaves an `<img>` whose content fails to load
    // without its own image.
    CheckScenesPaintLike(
      "content-image-kinds",
      {{u8R"html(<table><tr><td style="content:url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)">gone</td><td>cell</td></tr></table>)html",
        u8R"html(<table><tr><td style="padding:0"><img src="data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==" style="padding:1px"></td>)html"
        u8R"html(<td>cell</td></tr></table>)html"},
       {u8R"html(<div style="width:100px;height:60px;content:linear-gradient(red,blue)"></div>)html",
        u8R"html(<div style="width:100px;height:60px;background:linear-gradient(red,blue)"></div>)html"},
       {u8R"html(<div style="content:linear-gradient(red,blue)">gone</div>)html",
        u8R"html(<div style="width:300px;height:150px;background:linear-gradient(red,blue)"></div>)html"},
       {u8R"html(<div style="content:linear-gradient(red,blue);float:left">gone</div>x)html",
        u8R"html(<div style="float:left;width:300px;height:150px;)html"
        u8R"html(background:linear-gradient(red,blue)"></div>x)html"},
       {u8R"html(<div style="content:image-set(linear-gradient(red,blue) 1x);width:50px;)html"
        u8R"html(height:40px">gone</div>)html",
        u8R"html(<div style="width:50px;height:40px;background:linear-gradient(red,blue)"></div>)html"},
       {u8R"html(<div style="content:filter(linear-gradient(red,blue),invert(1));width:50px;)html"
        u8R"html(height:40px">gone</div>)html",
        u8R"html(<div style="width:50px;height:40px;background:linear-gradient(cyan,yellow)"></div>)html"},
       {u8R"html(<div style="content:filter(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAA)html"
        u8R"html(ICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5Erk)html"
        u8R"html(Jggg==),invert(1));width:40px;height:40px">gone</div>)html",
        u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAA)html"
        u8R"html(BLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==))html"
        u8R"html(;width:40px;height:40px;filter:invert(1)">gone</div>)html"},
       {u8R"html(<div style="content:filter(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAA)html"
        u8R"html(ICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5Erk)html"
        u8R"html(Jggg==),invert(1))">gone</div>x)html",
        u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAA)html"
        u8R"html(BLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==))html"
        u8R"html(;filter:invert(1)">gone</div>x)html"},
       {u8R"html(<div style="content:filter(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAA)html"
        u8R"html(ICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5Erk)html"
        u8R"html(Jggg==),invert(1));width:60px;height:30px;object-fit:contain">gone</div>)html",
        u8R"html(<div style="content:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAA)html"
        u8R"html(BLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==))html"
        u8R"html(;filter:invert(1);width:60px;height:30px;object-fit:contain">gone</div>)html"},
       {u8R"html(<style>p::before{content:filter(url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==),invert(1))}</style><p>text</p>)html",
        u8R"html(<style>p::before{content:'';display:inline-block;width:8px;height:8px;)html"
        u8R"html(background:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAA)html"
        u8R"html(AH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);)html"
        u8R"html(filter:invert(1)}</style><p>text</p>)html"},
       {u8R"html(<style>p::before{content:image-set(url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 2x)}</style><p>text</p>)html",
        u8R"html(<style>p::before{content:'';display:inline-block;width:4px;height:4px;)html"
        u8R"html(background:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAA)html"
        u8R"html(AH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 0 0/4px )html"
        u8R"html(4px}</style><p>text</p>)html"},
       {u8R"html(<style>p::before{content:image-set(linear-gradient(red,blue) 1x)}</style><p>text</p>)html",
        u8R"html(<style>p::before{content:'';display:inline-block;width:300px;height:150px;)html"
        u8R"html(background:linear-gradient(red,blue)}</style><p>text</p>)html"},
       {u8R"html(<ul style="list-style-image:filter(url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==),invert(1))"><li>item</li></ul>)html",
        u8R"html(<style>li::before{content:'';display:inline-block;margin-left:-15px;)html"
        u8R"html(margin-right:7px;width:8px;height:8px;background:url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==);filter:invert(1)}</style>)html"
        u8R"html(<ul style="list-style:none"><li>item</li></ul>)html"},
       {u8R"html(<ul style="list-style-image:image-set(linear-gradient(red,blue) 1x)"><li>item</li>)html"
        u8R"html(</ul>)html",
        u8R"html(<ul style="list-style-image:linear-gradient(red,blue)"><li>item</li></ul>)html"},
       {u8R"html(<ul style="list-style-image:filter(url(data:image/png,x),invert(1))"><li>item</li>)html"
        u8R"html(</ul>)html",
        u8R"html(<ul><li>item</li></ul>)html"},
       {u8R"html(<div style="background:filter(url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==),invert(1)) 0 0/40px 40px;)html"
        u8R"html(image-rendering:pixelated;width:40px;height:40px"></div>)html",
        u8R"html(<div style="background:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAI)html"
        u8R"html(AAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg)html"
        u8R"html(==) 0 0/40px 40px;image-rendering:pixelated;filter:invert(1);width:40px;)html"
        u8R"html(height:40px"></div>)html"},
       {u8R"html(<div style="background:cross-fade(url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==) 50%,url(data:image/png;)html"
        u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbI)html"
        u8R"html(gdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==)) 0 0/40px 40px;)html"
        u8R"html(image-rendering:pixelated;width:40px;height:40px"></div>)html",
        u8R"html(<div style="background:url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAI)html"
        u8R"html(AAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg)html"
        u8R"html(==) 0 0/40px 40px;image-rendering:pixelated;width:40px;height:40px"></div>)html"},
       {u8R"html(<img src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lE)html"
        u8R"html(QVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==" )html"
        u8R"html(style="content:url(data:image/png,x)">)html",
        u8R"html(<img src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lE)html"
        u8R"html(QVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==">)html"},
       {u8R"html(<div style="content:url(data:image/png,x)" alt="no">gone</div>)html",
        u8R"html(<div><img src="data:image/png,x" style="display:block"></div>)html"},
       {u8R"html(<div style="content:url(data:image/png,x) / 'yes'">gone</div>x)html",
        u8R"html(<div><img src="data:image/png,x" alt="yes" style="display:block"></div>x)html"}});
  }

  TEST_CASE("FragmentPainting: filtered images match the render tree's",
            "[FragmentPainting][filter-effects-1:FilterCSSImageValue]")
  {
    // As backgrounds, border images, markers and masks.
    CheckScenesMatchRenderTree(
      "filter-images",
      {u8R"html(<div style="background:filter(linear-gradient(red,gold), grayscale(1));width:80px;)html"
       u8R"html(height:40px"></div><div style="background:filter(linear-gradient(red,gold), )html"
       u8R"html(blur(4px));width:80px;height:40px;margin-top:5px"></div>)html",
       u8R"html(<div style="border:10px solid;border-image:filter(linear-gradient(red,gold), )html"
       u8R"html(invert(1)) 10;width:80px;height:40px"></div>)html",
       u8R"html(<div style="width:60px;height:60px;background:filter(url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==),drop-shadow(20px 0 0 green)) 0 0/40px )html"
       u8R"html(40px no-repeat;image-rendering:pixelated"></div>)html",
       u8R"html(<div style="width:60px;height:60px;border:20px solid;box-sizing:border-box;)html"
       u8R"html(border-image:filter(url(data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAAB)html"
       u8R"html(LbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIgdHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==),i)html"
       u8R"html(nvert(1)) 3;image-rendering:pixelated"></div>)html",
       u8R"html(<ul style="list-style-image:filter(url(data:image/png;)html"
       u8R"html(base64,iVBORw0KGgoAAAANSUhEUgAAAAgAAAAICAIAAABLbSncAAAAH0lEQVR42mO4IycHR0jMOwxUlJDbIg)html"
       u8R"html(dHH06IwBEVJQDLLE7BfdxLswAAAAABJRU5ErkJggg==),invert(1))"><li>item</li></ul>)html",
       u8R"html(<div style="width:60px;height:60px;background:teal;)html"
       u8R"html(mask-image:filter(linear-gradient(black,transparent),blur(4px))"></div>)html"});
  }

  namespace
  {
    /// @brief A 32x16 JPEG of eight squares, which its metadata turns a quarter turn clockwise.
    constexpr utf8_stringview TurnedImage =
      u8"data:image/jpeg;base64,/9j/4QAiRXhpZgAATU0AKgAAAAgAAQESAAMAAAABAAYAAAAAAAD/2wBDAAQEBAQEB"
      u8"AQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAT/wAARCAAQA"
      u8"CADAREAAhEAAxEA/8QAHwAAAAAMAAAAAAAAAAAAAAAAAAECAwQFBgcICQoL/8QAFBABAAAAAAAAAAAAAAAAAAAAA"
      u8"P/aAAwDAQACAAMAAD8Adad+i+NOS0sU7BGWeOdChpNqm2oSDxD30W53aRmACIY79F8//9k=";

    /// @brief The same image as that shows it, without the metadata.
    constexpr utf8_stringview TurnedImageAsShown =
      u8"data:image/jpeg;base64,/9j/2wBDAAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEB"
      u8"AQEBAQEBAQEBAQEBAQEBAQEBAQEBAT/wAARCAAgABADAREAAhEAAxEA/8QAHwAAAAAMAAAAAAAAAAAAAAAAAAECA"
      u8"wQFBgcICQoL/8QAFBABAAAAAAAAAAAAAAAAAAAAAP/aAAwDAQACAAMAAD8AiVQkHiIGD9z+k0Y8BCClwGKODQpG1"
      u8"P8AD3kSxijUIKUeaHk8BCC//9k=";

    /// @brief The same image as it is without that turn.
    constexpr utf8_stringview TurnedImageAsStored =
      u8"data:image/jpeg;base64,/9j/2wBDAAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEB"
      u8"AQEBAQEBAQEBAQEBAQEBAQEBAQEBAT/wAARCAAQACADAREAAhEAAxEA/8QAHwAAAAAMAAAAAAAAAAAAAAAAAAECA"
      u8"wQFBgcICQoL/8QAFBABAAAAAAAAAAAAAAAAAAAAAP/aAAwDAQACAAMAAD8Adad+i+NOS0sU7BGWeOdChpNqm2oSD"
      u8"xD30W53aRmACIY79F8//9k=";

    /// @brief @p markup with each `$` in it replaced by @p image's URL.
    KRYS_NODISCARD utf8_string WithImage(utf8_stringview markup, utf8_stringview image)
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

  TEST_CASE("FragmentPainting: images are turned as their metadata says, or not",
            "[FragmentPainting][css-images-3:the-image-orientation]")
  {
    auto [name, markup] = GENERATE(
      as<Pair<const char *, utf8_stringview>> {}, Pair {"img", u8R"html(<img src="$">)html"},
      Pair {"background", u8R"html(<div style="width:90px;height:60px;background:url($)"></div>)html"},
      Pair {
        "background-position",
        u8R"html(<div style="width:50px;height:50px;background:gray url($) -9px -5px no-repeat"></div>)html"},
      Pair {"background-size",
            u8R"html(<div style="width:90px;height:60px;background:url($) 0 0/20px auto"></div>)html"},
      Pair {
        "background-contain",
        u8R"html(<div style="width:90px;height:60px;background:url($) center/contain no-repeat"></div>)html"},
      Pair {"border",
            u8R"html(<div style="width:60px;height:40px;border:12px solid;border-image:url($) 8 round">)html"
            u8R"html(</div>)html"},
      Pair {"stretched-border", u8R"html(<div style="width:60px;height:40px;border:12px solid;)html"
                                u8R"html(border-image:url($) 8 fill"></div>)html"},
      Pair {"mask", u8R"html(<div style="width:90px;height:60px;background:teal;mask-image:url($);)html"
                    u8R"html(mask-mode:luminance"></div>)html"},
      Pair {"marker", u8R"html(<ul style="margin-left:60px;font:16px/20px 'Liberation Sans';)html"
                      u8R"html(list-style-image:url($)"><li>one<li>two</ul>)html"},
      Pair {"inside-marker",
            u8R"html(<ul style="font:16px/20px 'Liberation Sans';list-style:inside url($)">)html"
            u8R"html(<li>one</ul>)html"},
      Pair {"generated", u8R"html(<style>p::before{content:url($)}</style><p>text</p>)html"},
      Pair {"content", u8R"html(<div style="content:url($);width:60px"></div>)html"},
      Pair {"filtered",
            u8R"html(<div style="width:90px;height:60px;background:filter(url($),opacity(.5))"></div>)html"},
      Pair {"cross-fade", u8R"html(<div style="width:90px;height:60px;)html"
                          u8R"html(background:cross-fade(url($) 50%,url($)) no-repeat"></div>)html"},
      Pair {"image-set",
            u8R"html(<div style="width:90px;height:60px;background:image-set(url($) 1x)"></div>)html"},
      Pair {"object-fit", u8R"html(<img src="$" style="width:80px;height:50px;object-fit:contain;)html"
                          u8R"html(background:gray">)html"});
    auto turned = WithImage(markup, TurnedImage);
    auto unturned = u8"<div style=\"image-orientation:none\">" + turned + u8"</div>";
    CheckScenesPaintLike(("turned-image-" + std::string(name)).c_str(),
                         {{turned, WithImage(markup, TurnedImageAsShown)},
                          {unturned, u8"<div>" + WithImage(markup, TurnedImageAsStored) + u8"</div>"}});
    CheckScenesMatchRenderTree(("turned-image-" + std::string(name)).c_str(), {turned, unturned});
  }

  TEST_CASE("FragmentPainting: the canvas's background is turned as the element's it comes from",
            "[FragmentPainting][css-images-3:the-image-orientation][css-backgrounds-3:special-backgrounds]")
  {
    // The render tree sizes it by the root's `image-orientation`.
    constexpr auto body = utf8_stringview {u8"<style>body { background: url($) }</style>"};
    CheckScenesPaintLike("turned-canvas",
                         {{WithImage(body, TurnedImage), WithImage(body, TurnedImageAsShown)},
                          {u8"<style>body { image-orientation: none }</style>" + WithImage(body, TurnedImage),
                           WithImage(body, TurnedImageAsStored)}});
  }

  TEST_CASE("FragmentPainting: object-fit goes by an image's own size with size containment",
            "[FragmentPainting][css-images-3:the-object-fit][css-contain-2:containment-size]")
  {
    auto fit = GENERATE(as<utf8_string> {}, u8"contain", u8"none", u8"cover", u8"scale-down");
    auto image = [&](utf8_stringview size)
    {
      return WithImage(u8R"html(<img src="$" style=")html", TurnedImageAsStored) + utf8_string(size)
             + u8";background:gray;object-fit:" + fit + u8"\">";
    };
    auto canvas = [&](utf8_stringview size)
    {
      return u8R"html(<style>canvas{background:gray;border:2px solid;object-position:0 0;object-fit:)html"
             + fit + u8R"html(}</style><canvas width=30 height=20 style=")html" + utf8_string(size)
             + u8"\"></canvas>";
    };
    CheckScenesPaintLike(
      "size-contained-image",
      {{image(u8"contain:size;width:80px;height:50px"), image(u8"width:80px;height:50px")},
       {image(u8"contain:size;contain-intrinsic-size:60px 40px"), image(u8"width:60px;height:40px")},
       {canvas(u8"contain:size;width:80px;height:50px"), canvas(u8"width:80px;height:50px")}});
  }

  TEST_CASE("FragmentPainting: first lines and letters are painted in their styles",
            "[FragmentPainting][css-pseudo-4:first-line-inheritance]")
  {
    // Their padding, borders, margins and shadows, and the containing blocks they form, are in ems of the
    // first line's font there.
    CheckScenesPaintLike(
      "first-line-edges",
      {{u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}.s{padding:0 .5em;background:silver}</style>)html"
        u8R"html(<div>a<span class="s">bc</span>d eeeeee ffff</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.s{padding:0 15px;background:silver}</style>)html"
        u8R"html(<div class="f">a<span class="s">bc</span>d</div><div>eeeeee ffff</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}.s{border:.2em solid;border-radius:.5em;margin:0 .5em}</style>)html"
        u8R"html(<div>a<span class="s">bc</span>d eeeeee ffff</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.s{border:6px solid;border-radius:15px;)html"
        u8R"html(margin:0 15px}</style><div class="f">a<span class="s">bc</span>d</div>)html"
        u8R"html(<div>eeeeee ffff</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}.s{box-shadow:.2em .2em red;background:silver}</style>)html"
        u8R"html(<div>a<span class="s">bc</span>d eeeeee ffff</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.s{box-shadow:6px 6px red;background:silver}</style>)html"
        u8R"html(<div class="f">a<span class="s">bc</span>d</div><div>eeeeee ffff</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}.s{padding:0 .5em;background:silver}b{border:.1em solid}</style>)html"
        u8R"html(<div>a<span class="s">b<b>c</b>d</span> eeeeee ffff</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.s{padding:0 15px;)html"
        u8R"html(background:silver}b{border:3px solid}</style><div class="f">a<span )html"
        u8R"html(class="s">b<b>c</b>d</span></div><div>eeeeee ffff</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px;)html"
        u8R"html(direction:rtl}div::first-line{font-size:30px;color:green}.s{padding-left:.5em;)html"
        u8R"html(border-right:.2em solid;background:silver}</style>)html"
        u8R"html(<div>a<span class="s">bc</span>d eeeeee ffff</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px;)html"
        u8R"html(direction:rtl}.f{font-size:30px;color:green;white-space:nowrap}.s{padding-left:15px;)html"
        u8R"html(border-right:6px solid;background:silver}</style>)html"
        u8R"html(<div class="f">a<span class="s">bc</span>d</div><div>eeeeee ffff</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px;)html"
        u8R"html(text-wrap:balance}div::first-line{font-size:30px;color:green}.s{padding:0 .5em;)html"
        u8R"html(background:silver}</style><div>a <span class="s">bc</span> d eeeeee ffff gg</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.s{padding:0 15px;background:silver}</style>)html"
        u8R"html(<div class="f">a <span class="s">bc</span> d</div><div>eeeeee ffff gg</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:max-content;)html"
        u8R"html(background:#eee}div::first-line{font-size:30px;color:green}.s{padding:0 .5em;)html"
        u8R"html(background:silver}</style><div>a<span class="s">bc</span>d</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:max-content;)html"
        u8R"html(background:#eee}.f{font-size:30px;color:green;white-space:nowrap}.s{padding:0 15px;)html"
        u8R"html(background:silver}</style><div class="f">a<span class="s">bc</span>d</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}span{position:relative;border:.2em solid}i{position:absolute;inset:0;)html"
        u8R"html(background:rgb(255 0 0/.4)}</style><div>a<span>bc<i></i></span>d eeeeee ffff</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}span{position:relative;)html"
        u8R"html(border:6px solid}i{position:absolute;inset:0;background:rgb(255 0 0/.4)}</style>)html"
        u8R"html(<div class="f">a<span>bc<i></i></span>d</div><div>eeeeee ffff</div>)html"}});
    // Each piece of an inline box is in its line's style, but its outline in the first one's.
    CheckScenesPaintLike(
      "first-line-pieces",
      {{u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}span{padding:0 .5em;background:linear-gradient(currentcolor,currentco)html"
        u8R"html(lor)}</style><div>a<span>bc d eeeeee ffff</span> g</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.p{padding-left:15px;)html"
        u8R"html(background:green}.q{padding-right:10px;background:black}</style>)html"
        u8R"html(<div class="f">a<span class="p">bc d</span></div><div>)html"
        u8R"html(<span class="q">eeeeee ffff</span> g</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}span{border:.2em solid}</style><div>a<span>bc d eeeeee ffff</span> )html"
        u8R"html(g</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.p{border:6px solid;)html"
        u8R"html(border-right:0}.q{border:4px solid;border-left:0}</style>)html"
        u8R"html(<div class="f">a<span class="p">bc d</span></div><div>)html"
        u8R"html(<span class="q">eeeeee ffff</span> g</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}span{box-decoration-break:clone;padding:0 .5em;)html"
        u8R"html(background:silver}</style><div>a<span>bc d eeeeee ffff</span> g</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.p{padding:0 15px;)html"
        u8R"html(background:silver}.q{padding:0 10px;background:silver}</style>)html"
        u8R"html(<div class="f">a<span class="p">bc d</span></div><div>)html"
        u8R"html(<span class="q">eeeeee ffff</span> g</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}span{position:relative;top:.5em;background:silver}</style>)html"
        u8R"html(<div>a<span>bc d eeeeee ffff</span> g</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.p{position:relative;top:15px;)html"
        u8R"html(background:silver}.q{position:relative;top:10px;background:silver}</style>)html"
        u8R"html(<div class="f">a<span class="p">bc d</span></div><div>)html"
        u8R"html(<span class="q">eeeeee ffff</span> g</div>)html"},
       {u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}div::first-line{font-size:30)html"
        u8R"html(px;color:green}span{outline:3px solid}</style><div>a<span>bc d eeeeee ffff</span> )html"
        u8R"html(g</div>)html",
        u8R"html(<style>div{font:20px/40px 'Liberation Sans';width:150px}.f{font-size:30px;)html"
        u8R"html(color:green;white-space:nowrap}.p{outline:3px solid green}.q{outline:3px solid )html"
        u8R"html(green}</style><div class="f">a<span class="p">bc d</span></div><div>)html"
        u8R"html(<span class="q">eeeeee ffff</span> g</div>)html"}});
    // The first block in the flow has its ancestors' first line, but not a block after something else.
    CheckScenesPaintLike(
      "first-line-boxes",
      {{u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.l::first-line{color:green;)html"
        u8R"html(font-size:26px}</style><div class="l"><i style="float:right">f</i><div>Text</div>)html"
        u8R"html(</div><div class="l"><b>ab</b><div>Text</div></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.g{color:green;font-size:26px}</style>)html"
        u8R"html(<div><i style="float:right">f</i><div class="g">Text</div></div><div class="g">)html"
        u8R"html(<b>ab</b></div><div>Text</div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.l::first-line{color:green;)html"
        u8R"html(font-size:26px}</style><div class="l"><div style="overflow:hidden">Text</div><div>)html"
        u8R"html(<p style="margin:0">Text</p></div></div><div class="l">)html"
        u8R"html(<div style="display:flex">ab</div><div>Text</div></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.g{color:green;font-size:26px}</style>)html"
        u8R"html(<div class="g">Text</div><div>Text</div><div>ab</div><div>Text</div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.l::first-line{color:green;)html"
        u8R"html(font-size:26px}.l::after{content:"after";display:block}</style>)html"
        u8R"html(<div class="l">Text</div><div class="l"></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.g{color:green;font-size:26px}</style>)html"
        u8R"html(<div class="g">Text</div><div>after</div><div class="g">after</div>)html"}});
    // What's on it inherits from it: through display: contents, quotes and rubies, from nested ones, and past
    // a ::first-line that can't apply.
    CheckScenesPaintLike(
      "first-line-inheritance",
      {{u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.l::first-line{color:green;)html"
        u8R"html(font-size:26px}</style><div class="l"><span style="display:contents;)html"
        u8R"html(color:blue">ab <b>Text</b></span> cd</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.g{color:green;font-size:26px}</style>)html"
        u8R"html(<div class="g"><span style="color:blue">ab <b>Text</b></span> cd</div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.l::first-line{color:green;)html"
        u8R"html(font-size:26px}</style><div class="l"><q>Text</q> <ruby>ab<rt>c</rt></ruby></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.g{color:green;font-size:26px}</style>)html"
        u8R"html(<div class="g"><q>Text</q> <ruby>ab<rt style="font-size:10px;color:black">c</rt>)html"
        u8R"html(</ruby></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.o::first-line{color:green}.i::first-li)html"
        u8R"html(ne{font-size:26px}</style><div class="o"><div class="i">Text</div></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.g{color:green;font-size:26px}</style>)html"
        u8R"html(<div class="g">Text</div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}*::first-line{color:green}</style>)html"
        u8R"html(<div>a <b>Text</b> <i style="color:blue">it</i></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}</style>)html"
        u8R"html(<div style="color:green">a <b>Text</b> <i style="color:blue">it</i></div>)html"}});
    // A first letter is found past empty inline boxes, in formatting contexts' roots and in rubies.
    CheckScenesPaintLike(
      "first-letters",
      {{u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.f::first-letter{color:red}</style>)html"
        u8R"html(<div class="f"><b></b> <i>Text</i></div><div class="f">)html"
        u8R"html(<div style="overflow:hidden">Text</div></div><div class="f"><ruby>Text<rt>a</rt>)html"
        u8R"html(</ruby></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}u{color:red;)html"
        u8R"html(text-decoration:none}</style><div><i><u>T</u>ext</i></div><div><u>T</u>ext</div>)html"
        u8R"html(<div><ruby><u>T</u>ext<rt>a</rt></ruby></div>)html"}});
  }

  TEST_CASE("FragmentPainting: lines aren't cut at the edges of their columns",
            "[FragmentPainting][css-break-3:monolithic]")
  {
    // A line is in a column by its line box, and what of it reaches past the column is painted there, not in
    // the next.
    CheckScenesPaintLike(
      "column-lines",
      {{u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:10px}</style>)html"
        u8R"html(<div class="c" style="columns:2;column-gap:20px">jq <u>gp</u>)html"
        u8R"html(<br>pj Áq<br>Áj gq<br>qj pg</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:10px}</style>)html"
        u8R"html(<div class="c" style="height:20px"><div class="k" style="left:0px">jq <u>gp</u>)html"
        u8R"html(<br>pj Áq</div><div class="k" style="left:110px">Áj gq<br>qj pg</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:1}</style>)html"
        u8R"html(<div class="c" style="columns:2;column-gap:20px">jq <u>gp</u>)html"
        u8R"html(<br>pj Áq<br>Áj gq<br>qj pg</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:1}</style>)html"
        u8R"html(<div class="c" style="height:40px"><div class="k" style="left:0px">jq <u>gp</u>)html"
        u8R"html(<br>pj Áq</div><div class="k" style="left:110px">Áj gq<br>qj pg</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7}</style>)html"
        u8R"html(<div class="c" style="columns:2;column-gap:20px;column-fill:auto;)html"
        u8R"html(height:28px">jq <u>gp</u><br>pj Áq<br>Áj gq<br>qj pg</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7}</style>)html"
        u8R"html(<div class="c" style="height:28px"><div class="k" style="left:0px">jq <u>gp</u>)html"
        u8R"html(<br>pj Áq</div><div class="k" style="left:110px">Áj gq<br>qj pg</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7}.s{backgrou)html"
        u8R"html(nd:#cdf;padding:3px}</style><div class="c" style="columns:2;column-gap:20px;)html"
        u8R"html(column-fill:auto;height:28px"><span class="s">jq</span><br>pj<br>)html"
        u8R"html(<span class="s">Áj</span><br>qj</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7}.s{backgrou)html"
        u8R"html(nd:#cdf;padding:3px}</style><div class="c" style="height:28px">)html"
        u8R"html(<div class="k" style="left:0px"><span class="s">jq</span><br>pj</div>)html"
        u8R"html(<div class="k" style="left:110px"><span class="s">Áj</span><br>qj</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:30px}</style>)html"
        u8R"html(<div class="c" style="columns:2;column-gap:20px;column-fill:auto;)html"
        u8R"html(height:20px">jq <u>gp</u><br>pj Áq<br>Áj gq</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:30px}</style>)html"
        u8R"html(<div class="c" style="height:20px"><div class="k" style="left:0px">jq <u>gp</u>)html"
        u8R"html(</div><div class="k" style="left:110px">pj Áq</div>)html"
        u8R"html(<div class="k" style="left:220px">Áj gq</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{opacity:.5;)html"
        u8R"html(line-height:.7}</style><div class="c" style="columns:2;column-gap:20px;)html"
        u8R"html(column-fill:auto;height:28px">jq <u>gp</u><br>pj Áq<br>Áj gq<br>qj pg</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{opacity:.5;)html"
        u8R"html(line-height:.7}</style><div class="c" style="height:28px">)html"
        u8R"html(<div class="k" style="left:0px">jq <u>gp</u><br>pj Áq</div>)html"
        u8R"html(<div class="k" style="left:110px">Áj gq<br>qj pg</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{}</style>)html"
        u8R"html(<div class="c" style="columns:2;column-gap:20px;column-fill:auto;height:30px">a<br>)html"
        u8R"html(<img width=20 height=40 style="background:teal"><br>b</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{}</style>)html"
        u8R"html(<div class="c" style="height:30px"><div class="k" style="left:0px">a</div>)html"
        u8R"html(<div class="k" style="left:110px"><img width=20 height=40 style="background:teal">)html"
        u8R"html(</div><div class="k" style="left:220px">b</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7;)html"
        u8R"html(direction:rtl}</style><div class="c" style="columns:2;column-gap:20px;)html"
        u8R"html(column-fill:auto;height:28px">jq <u>gp</u><br>pj Áq<br>Áj gq<br>qj pg</div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7;)html"
        u8R"html(direction:rtl}</style><div class="c" style="height:28px">)html"
        u8R"html(<div class="k" style="left:110px">jq <u>gp</u><br>pj Áq</div>)html"
        u8R"html(<div class="k" style="left:0px">Áj gq<br>qj pg</div></div>)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7;orphans:1;)html"
        u8R"html(widows:1}p{margin:0;)html"
        u8R"html(background:#cdf}</style><div class="c" style="columns:2;column-gap:20px;)html"
        u8R"html(column-fill:auto;height:28px"><p>jq<br>pj<br>Áj</p>)html"
        u8R"html(<p style="background:#fdc">gq<br>jj</p></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{position:relative;width:200px;)html"
        u8R"html(border:1px solid}.k{position:absolute;top:0;width:90px}.c{line-height:.7}p{margin:0;)html"
        u8R"html(background:#cdf}</style><div class="c" style="height:28px">)html"
        u8R"html(<div class="k" style="left:0"><p>jq<br>pj</p></div>)html"
        u8R"html(<div class="k" style="left:110px"><p>Áj</p><p style="background:#fdc">gq</p></div>)html"
        u8R"html(<div class="k" style="left:220px"><p style="background:#fdc">jj</p></div></div>)html"}});
  }

  TEST_CASE("FragmentPainting: a contained body keeps its background and overflow",
            "[FragmentPainting][css-contain-2:contain-property]")
  {
    // Neither the canvas nor the viewport takes them from a body, or in a root, with containment.
    CheckScenesMatchRenderTree(
      "contained-bodies",
      {u8R"html(<style>html{}body{contain:paint;background:teal}div{height:30px}</style>)html"
       u8R"html(<div>text</div>)html",
       u8R"html(<style>html{contain:layout}body{background:teal}div{height:30px}</style>)html"
       u8R"html(<div>text</div>)html",
       u8R"html(<style>html{}body{contain:size;height:60px;background:teal}div{height:30px}</style>)html"
       u8R"html(<div>text</div>)html",
       u8R"html(<style>html{contain:style}body{background:linear-gradient(teal,navy)}div{height:30px})html"
       u8R"html(</style><div>text</div>)html",
       u8R"html(<style>html{background:silver;contain:paint}body{background:teal}div{height:30px}</st)html"
       u8R"html(yle><div>text</div>)html",
       u8R"html(<style>html{}body{contain:paint;overflow:hidden;height:90px;)html"
       u8R"html(background:teal}div{height:150px}</style><div>text</div>)html",
       u8R"html(<style>html{}body{contain:style;overflow:auto;height:90px;width:200px;)html"
       u8R"html(background:teal}div{height:150px}</style><div>text</div>)html",
       u8R"html(<style>html{}body{contain:layout;overflow:clip;height:90px;)html"
       u8R"html(background:teal}div{height:150px}</style><div>text</div>)html"});
    CheckScenesPaintLike(
      "contained-body-scrollbars",
      {{u8R"html(<style>html{contain:layout}body{overflow:scroll;height:90px;width:200px;)html"
        u8R"html(background:teal}div{height:150px}</style><div>text</div>)html",
        u8R"html(<style>section{overflow:scroll;height:90px;width:200px;background:teal})html"
        u8R"html(div{height:150px}</style><section><div>text</div></section>)html"}});
  }

  TEST_CASE("FragmentPainting: a box without room for a scrollbar doesn't show one", "[FragmentPainting]")
  {
    CheckScenesPaintLike(
      "no-scrollbar-room",
      {{u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.s{overflow:auto;)html"
        u8R"html(width:200px}i{position:absolute;top:0;left:0;width:300px;height:100px;)html"
        u8R"html(background:teal}</style><div class="s"><div style="position:relative"><i></i></div>)html"
        u8R"html(</div>end)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}</style>end)html"},
       {u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.s{overflow:auto;width:0;)html"
        u8R"html(height:50px}</style><div class="s"><div style="height:100px"></div></div>end)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}</style><div style="height:50px">)html"
        u8R"html(</div>end)html"}});
  }

  TEST_CASE("FragmentPainting: a column shows nothing of what comes after a spanner",
            "[FragmentPainting][css-multicol-1:spanning-columns]")
  {
    CheckScenesPaintLike(
      "column-set-ends",
      {{u8R"html(<style>body{font:20px/24px 'Liberation Sans'}.c{columns:2;column-gap:0;width:90px;)html"
        u8R"html(position:absolute;top:0;left:0}.c div{height:20px;break-inside:avoid}</style>)html"
        u8R"html(<div class="c"><div style="background:green"></div><div style="background:blue">)html"
        u8R"html(</div><div style="background:teal"></div><div style="column-span:all;height:10px;)html"
        u8R"html(background:silver"></div><div style="height:30px;background:red"></div></div>)html",
        u8R"html(<style>body{font:20px/24px 'Liberation Sans'}div{position:absolute;width:45px;)html"
        u8R"html(height:20px}</style><div style="left:0;top:0;background:green"></div>)html"
        u8R"html(<div style="left:0;top:20px;background:blue"></div>)html"
        u8R"html(<div style="left:45px;top:0;background:teal"></div>)html"
        u8R"html(<div style="left:0;top:40px;width:90px;height:10px;background:silver"></div>)html"
        u8R"html(<div style="left:0;top:50px;width:45px;height:30px;background:red"></div>)html"}});
  }

  TEST_CASE("FragmentPainting: boxes that columns break match the render tree's",
            "[FragmentPainting][css-break-3:break-decoration]")
  {
    // Their borders, backgrounds, corners and inset shadows are the whole box's, sliced where it breaks.
    CheckScenesMatchRenderTree(
      "broken-boxes",
      {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="height:100px;border:6px solid #238;background:#dde4ff;)html"
       u8R"html(box-sizing:border-box"></div><div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="height:100px;border-radius:24px;background:#9c6;)html"
       u8R"html(border:3px solid #a40;box-sizing:border-box"></div>)html"
       u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="height:100px;box-shadow:inset 5px 5px 3px 2px #a40;)html"
       u8R"html(background:#fff"></div><div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="height:100px;border:12px solid;)html"
       u8R"html(border-image:linear-gradient(135deg,#c35,#fd6 50%,#238) 12;box-sizing:border-box">)html"
       u8R"html(</div><div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="height:100px;background:linear-gradient(135deg,#c35,#fd6 )html"
       u8R"html(50%,#238)"></div><div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="height:100px;background:linear-gradient(135deg,#c35,#fd6 50%,#238);)html"
       u8R"html(padding:9px 5px;border:3px dashed #238;background-clip:content-box;)html"
       u8R"html(background-origin:content-box;box-sizing:border-box"></div>)html"
       u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="overflow:clip;border-radius:20px;height:90px;background:#dde4ff;)html"
       u8R"html(border:2px solid #238"><div style="height:130px;width:110%;)html"
       u8R"html(background:linear-gradient(135deg,#c35,#fd6 50%,#238)"></div></div>)html"
       u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><div style="overflow:hidden;border-radius:20px;max-height:90px;)html"
       u8R"html(background:#dde4ff;border:2px solid #238"><p style="height:60px;background:#fd6;)html"
       u8R"html(width:110%">one</p><p style="height:60px;background:#9cf;width:110%">two</p></div>)html"
       u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c" style="direction:rtl;border:1px solid">)html"
       u8R"html(<div style="height:20px;background:#3a6"></div>)html"
       u8R"html(<div style="height:100px;border:6px solid #238;)html"
       u8R"html(background:linear-gradient(135deg,#c35,#fd6 50%,#238);box-sizing:border-box;)html"
       u8R"html(border-radius:12px"></div><div style="height:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c" style="writing-mode:vertical-rl;height:170px;)html"
       u8R"html(width:60px"><div style="width:20px;background:#3a6"></div>)html"
       u8R"html(<div style="width:100px;border:6px solid #238;background:linear-gradient(135deg,#c35,)html"
       u8R"html(#fd6 50%,#238);box-sizing:border-box;border-radius:12px"></div>)html"
       u8R"html(<div style="width:20px;background:#3a6"></div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
       u8R"html(</div><p style="background:#fd6;border:2px solid #a40;)html"
       u8R"html(padding:3px">Text in a paragraph with borders that breaks between its lines.</p>)html"
       u8R"html(</div>)html"});
    // A spanner isn't in the layer of a box that it's in.
    CheckScenesMatchRenderTree(
      "broken-box-spanners",
      {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c" style="height:auto;column-fill:balance">)html"
       u8R"html(<div style="opacity:.5;background:#d26">Text <div style="column-span:all;)html"
       u8R"html(background:#238;color:#fff">Spanner</div>after it</div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c" style="height:auto;column-fill:balance">)html"
       u8R"html(<div style="position:relative;left:12px;background:#dde4ff">Text <div )html"
       u8R"html(style="column-span:all;background:#238;color:#fff">Spanner</div>after it</div></div>)html",
       u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
       u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
       u8R"html(column-fill:auto}</style><div class="c" style="height:auto;column-fill:balance">)html"
       u8R"html(<div style="position:relative;z-index:-1;background:#dde4ff">Text <div )html"
       u8R"html(style="column-span:all;background:#238;color:#fff;)html"
       u8R"html(margin-top:-6px">Spanner</div>after it</div></div>)html"});
  }

  TEST_CASE("FragmentPainting: boxes that columns break where the render tree is wrong",
            "[FragmentPainting][css-break-3:break-decoration][css-break-3:transforms]")
  {
    // The whole box's, sliced: outer shadows, clip paths and masks.
    CheckScenesPaintLike(
      "broken-box-slices",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;box-shadow:5px 5px 3px 2px #888;background:#fff">)html"
        u8R"html(</div><div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;)html"
        u8R"html(clip-path:inset(-30px -30px 0 -30px)"><div style="height:100px;)html"
        u8R"html(box-shadow:5px 5px 3px 2px #888;background:#fff"></div></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px;)html"
        u8R"html(clip-path:inset(0 -30px -30px -30px)"><div style="margin-top:-40px;height:100px;)html"
        u8R"html(box-shadow:5px 5px 3px 2px #888;background:#fff"></div></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;clip-path:circle(38px);background:#36c"></div>)html"
        u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;overflow:hidden">)html"
        u8R"html(<div style="height:100px;clip-path:circle(38px);background:#36c"></div></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px;overflow:hidden">)html"
        u8R"html(<div style="margin-top:-40px;height:100px;clip-path:circle(38px);background:#36c">)html"
        u8R"html(</div></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;clip-path:inset(4px 6px round 14px);)html"
        u8R"html(background:#36c"></div><div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;overflow:hidden">)html"
        u8R"html(<div style="height:100px;clip-path:inset(4px 6px round 14px);background:#36c">)html"
        u8R"html(</div></div><div class="k" style="left:108px;top:8px;height:60px;overflow:hidden">)html"
        u8R"html(<div style="margin-top:-40px;height:100px;clip-path:inset(4px 6px round 14px);)html"
        u8R"html(background:#36c"></div></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;mask-image:linear-gradient(#000,transparent);)html"
        u8R"html(background:#36c"></div><div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;overflow:hidden">)html"
        u8R"html(<div style="height:100px;mask-image:linear-gradient(#000,transparent);)html"
        u8R"html(background:#36c"></div></div><div class="k" style="left:108px;top:8px;height:60px;)html"
        u8R"html(overflow:hidden"><div style="margin-top:-40px;height:100px;)html"
        u8R"html(mask-image:linear-gradient(#000,transparent);background:#36c"></div></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;border:6px solid #238;background:#fd6;)html"
        u8R"html(box-sizing:border-box;border-radius:14px;clip-path:inset(4px round 9px)"></div>)html"
        u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;overflow:hidden">)html"
        u8R"html(<div style="height:100px;border:6px solid #238;background:#fd6;)html"
        u8R"html(box-sizing:border-box;border-radius:14px;clip-path:inset(4px round 9px)"></div>)html"
        u8R"html(</div><div class="k" style="left:108px;top:8px;height:60px;overflow:hidden">)html"
        u8R"html(<div style="margin-top:-40px;height:100px;border:6px solid #238;background:#fd6;)html"
        u8R"html(box-sizing:border-box;border-radius:14px;clip-path:inset(4px round 9px)"></div>)html"
        u8R"html(</div>)html"}});
    // Each fragment's own: outlines, offsets, transforms and filters; a box with no height has them in each
    // column that its content is in.
    CheckScenesPaintLike(
      "broken-box-effects",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;outline:3px solid #a40;background:#dde4ff;)html"
        u8R"html(outline-offset:-4px"></div><div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;outline:3px solid #a40;)html"
        u8R"html(background:#dde4ff;outline-offset:-4px"></div><div class="k" style="left:108px;)html"
        u8R"html(top:8px;height:60px;outline:3px solid #a40;background:#dde4ff;outline-offset:-4px">)html"
        u8R"html(</div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;position:relative;left:5px;top:7px;background:#d26;)html"
        u8R"html(opacity:.7"></div><div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:13px;top:35px;height:40px;background:#d26;opacity:.7">)html"
        u8R"html(</div><div class="k" style="left:113px;top:15px;height:60px;background:#d26;)html"
        u8R"html(opacity:.7"></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;transform:rotate(8deg);background:#36c"></div>)html"
        u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;transform:rotate(8deg);)html"
        u8R"html(background:#36c"></div><div class="k" style="left:108px;top:8px;height:60px;)html"
        u8R"html(transform:rotate(8deg);background:#36c"></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;transform:scale(.8);transform-origin:0 100%;)html"
        u8R"html(background:#36c"></div><div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;transform:scale(.8);)html"
        u8R"html(transform-origin:0 100%;background:#36c"></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px;transform:scale(.8);)html"
        u8R"html(transform-origin:0 100%;background:#36c"></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:100px;filter:blur(2px);background:#36c"></div>)html"
        u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:208px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;filter:blur(2px);)html"
        u8R"html(background:#36c"></div><div class="k" style="left:108px;top:8px;height:60px;)html"
        u8R"html(filter:blur(2px);background:#36c"></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:20px;background:#3a6">)html"
        u8R"html(</div><div style="height:0;outline:2px solid #a40;position:relative">)html"
        u8R"html(<p style="height:70px;background:#fd6">over</p></div>)html"
        u8R"html(<div style="height:20px;background:#3a6"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:20px;background:#3a6"></div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:0px;outline:2px solid #a40">)html"
        u8R"html(<p style="height:40px;background:#fd6">over</p></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:0px;outline:2px solid #a40">)html"
        u8R"html(<p style="height:30px;background:#fd6"></p></div>)html"}});
    // All of a box's fragments are under those of a box after it.
    CheckScenesPaintLike(
      "broken-layer-order",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:0">)html"
        u8R"html(<div style="position:relative;height:100px;background:#36c"></div></div>)html"
        u8R"html(<div style="position:relative;left:80px;top:5px;height:30px;background:#c35"></div>)html"
        u8R"html(</div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px;background:#36c"></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:40px;background:#36c"></div>)html"
        u8R"html(<div class="k" style="left:88px;top:13px;height:30px;background:#c35"></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><div style="height:0">ab <span )html"
        u8R"html(style="position:relative">cd<b style="display:block;height:100px;background:#36c">)html"
        u8R"html(</b></span></div><div style="position:relative;left:80px;top:15px;height:30px;)html"
        u8R"html(background:#c35"></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px">ab cd</div>)html"
        u8R"html(<div class="k" style="left:8px;top:28px;height:40px;background:#36c"></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px;background:#36c"></div>)html"
        u8R"html(<div class="k" style="left:88px;top:23px;height:30px;background:#c35"></div>)html"}});
  }

  TEST_CASE("FragmentPainting: lines that columns break apart",
            "[FragmentPainting][css-break-3:break-decoration]")
  {
    // An inline box is sliced along its lines from column to column, and outlined in each; one that's
    // positioned is painted in all of them.
    CheckScenesPaintLike(
      "broken-lines",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><p>Some text with <span style="border:2px )html"
        u8R"html(solid #a40;background:linear-gradient(135deg,#c35,#fd6 50%,#238);padding:0 3px;)html"
        u8R"html(color:#fff">an inline box that goes over several lines and columns of it</span> and )html"
        u8R"html(more.</p></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px;overflow:hidden">)html"
        u8R"html(<p>Some text with <span style="border:2px solid #a40;)html"
        u8R"html(background:linear-gradient(135deg,#c35,#fd6 50%,#238);padding:0 3px;)html"
        u8R"html(color:#fff">an inline box that goes over several lines and columns of it</span> and )html"
        u8R"html(more.</p></div><div class="k" style="left:108px;top:8px;height:60px;)html"
        u8R"html(overflow:hidden"><p style="margin-top:-60px">Some text with <span style="border:2px )html"
        u8R"html(solid #a40;background:linear-gradient(135deg,#c35,#fd6 50%,#238);padding:0 3px;)html"
        u8R"html(color:#fff">an inline box that goes over several lines and columns of it</span> and )html"
        u8R"html(more.</p></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c">Some text with <span style="border:2px )html"
        u8R"html(solid #a40;background:linear-gradient(135deg,#c35,#fd6 50%,#238);padding:0 3px;)html"
        u8R"html(color:#fff">an inline box that goes over several lines and columns of it</span> and )html"
        u8R"html(more.</div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px;overflow:hidden">)html"
        u8R"html(<p>Some text with <span style="border:2px solid #a40;)html"
        u8R"html(background:linear-gradient(135deg,#c35,#fd6 50%,#238);padding:0 3px;)html"
        u8R"html(color:#fff">an inline box that goes over several lines and columns of it</span> and )html"
        u8R"html(more.</p></div><div class="k" style="left:108px;top:8px;height:60px;)html"
        u8R"html(overflow:hidden"><p style="margin-top:-60px">Some text with <span style="border:2px )html"
        u8R"html(solid #a40;background:linear-gradient(135deg,#c35,#fd6 50%,#238);padding:0 3px;)html"
        u8R"html(color:#fff">an inline box that goes over several lines and columns of it</span> and )html"
        u8R"html(more.</p></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><p>ab <span style="outline:2px solid )html"
        u8R"html(#a40">cd ef<br>gh ij<br>kl mn<br>op qr</span> st</p></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px">)html"
        u8R"html(<p>ab <span style="outline:2px solid #a40">cd ef<br>gh ij<br>kl mn</span></p></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px"><p>)html"
        u8R"html(<span style="outline:2px solid #a40">op qr</span> st</p></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c">ab <span style="outline:2px solid #a40">cd )html"
        u8R"html(ef<br>gh ij<br>kl mn<br>op qr</span> st</div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px">)html"
        u8R"html(<p>ab <span style="outline:2px solid #a40">cd ef<br>gh ij<br>kl mn</span></p></div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px"><p>)html"
        u8R"html(<span style="outline:2px solid #a40">op qr</span> st</p></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c">ab cd<br>ef gh<br>ij kl<br>mn <span )html"
        u8R"html(style="position:relative;top:2px;background:#fc8">op qr<br>st uv</span> wx</div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px">ab cd<br>ef gh<br>ij kl</div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px">mn <span )html"
        u8R"html(style="position:relative;top:2px;background:#fc8">op qr<br>st uv</span> wx</div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><p>ab cd<br>ef gh<br>ij kl<br>mn <span )html"
        u8R"html(style="position:relative;top:2px;background:#fc8">op qr<br>st uv</span> wx</p></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px">ab cd<br>ef gh<br>ij kl</div>)html"
        u8R"html(<div class="k" style="left:108px;top:8px;height:60px">mn <span )html"
        u8R"html(style="position:relative;top:2px;background:#fc8">op qr<br>st uv</span> wx</div>)html"}});
    // Only the first line takes the first line's style.
    CheckScenesPaintLike(
      "broken-first-line",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}.f::first-line{background:#fd6;color:#a40}</style><div class="c">)html"
        u8R"html(<p class="f" style="padding-top:50px">ab cd<br>ef gh<br>ij kl<br>mn</p></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}.f::first-line{background:#fd6;)html"
        u8R"html(color:#a40}</style><div class="k" style="left:108px;top:8px;height:60px">)html"
        u8R"html(<p class="f">ab cd<br>ef gh<br>ij kl</p></div><div class="k" style="left:208px;)html"
        u8R"html(top:8px;height:60px"><p>mn</p></div>)html"}});
    // What can't break is whole in the column it starts in.
    CheckScenesPaintLike(
      "tall-image",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.c{width:290px;columns:3;column-gap:10px;height:60px;)html"
        u8R"html(column-fill:auto}</style><div class="c"><img style="display:block;)html"
        u8R"html(border:5px solid #238;background:#fd6;width:40px;height:80px"><p>after</p></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}.k{position:absolute;width:90px}</style>)html"
        u8R"html(<div class="k" style="left:8px;top:8px;height:60px">)html"
        u8R"html(<img style="display:block;border:5px solid #238;background:#fd6;width:40px;)html"
        u8R"html(height:80px"></div><div class="k" style="left:108px;top:8px;height:60px">)html"
        u8R"html(<p>after</p></div>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG image elements", "[FragmentPainting][svg:ImageElement]")
  {
    // Fitted by `preserveAspectRatio`, smoothed or not, transformed, with effects, in masks, patterns and
    // clips, none, broken ones, and in a `<use>`.
    CheckScenesMatchRenderTree(
      "svg-image-elements",
      {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<image href="@picture@" x="10" y="10"/><image href="@picture@" x="80" y="10" )html"
       u8R"html(width="100"/><image href="@picture@" x="10" y="80" height="30"/>)html"
       u8R"html(<image href="@picture@" x="100" y="80" width="60" height="60"/>)html"
       u8R"html(<image href="@picture@" x="180" y="80" width="90" height="20"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<image href="@picture@" x="5" y="5" width="80" height="50" )html"
       u8R"html(preserveAspectRatio="none"/><image href="@picture@" x="97" y="5" width="80" )html"
       u8R"html(height="50" preserveAspectRatio="xMinYMin"/><image href="@picture@" x="189" y="5" )html"
       u8R"html(width="80" height="50" preserveAspectRatio="xMidYMin"/>)html"
       u8R"html(<image href="@picture@" x="5" y="63" width="80" height="50" )html"
       u8R"html(preserveAspectRatio="xMaxYMin"/><image href="@picture@" x="97" y="63" width="80" )html"
       u8R"html(height="50" preserveAspectRatio="xMinYMid"/><image href="@picture@" x="189" y="63" )html"
       u8R"html(width="80" height="50" preserveAspectRatio="xMidYMid slice"/>)html"
       u8R"html(<image href="@picture@" x="5" y="121" width="80" height="50" )html"
       u8R"html(preserveAspectRatio="xMaxYMax slice"/><image href="@picture@" x="97" y="121" )html"
       u8R"html(width="80" height="50" preserveAspectRatio="xMinYMin slice"/>)html"
       u8R"html(<image href="@picture@" x="189" y="121" width="80" height="50" )html"
       u8R"html(preserveAspectRatio="xMidYMax"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<image href="@picture@" x="5" y="5" width="40" height="50" )html"
       u8R"html(preserveAspectRatio="none"/><image href="@picture@" x="97" y="5" width="40" )html"
       u8R"html(height="50" preserveAspectRatio="xMinYMin"/><image href="@picture@" x="189" y="5" )html"
       u8R"html(width="40" height="50" preserveAspectRatio="xMidYMin"/>)html"
       u8R"html(<image href="@picture@" x="5" y="63" width="40" height="50" )html"
       u8R"html(preserveAspectRatio="xMaxYMin"/><image href="@picture@" x="97" y="63" width="40" )html"
       u8R"html(height="50" preserveAspectRatio="xMinYMid"/><image href="@picture@" x="189" y="63" )html"
       u8R"html(width="40" height="50" preserveAspectRatio="xMidYMid slice"/>)html"
       u8R"html(<image href="@picture@" x="5" y="121" width="40" height="50" )html"
       u8R"html(preserveAspectRatio="xMaxYMax slice"/><image href="@picture@" x="97" y="121" )html"
       u8R"html(width="40" height="50" preserveAspectRatio="xMinYMin slice"/>)html"
       u8R"html(<image href="@picture@" x="189" y="121" width="40" height="50" )html"
       u8R"html(preserveAspectRatio="xMidYMax"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<image href="@dots@" x="10" y="10" width="70" height="70"/>)html"
       u8R"html(<image href="@dots@" x="100" y="10" width="70" height="70" )html"
       u8R"html(style="image-rendering:pixelated"/><image href="@dots@" x="190" y="10" width="70" )html"
       u8R"html(height="70" style="image-rendering:crisp-edges"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<image href="@picture@" x="10" y="10" width="80" height="40" transform="rotate(12 50 )html"
       u8R"html(30)"/><image href="@picture@" x="110" y="10" width="80" height="40" )html"
       u8R"html(transform="skewX(20)"/><image href="@picture@" x="10" y="100" width="80" height="40" )html"
       u8R"html(style="transform-box:fill-box;transform-origin:center;rotate:45deg"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<image href="@picture@" x="10" y="10" width="80" height="40" opacity=".5"/>)html"
       u8R"html(<image href="@picture@" x="10" y="70" width="80" height="40" )html"
       u8R"html(style="clip-path:circle(18px)"/><image href="@picture@" x="110" y="70" width="80" )html"
       u8R"html(height="40" style="filter:blur(3px)"/><image href="@picture@" x="10" y="125" )html"
       u8R"html(width="80" height="40" style="outline:3px solid #a40;outline-offset:2px"/>)html"
       u8R"html(<image href="@picture@" x="110" y="125" width="80" height="40" )html"
       u8R"html(style="mix-blend-mode:multiply"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee"><defs>)html"
       u8R"html(<mask id="m"><image href="@picture@" width="280" height="180" )html"
       u8R"html(preserveAspectRatio="none"/></mask><pattern id="p" width="30" height="15" )html"
       u8R"html(patternUnits="userSpaceOnUse"><image href="@picture@" width="30" height="15"/>)html"
       u8R"html(</pattern><clipPath id="c"><rect x="120" y="20" width="40" height="60"/></clipPath>)html"
       u8R"html(</defs><rect width="100" height="80" fill="#238" mask="url(#m)"/>)html"
       u8R"html(<rect x="10" y="90" width="120" height="70" fill="url(#p)"/><g clip-path="url(#c)">)html"
       u8R"html(<image href="@picture@" x="110" y="10" width="100" height="80"/></g></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<image href="@picture@" x="10" y="10" width="80" height="40" visibility="hidden"/>)html"
       u8R"html(<image href="@picture@" x="110" y="10" width="0" height="40"/>)html"
       u8R"html(<image href="@picture@" x="10" y="70" width="80" height="0"/>)html"
       u8R"html(<image href="data:image/png;base64,AAAA" x="110" y="70" width="80" height="40"/>)html"
       u8R"html(<image href="data:image/png;base64,AAAA" x="200" y="70" width="80"/>)html"
       u8R"html(<image href="" x="10" y="120" width="80" height="40"/>)html"
       u8R"html(<rect x="200" y="10" width="20" height="20" fill="green"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<use href="#i" x="20" y="10"/><g transform="translate(120 20) scale(1.5)">)html"
       u8R"html(<image href="@picture@" id="i" width="40" height="40" )html"
       u8R"html(preserveAspectRatio="xMinYMax"/></g></svg>)html"});
    // What an SVG image shows is fitted as in an `<svg>` in its place, whatever its root's
    // `preserveAspectRatio`, by its view box, or the view its URL names. A small one isn't distorted. (The
    // render tree ignores the attribute; KNOWN-ISSUES.md.)
    CheckScenesPaintLike(
      "svg-image-elements-fitted",
      {{u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="5" y="5" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="none"/><image href="@svg and above viewBox='0 0 )html"
        u8R"html(100 50'@" x="97" y="5" width="80" height="50" preserveAspectRatio="xMinYMin"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="189" y="5" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="xMidYMin"/><image href="@svg and above viewBox='0 )html"
        u8R"html(0 100 50'@" x="5" y="63" width="80" height="50" preserveAspectRatio="xMaxYMin"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="97" y="63" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="xMinYMid"/><image href="@svg and above viewBox='0 )html"
        u8R"html(0 100 50'@" x="189" y="63" width="80" height="50" preserveAspectRatio="xMidYMid )html"
        u8R"html(slice"/><image href="@svg and above viewBox='0 0 100 50'@" x="5" y="121" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="xMaxYMax slice"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="97" y="121" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="xMinYMin slice"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="189" y="121" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="xMidYMax"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="5" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="none">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMinYMin">@shapes and above@</svg>)html"
        u8R"html(<svg x="189" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMin">@shapes and above@</svg>)html"
        u8R"html(<svg x="5" y="63" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMaxYMin">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="63" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMinYMid">@shapes and above@</svg>)html"
        u8R"html(<svg x="189" y="63" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes and above@</svg>)html"
        u8R"html(<svg x="5" y="121" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMaxYMax slice">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="121" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMinYMin slice">@shapes and above@</svg>)html"
        u8R"html(<svg x="189" y="121" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMax">@shapes and above@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="5" y="5" width="40" )html"
        u8R"html(height="50" preserveAspectRatio="none"/><image href="@svg and above viewBox='0 0 )html"
        u8R"html(100 50'@" x="97" y="5" width="40" height="50" preserveAspectRatio="xMinYMin"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="189" y="5" width="40" )html"
        u8R"html(height="50" preserveAspectRatio="xMidYMin"/><image href="@svg and above viewBox='0 )html"
        u8R"html(0 100 50'@" x="5" y="63" width="40" height="50" preserveAspectRatio="xMaxYMin"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="97" y="63" width="40" )html"
        u8R"html(height="50" preserveAspectRatio="xMinYMid"/><image href="@svg and above viewBox='0 )html"
        u8R"html(0 100 50'@" x="189" y="63" width="40" height="50" preserveAspectRatio="xMidYMid )html"
        u8R"html(slice"/><image href="@svg and above viewBox='0 0 100 50'@" x="5" y="121" width="40" )html"
        u8R"html(height="50" preserveAspectRatio="xMaxYMax slice"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="97" y="121" width="40" )html"
        u8R"html(height="50" preserveAspectRatio="xMinYMin slice"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="189" y="121" width="40" )html"
        u8R"html(height="50" preserveAspectRatio="xMidYMax"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="5" y="5" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="none">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="5" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMinYMin">@shapes and above@</svg>)html"
        u8R"html(<svg x="189" y="5" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMin">@shapes and above@</svg>)html"
        u8R"html(<svg x="5" y="63" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMaxYMin">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="63" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMinYMid">@shapes and above@</svg>)html"
        u8R"html(<svg x="189" y="63" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes and above@</svg>)html"
        u8R"html(<svg x="5" y="121" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMaxYMax slice">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="121" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMinYMin slice">@shapes and above@</svg>)html"
        u8R"html(<svg x="189" y="121" width="40" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMax">@shapes and above@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="5" y="5" width="80" )html"
        u8R"html(height="50"/><image href="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@" )html"
        u8R"html(x="97" y="5" width="80" height="50"/><image href="@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='xMaxYMax'@" x="189" y="5" width="80" height="50"/>)html"
        u8R"html(<image href="@svg width='100' height='50'@" x="5" y="63" width="80" height="50"/>)html"
        u8R"html(<image href="@svg width='60' height='60' viewBox='0 0 100 50'@" x="97" y="63" )html"
        u8R"html(width="80" height="50"/><image href="@svg@" x="189" y="63" width="80" height="50"/>)html"
        u8R"html(<image href="@svg width='60'@" x="5" y="121" width="80" height="50"/>)html"
        u8R"html(<image href="@svg width='60' viewBox='0 0 100 50'@" x="97" y="121" width="80" )html"
        u8R"html(height="50"/><image href="@svg viewBox='0 0 100 50'@#v" x="189" y="121" width="80" )html"
        u8R"html(height="50"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="5" y="5" width="80" height="50" viewBox="0 0 100 50">@shapes and )html"
        u8R"html(above@</svg><svg x="97" y="5" width="80" height="50" viewBox="0 0 100 )html"
        u8R"html(50">@shapes@</svg><svg x="189" y="5" width="80" height="50" viewBox="0 0 100 )html"
        u8R"html(50">@shapes@</svg><svg x="5" y="63" width="80" height="50" viewBox="0 0 100 )html"
        u8R"html(50">@shapes@</svg><svg x="97" y="63" width="80" height="50" viewBox="0 0 100 )html"
        u8R"html(50">@shapes@</svg><svg x="189" y="63" width="80" height="50">@shapes@</svg>)html"
        u8R"html(<svg x="5" y="121" width="80" height="50">@shapes@</svg>)html"
        u8R"html(<svg x="97" y="121" width="80" height="50" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="189" y="121" width="80" height="50" viewBox="30 5 40 40">@shapes@</svg>)html"
        u8R"html(</svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="5" y="5" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="none"/><image href="@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@" x="97" y="5" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="none"/><image href="@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='xMaxYMax'@" x="189" y="5" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="none"/><image href="@svg width='100' height='50'@" x="5" )html"
        u8R"html(y="63" width="80" height="50" preserveAspectRatio="none"/>)html"
        u8R"html(<image href="@svg width='60' height='60' viewBox='0 0 100 50'@" x="97" y="63" )html"
        u8R"html(width="80" height="50" preserveAspectRatio="none"/>)html"
        u8R"html(<image href="@svg@" x="189" y="63" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="none"/><image href="@svg width='60'@" x="5" y="121" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="none"/><image href="@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@" x="97" y="121" width="80" height="50" preserveAspectRatio="none"/>)html"
        u8R"html(<image href="@svg viewBox='0 0 100 50'@#v" x="189" y="121" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="none"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="5" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="none">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="none">@shapes@</svg><svg x="189" y="5" width="80" height="50" )html"
        u8R"html(viewBox="0 0 100 50" preserveAspectRatio="none">@shapes@</svg>)html"
        u8R"html(<svg x="5" y="63" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="none">@shapes@</svg><svg x="97" y="63" width="80" height="50" )html"
        u8R"html(viewBox="0 0 100 50" preserveAspectRatio="none">@shapes@</svg>)html"
        u8R"html(<svg x="189" y="63" width="80" height="50" preserveAspectRatio="none">@shapes@</svg>)html"
        u8R"html(<svg x="5" y="121" width="80" height="50" preserveAspectRatio="none">@shapes@</svg>)html"
        u8R"html(<svg x="97" y="121" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="none">@shapes@</svg><svg x="189" y="121" width="80" )html"
        u8R"html(height="50" viewBox="30 5 40 40" preserveAspectRatio="none">@shapes@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="5" y="5" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="xMidYMid slice"/>)html"
        u8R"html(<image href="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@" x="97" y="5" )html"
        u8R"html(width="80" height="50" preserveAspectRatio="xMidYMid slice"/>)html"
        u8R"html(<image href="@svg viewBox='0 0 100 50' preserveAspectRatio='xMaxYMax'@" x="189" )html"
        u8R"html(y="5" width="80" height="50" preserveAspectRatio="xMidYMid slice"/>)html"
        u8R"html(<image href="@svg width='100' height='50'@" x="5" y="63" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice"/><image href="@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@" x="97" y="63" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice"/><image href="@svg@" x="189" y="63" width="80" )html"
        u8R"html(height="50" preserveAspectRatio="xMidYMid slice"/>)html"
        u8R"html(<image href="@svg width='60'@" x="5" y="121" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice"/><image href="@svg width='60' viewBox='0 0 100 )html"
        u8R"html(50'@" x="97" y="121" width="80" height="50" preserveAspectRatio="xMidYMid slice"/>)html"
        u8R"html(<image href="@svg viewBox='0 0 100 50'@#v" x="189" y="121" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="5" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes and above@</svg>)html"
        u8R"html(<svg x="97" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes@</svg>)html"
        u8R"html(<svg x="189" y="5" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes@</svg>)html"
        u8R"html(<svg x="5" y="63" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes@</svg>)html"
        u8R"html(<svg x="97" y="63" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes@</svg>)html"
        u8R"html(<svg x="189" y="63" width="80" height="50" preserveAspectRatio="xMidYMid )html"
        u8R"html(slice">@shapes@</svg><svg x="5" y="121" width="80" height="50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes@</svg>)html"
        u8R"html(<svg x="97" y="121" width="80" height="50" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes@</svg>)html"
        u8R"html(<svg x="189" y="121" width="80" height="50" viewBox="30 5 40 40" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;)html"
        u8R"html(background:#eee" viewBox="0 0 10 6"><image href="@svg and above viewBox='0 0 100 )html"
        u8R"html(50'@" x="4.25" y="0.5" width="2.5" height="1.25"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="1" y="3" width="1" )html"
        u8R"html(height="0.5"/><image href="@svg and above viewBox='0 0 100 50'@" x="7" y="0.5" )html"
        u8R"html(width="2" height="2" preserveAspectRatio="xMidYMid slice"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;)html"
        u8R"html(background:#eee" viewBox="0 0 10 6"><svg x="4.25" y="0.5" width="2.5" height="1.25" )html"
        u8R"html(viewBox="0 0 100 50">@shapes and above@</svg><svg x="1" y="3" width="1" )html"
        u8R"html(height="0.5" viewBox="0 0 100 50">@shapes and above@</svg>)html"
        u8R"html(<svg x="7" y="0.5" width="2" height="2" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice">@shapes and above@</svg></svg>)html"}});
    // What a visible overflow shows, `object-fit`, and effects on SVG images, or with them.
    CheckScenesPaintLike(
      "svg-image-elements-clipped",
      {{u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@picture@" x="40" y="20" width="60" height="60" )html"
        u8R"html(preserveAspectRatio="xMidYMid slice" style="overflow:visible"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="160" y="20" width="60" )html"
        u8R"html(height="60" preserveAspectRatio="xMidYMid slice" style="overflow:visible"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@picture@" x="10" y="20" width="120" height="60"/>)html"
        u8R"html(<svg x="130" y="20" width="120" height="60" viewBox="0 0 100 50">@shapes and )html"
        u8R"html(above@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@picture@" x="10" y="10" width="60" height="60" )html"
        u8R"html(style="object-fit:fill"/><image href="@picture@" x="80" y="10" width="60" )html"
        u8R"html(height="60" style="object-fit:contain"/><image href="@picture@" x="150" y="10" )html"
        u8R"html(width="60" height="60" style="object-fit:cover"/>)html"
        u8R"html(<image href="@picture@" x="220" y="10" width="60" height="60" )html"
        u8R"html(style="object-fit:none"/><image href="@picture@" x="10" y="90" width="60" )html"
        u8R"html(height="60" style="object-fit:scale-down"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="10" y="10" width="60" height="60"><image href="@picture@" x="0" y="15" )html"
        u8R"html(width="60" height="30" preserveAspectRatio="none"/></svg>)html"
        u8R"html(<svg x="80" y="10" width="60" height="60"><image href="@picture@" x="0" y="15" )html"
        u8R"html(width="60" height="30" preserveAspectRatio="none"/></svg>)html"
        u8R"html(<svg x="150" y="10" width="60" height="60"><image href="@picture@" x="-30" y="0" )html"
        u8R"html(width="120" height="60" preserveAspectRatio="none"/></svg>)html"
        u8R"html(<svg x="220" y="10" width="60" height="60"><image href="@picture@" x="10" y="20" )html"
        u8R"html(width="40" height="20" preserveAspectRatio="none"/></svg>)html"
        u8R"html(<svg x="10" y="90" width="60" height="60"><image href="@picture@" x="10" y="20" )html"
        u8R"html(width="40" height="20" preserveAspectRatio="none"/></svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="10" y="10" width="80" )html"
        u8R"html(height="40" opacity=".5"/><image href="@svg and above viewBox='0 0 100 50'@" )html"
        u8R"html(x="110" y="10" width="80" height="40" transform="translate(10 5) scale(.8 1.2)"/>)html"
        u8R"html(<image href="@svg and above viewBox='0 0 100 50'@" x="10" y="70" width="80" )html"
        u8R"html(height="40" style="clip-path:circle(18px)"/><image href="@svg and above viewBox='0 )html"
        u8R"html(0 100 50'@" x="110" y="70" width="80" height="40" style="filter:blur(3px)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<g style="opacity:.5"><svg x="10" y="10" width="80" height="40" viewBox="0 0 100 )html"
        u8R"html(50">@shapes@</svg></g><g transform="translate(10 5) scale(.8 1.2)">)html"
        u8R"html(<svg x="110" y="10" width="80" height="40" viewBox="0 0 100 50">@shapes@</svg></g>)html"
        u8R"html(<clipPath id="c"><circle cx="50" cy="90" r="18"/></clipPath><g clip-path="url(#c)">)html"
        u8R"html(<svg x="10" y="70" width="80" height="40" viewBox="0 0 100 50">@shapes@</svg></g>)html"
        u8R"html(<g style="filter:blur(3px)"><svg x="110" y="70" width="80" height="40" viewBox="0 0 )html"
        u8R"html(100 50">@shapes@</svg></g></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee"><defs>)html"
        u8R"html(<mask id="m"><image href="@svg and above viewBox='0 0 100 50'@" x="0" y="0" )html"
        u8R"html(width="120" height="60"/></mask><pattern id="p" width="30" height="15" )html"
        u8R"html(patternUnits="userSpaceOnUse"><image href="@svg and above viewBox='0 0 100 50'@" )html"
        u8R"html(x="0" y="0" width="30" height="15"/></pattern></defs>)html"
        u8R"html(<rect width="100" height="80" fill="#238" mask="url(#m)"/>)html"
        u8R"html(<rect x="10" y="90" width="120" height="70" fill="url(#p)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"><defs>)html"
        u8R"html(<mask id="m"><svg x="0" y="0" width="120" height="60" viewBox="0 0 100 )html"
        u8R"html(50">@shapes@</svg></mask><pattern id="p" width="30" height="15" )html"
        u8R"html(patternUnits="userSpaceOnUse"><svg x="0" y="0" width="30" height="15" viewBox="0 0 )html"
        u8R"html(100 50">@shapes@</svg></pattern></defs><rect width="100" height="80" fill="#238" )html"
        u8R"html(mask="url(#m)"/><rect x="10" y="90" width="120" height="70" fill="url(#p)"/></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<image href="@picture@" x="10" y="10" width="80" height="40" )html"
        u8R"html(style="mask-image:linear-gradient(90deg,#000,transparent)"/></svg>)html",
        u8R"html(<div style="width:280px;height:180px;background:#eee;position:relative">)html"
        u8R"html(<img src="@picture@" style="position:absolute;left:10px;top:10px;width:80px;)html"
        u8R"html(height:40px;mask-image:linear-gradient(90deg,#000,transparent)"></div>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG images in filters", "[FragmentPainting][filter-effects-1:feImageElement]")
  {
    // An `<feImage>` fits one in its subregion as an `<image>` would be there, and draws it as large as it
    // shows. (The render tree draws nothing; KNOWN-ISSUES.md.)
    CheckScenesPaintLike(
      "svg-filter-svg-images",
      {{u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg and above viewBox='0 0 100 50'@"/></filter>)html"
        u8R"html(<rect x="20" y="20" width="160" height="120" fill="gold" filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="20" width="160" height="120" viewBox="0 0 100 50">@shapes and )html"
        u8R"html(above@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg and above viewBox='0 0 100 50'@" preserveAspectRatio="none"/>)html"
        u8R"html(</filter><rect x="20" y="20" width="160" height="120" fill="gold" )html"
        u8R"html(filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="20" width="160" height="120" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="none">@shapes@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg and above viewBox='0 0 100 50'@" preserveAspectRatio="xMinYMax )html"
        u8R"html(slice"/></filter><rect x="20" y="20" width="160" height="120" fill="gold" )html"
        u8R"html(filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="20" width="160" height="120" viewBox="0 0 100 50" )html"
        u8R"html(preserveAspectRatio="xMinYMax slice">@shapes@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg width='100' height='50'@"/></filter>)html"
        u8R"html(<rect x="20" y="20" width="160" height="120" fill="gold" filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="20" width="160" height="120" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(</svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg@"/></filter><rect x="20" y="20" width="160" height="120" )html"
        u8R"html(fill="gold" filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="20" width="160" height="120">@shapes@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg viewBox='0 0 100 50'@#v"/></filter>)html"
        u8R"html(<rect x="20" y="20" width="160" height="120" fill="gold" filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="20" width="160" height="120" viewBox="30 5 40 40">@shapes@</svg>)html"
        u8R"html(</svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg and above viewBox='0 0 100 50'@" x="40" y="30" width="60" )html"
        u8R"html(height="50"/></filter><rect x="20" y="20" width="160" height="120" fill="gold" )html"
        u8R"html(filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="40" y="30" width="60" height="50" viewBox="0 0 100 50">@shapes and )html"
        u8R"html(above@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" primitiveUnits="objectBoundingBox" )html"
        u8R"html(color-interpolation-filters="sRGB"><feImage href="@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@" x="0.25" y="0" width="0.25" height="0.5"/><feTile/>)html"
        u8R"html(</filter><rect x="20" y="20" width="160" height="120" fill="gold" )html"
        u8R"html(filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="20" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="20" y="80" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="60" y="20" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="60" y="80" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="100" y="20" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="100" y="80" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="140" y="20" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg>)html"
        u8R"html(<svg x="140" y="80" width="40" height="60" viewBox="0 0 100 50">@shapes@</svg></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;)html"
        u8R"html(background:#eee" viewBox="0 0 70 45"><filter id="f" x="0" y="0" width="1" )html"
        u8R"html(height="1" color-interpolation-filters="sRGB"><feImage href="@svg and above )html"
        u8R"html(viewBox='0 0 100 50'@"/></filter><rect x="5" y="5" width="40" height="30" )html"
        u8R"html(fill="gold" filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;)html"
        u8R"html(background:#eee" viewBox="0 0 70 45"><svg x="5" y="5" width="40" height="30" )html"
        u8R"html(viewBox="0 0 100 50">@shapes and above@</svg></svg>)html"},
       {u8R"html(<svg width="0" height="0" style="position:absolute">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB">)html"
        u8R"html(<feImage href="@svg and above viewBox='0 0 100 50'@"/></filter></svg>)html"
        u8R"html(<div style="width:200px;height:120px;background:gold;filter:url(#f)"></div>)html",
        u8R"html(<svg style="display:block" width="200" height="120">)html"
        u8R"html(<svg x="0" y="0" width="200" height="120" viewBox="0 0 100 50">@shapes and )html"
        u8R"html(above@</svg></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: the sizes of SVG images",
            "[FragmentPainting][css-images-3:default-sizing][css-images-3:the-object-fit]")
  {
    // With a natural ratio, width, height, both or none; one that's 0 wide isn't drawn.
    CheckScenesPaintLike(
      "svg-image-backgrounds",
      {{u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:auto}.b1{background-image:url("@sv)html"
        u8R"html(g viewBox='0 0 100 50' preserveAspectRatio='none'@");)html"
        u8R"html(background-size:auto}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:auto}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:auto}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:auto}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:auto}.b6{background-image:url("@svg width='60' viewBox='0 0 100 )html"
        u8R"html(50'@");background-size:auto}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:auto}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:auto}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html",
        u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:80px )html"
        u8R"html(40px}.b1{background-image:url("@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@");background-size:80px )html"
        u8R"html(40px}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:100px 50px}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:60px 60px}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:80px 50px}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:60px 50px}.b6{background-image:url("@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@");background-size:60px 30px}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:80px 30px}.b8{background-image:none;background-size:auto}</style>)html"
        u8R"html(<div class="b0"></div><div class="b1"></div><div class="b2"></div><div class="b3">)html"
        u8R"html(</div><div class="b4"></div><div class="b5"></div><div class="b6"></div>)html"
        u8R"html(<div class="b7"></div><div class="b8"></div>)html"},
       {u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:contain}.b1{background-image:url(")html"
        u8R"html(@svg viewBox='0 0 100 50' preserveAspectRatio='none'@");)html"
        u8R"html(background-size:contain}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:contain}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:contain}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:contain}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:contain}.b6{background-image:url("@svg width='60' viewBox='0 0 100 )html"
        u8R"html(50'@");background-size:contain}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:contain}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:contain}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html",
        u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:80px )html"
        u8R"html(40px}.b1{background-image:url("@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@");background-size:80px )html"
        u8R"html(40px}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:80px 40px}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:50px 50px}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:80px 50px}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:80px 50px}.b6{background-image:url("@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@");background-size:80px 40px}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:80px 50px}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:80px 50px}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html"},
       {u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:cover}.b1{background-image:url("@s)html"
        u8R"html(vg viewBox='0 0 100 50' preserveAspectRatio='none'@");)html"
        u8R"html(background-size:cover}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:cover}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:cover}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:cover}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:cover}.b6{background-image:url("@svg width='60' viewBox='0 0 100 )html"
        u8R"html(50'@");background-size:cover}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:cover}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:cover}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html",
        u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:100px )html"
        u8R"html(50px}.b1{background-image:url("@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@");background-size:100px )html"
        u8R"html(50px}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:100px 50px}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:80px 80px}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:80px 50px}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:80px 50px}.b6{background-image:url("@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@");background-size:100px 50px}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:80px 50px}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:80px 50px}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html"},
       {u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:40px )html"
        u8R"html(auto}.b1{background-image:url("@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@");background-size:40px )html"
        u8R"html(auto}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:40px auto}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:40px auto}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:40px auto}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:40px auto}.b6{background-image:url("@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@");background-size:40px auto}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:40px auto}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:40px auto}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html",
        u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:40px )html"
        u8R"html(20px}.b1{background-image:url("@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@");background-size:40px )html"
        u8R"html(20px}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:40px 20px}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:40px 40px}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:40px 50px}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:40px 50px}.b6{background-image:url("@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@");background-size:40px 20px}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:40px 30px}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:40px 30px}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html"},
       {u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:auto )html"
        u8R"html(20px}.b1{background-image:url("@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@");background-size:auto )html"
        u8R"html(20px}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:auto 20px}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:auto 20px}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:auto 20px}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:auto 20px}.b6{background-image:url("@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@");background-size:auto 20px}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:auto 20px}.b8{background-image:url("@svg width='0' height='30'@");)html"
        u8R"html(background-size:auto 20px}</style><div class="b0"></div><div class="b1"></div>)html"
        u8R"html(<div class="b2"></div><div class="b3"></div><div class="b4"></div><div class="b5">)html"
        u8R"html(</div><div class="b6"></div><div class="b7"></div><div class="b8"></div>)html",
        u8R"html(<style>body{margin:4px}div{width:80px;height:50px;float:left;margin:2px 6px 2px 2px;)html"
        u8R"html(background-color:#eee;background-repeat:no-repeat}.b0{background-image:url("@svg )html"
        u8R"html(and above viewBox='0 0 100 50'@");background-size:40px )html"
        u8R"html(20px}.b1{background-image:url("@svg viewBox='0 0 100 50' )html"
        u8R"html(preserveAspectRatio='none'@");background-size:40px )html"
        u8R"html(20px}.b2{background-image:url("@svg width='100' height='50'@");)html"
        u8R"html(background-size:40px 20px}.b3{background-image:url("@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@");background-size:20px 20px}.b4{background-image:url("@svg@");)html"
        u8R"html(background-size:80px 20px}.b5{background-image:url("@svg width='60'@");)html"
        u8R"html(background-size:60px 20px}.b6{background-image:url("@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@");background-size:40px 20px}.b7{background-image:url("@svg height='30'@");)html"
        u8R"html(background-size:80px 20px}.b8{background-image:none;background-size:auto}</style>)html"
        u8R"html(<div class="b0"></div><div class="b1"></div><div class="b2"></div><div class="b3">)html"
        u8R"html(</div><div class="b4"></div><div class="b5"></div><div class="b6"></div>)html"
        u8R"html(<div class="b7"></div><div class="b8"></div>)html"}});
    CheckScenesPaintLike(
      "svg-image-object-fit",
      {{u8R"html(<style>body{margin:4px}img,div{width:80px;height:50px;float:left;)html"
        u8R"html(margin:2px 6px 2px 2px;background-color:#eee}img{object-fit:contain}div{position:rel)html"
        u8R"html(ative;overflow:hidden}div img{position:absolute;object-fit:fill;margin:0;)html"
        u8R"html(float:none}</style><img src="@svg and above viewBox='0 0 100 50'@">)html"
        u8R"html(<img src="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@">)html"
        u8R"html(<img src="@svg width='100' height='50'@"><img src="@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@"><img src="@svg@"><img src="@svg width='60'@">)html"
        u8R"html(<img src="@svg width='60' viewBox='0 0 100 50'@"><img src="@svg height='30'@">)html",
        u8R"html(<style>body{margin:4px}img,div{width:80px;height:50px;float:left;)html"
        u8R"html(margin:2px 6px 2px 2px;background-color:#eee}img{object-fit:contain}div{position:rel)html"
        u8R"html(ative;overflow:hidden}div img{position:absolute;object-fit:fill;margin:0;)html"
        u8R"html(float:none}</style><div><img src="@svg and above viewBox='0 0 100 50'@" )html"
        u8R"html(style="left:0px;top:5px;width:80px;height:40px"></div><div>)html"
        u8R"html(<img src="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@" style="left:0px;)html"
        u8R"html(top:5px;width:80px;height:40px"></div><div><img src="@svg width='100' height='50'@" )html"
        u8R"html(style="left:0px;top:5px;width:80px;height:40px"></div><div>)html"
        u8R"html(<img src="@svg width='60' height='60' viewBox='0 0 100 50'@" style="left:15px;)html"
        u8R"html(top:0px;width:50px;height:50px"></div><div><img src="@svg@" style="left:0px;top:0px;)html"
        u8R"html(width:80px;height:50px"></div><div><img src="@svg width='60'@" style="left:0px;)html"
        u8R"html(top:0px;width:80px;height:50px"></div><div><img src="@svg width='60' viewBox='0 0 )html"
        u8R"html(100 50'@" style="left:0px;top:5px;width:80px;height:40px"></div><div>)html"
        u8R"html(<img src="@svg height='30'@" style="left:0px;top:0px;width:80px;height:50px"></div>)html"},
       {u8R"html(<style>body{margin:4px}img,div{width:80px;height:50px;float:left;)html"
        u8R"html(margin:2px 6px 2px 2px;background-color:#eee}img{object-fit:cover}div{position:relat)html"
        u8R"html(ive;overflow:hidden}div img{position:absolute;object-fit:fill;margin:0;)html"
        u8R"html(float:none}</style><img src="@svg and above viewBox='0 0 100 50'@">)html"
        u8R"html(<img src="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@">)html"
        u8R"html(<img src="@svg width='100' height='50'@"><img src="@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@"><img src="@svg@"><img src="@svg width='60'@">)html"
        u8R"html(<img src="@svg width='60' viewBox='0 0 100 50'@"><img src="@svg height='30'@">)html",
        u8R"html(<style>body{margin:4px}img,div{width:80px;height:50px;float:left;)html"
        u8R"html(margin:2px 6px 2px 2px;background-color:#eee}img{object-fit:cover}div{position:relat)html"
        u8R"html(ive;overflow:hidden}div img{position:absolute;object-fit:fill;margin:0;)html"
        u8R"html(float:none}</style><div><img src="@svg and above viewBox='0 0 100 50'@" )html"
        u8R"html(style="left:-10px;top:0px;width:100px;height:50px"></div><div>)html"
        u8R"html(<img src="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@" style="left:-10px;)html"
        u8R"html(top:0px;width:100px;height:50px"></div><div><img src="@svg width='100' )html"
        u8R"html(height='50'@" style="left:-10px;top:0px;width:100px;height:50px"></div><div>)html"
        u8R"html(<img src="@svg width='60' height='60' viewBox='0 0 100 50'@" style="left:0px;)html"
        u8R"html(top:-15px;width:80px;height:80px"></div><div><img src="@svg@" style="left:0px;)html"
        u8R"html(top:0px;width:80px;height:50px"></div><div><img src="@svg width='60'@" )html"
        u8R"html(style="left:0px;top:0px;width:80px;height:50px"></div><div>)html"
        u8R"html(<img src="@svg width='60' viewBox='0 0 100 50'@" style="left:-10px;top:0px;)html"
        u8R"html(width:100px;height:50px"></div><div><img src="@svg height='30'@" style="left:0px;)html"
        u8R"html(top:0px;width:80px;height:50px"></div>)html"},
       {u8R"html(<style>body{margin:4px}img,div{width:80px;height:50px;float:left;)html"
        u8R"html(margin:2px 6px 2px 2px;background-color:#eee}img{object-fit:none}div{position:relati)html"
        u8R"html(ve;overflow:hidden}div img{position:absolute;object-fit:fill;margin:0;)html"
        u8R"html(float:none}</style><img src="@svg and above viewBox='0 0 100 50'@">)html"
        u8R"html(<img src="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@">)html"
        u8R"html(<img src="@svg width='100' height='50'@"><img src="@svg width='60' height='60' )html"
        u8R"html(viewBox='0 0 100 50'@"><img src="@svg@"><img src="@svg width='60'@">)html"
        u8R"html(<img src="@svg width='60' viewBox='0 0 100 50'@"><img src="@svg height='30'@">)html",
        u8R"html(<style>body{margin:4px}img,div{width:80px;height:50px;float:left;)html"
        u8R"html(margin:2px 6px 2px 2px;background-color:#eee}img{object-fit:none}div{position:relati)html"
        u8R"html(ve;overflow:hidden}div img{position:absolute;object-fit:fill;margin:0;)html"
        u8R"html(float:none}</style><div><img src="@svg and above viewBox='0 0 100 50'@" )html"
        u8R"html(style="left:0px;top:5px;width:80px;height:40px"></div><div>)html"
        u8R"html(<img src="@svg viewBox='0 0 100 50' preserveAspectRatio='none'@" style="left:0px;)html"
        u8R"html(top:5px;width:80px;height:40px"></div><div><img src="@svg width='100' height='50'@" )html"
        u8R"html(style="left:-10px;top:0px;width:100px;height:50px"></div><div>)html"
        u8R"html(<img src="@svg width='60' height='60' viewBox='0 0 100 50'@" style="left:10px;)html"
        u8R"html(top:-5px;width:60px;height:60px"></div><div><img src="@svg@" style="left:0px;)html"
        u8R"html(top:0px;width:80px;height:50px"></div><div><img src="@svg width='60'@" )html"
        u8R"html(style="left:10px;top:0px;width:60px;height:50px"></div><div>)html"
        u8R"html(<img src="@svg width='60' viewBox='0 0 100 50'@" style="left:10px;top:10px;)html"
        u8R"html(width:60px;height:30px"></div><div><img src="@svg height='30'@" style="left:0px;)html"
        u8R"html(top:10px;width:80px;height:30px"></div>)html"}});
  }

  TEST_CASE("FragmentPainting: what scrolls in foreign objects",
            "[FragmentPainting][svg:ForeignObjectElement]")
  {
    // A scrolled box, with one it contains and one it doesn't, and one that sticks to it.
    auto scene = utf8_string(
      u8R"html(<!DOCTYPE html><style>body{margin:8px}svg{display:block;background:#eee}.s{overflow:hidden;)html"
      u8R"html(width:80px;height:50px}.t{height:120px;background:linear-gradient(#fd6,#238)}.a{position:)html"
      u8R"html(absolute;width:20px;height:20px}.k{position:sticky;top:5px;height:20px;background:#c35}</style>)html"
      u8R"html(<svg width=280 height=180><foreignObject x=10 y=10 width=110 height=70><div id=a class=s )html"
      u8R"html(style="position:relative"><div class=t></div><div class=a style="left:20px;top:40px;)html"
      u8R"html(background:#c35"></div></div><div class=a style="left:70px;top:30px;background:#3a6"></div>)html"
      u8R"html(</foreignObject><foreignObject x=130 y=10 width=110 height=70><div id=b class=s><div )html"
      u8R"html(style="height:20px"></div><div class=k></div><div class=t></div></div></foreignObject></svg>)html");
    CheckFragmentPaintingMatchesRenderTree("svg-foreign-scrolled", scene,
                                           {{u8"a", {0, 20}}, {u8"b", {0, 40}}});
    {
      // Overlay scrollbars are over everything in it, as they are over boxes. (The render tree leaves them
      // out.)
      web::ScrollbarThemeAdwaita::SetUsesOverlayScrollbars(true);
      auto classic = MakeScopeExit([] { web::ScrollbarThemeAdwaita::SetUsesOverlayScrollbars(false); });
      auto inForeign = scene;
      inForeign.replace(inForeign.find(u8"overflow:hidden"), 15, u8"overflow:scroll");
      auto inBoxes = inForeign;
      auto replace = [&](utf8_stringview from, utf8_stringview to)
      {
        auto at = inBoxes.find(from);
        REQUIRE(at != utf8_string::npos);
        inBoxes.replace(at, from.size(), to);
      };
      replace(u8"height=180>", u8"height=180></svg>");
      replace(u8"<foreignObject x=10 y=10 width=110 height=70>",
              u8"<div style='position:absolute;left:18px;top:18px;width:110px;height:70px'>");
      replace(u8"</foreignObject>", u8"</div>");
      replace(u8"<foreignObject x=130 y=10 width=110 height=70>",
              u8"<div style='position:absolute;left:138px;top:18px;width:110px;height:70px'>");
      replace(u8"</foreignObject></svg>", u8"</div>");
      auto scrolls = List<Pair<utf8_string, PointI>> {{u8"a", {0, 20}}, {u8"b", {0, 40}}};
      CheckSceneIs("svg-foreign-overlay-scrollbars", 0, PaintFragmentsAndRenderTree(inForeign, scrolls).first,
                   PaintFragmentsAndRenderTree(inBoxes, scrolls).second);
    }

    // With the page scrolled, the render tree gets these wrong: a fixed background is the viewport's, and a
    // box sticks to that in one whose overflow is visible.
    auto paintScrolled = [](utf8_stringview content)
    {
      auto html = utf8_string(
        u8R"html(<!DOCTYPE html><style>body{margin:8px;height:400px}svg{display:block;background:#eee}div{)html"
        u8R"html(width:80px;height:20px}.f{background:linear-gradient(red,blue) fixed;height:60px}.k{)html"
        u8R"html(position:sticky;top:5px;background:#c35}.c{background:#cde;height:100px}.o{position:)html"
        u8R"html(absolute;left:18px}</style>)html");
      html += content;
      return PaintFragmentsAndRenderTree(krys::move(html), {{u8"", {0, 60}}});
    };
    CheckSceneIs(
      "svg-foreign-page-scrolled", 0,
      paintScrolled(
        u8R"html(<svg width=280 height=180><foreignObject x=10 y=50 width=80 height=60><div )html"
        u8R"html(class=f></div></foreignObject><foreignObject x=130 y=10 width=80 height=160 )html"
        u8R"html(overflow=visible><div></div><div class=k></div><div class=c></div></foreignObject>)html"
        u8R"html(</svg>)html")
        .first,
      paintScrolled(
        u8R"html(<svg width=280 height=180></svg><div class="f o" style="top:58px"></div><div )html"
        u8R"html(class="c o" style="left:138px;top:58px"></div><div class=o style="left:138px;)html"
        u8R"html(top:65px;background:#c35"></div>)html")
        .second);
  }

  TEST_CASE("FragmentPainting: a selection through foreign objects",
            "[FragmentPainting][svg:ForeignObjectElement][css-pseudo-4:selectordef-selection]")
  {
    // Text in them is selected as it is anywhere else, with the gaps around it. The render tree leaves those
    // out, so it draws what should be there as boxes over the `<svg>`.
    auto paint = [](utf8_stringview content)
    {
      auto html = utf8_string(
        u8R"html(<!DOCTYPE html><style>body{margin:8px;font:16px/20px 'Liberation Sans'}svg{display:block;)html"
        u8R"html(background:#eee}p{margin:5px 0}.o{position:absolute;overflow:hidden;width:100px;height:60px;)html"
        u8R"html(top:18px}</style>)html");
      html += content;
      return PaintFragmentsAndRenderTree(krys::move(html), {}, [](web::Document &document)
                                         { SelectForFragmentPainting(document, u8"a", 2, u8"b", 4); });
    };
    constexpr auto Text = utf8_stringview(
      u8R"html(<div id=a>one two</div><div style="float:left;width:30px;height:10px;background:#3a6">)html"
      u8R"html(</div><p>three</p><div id=b>four five</div>)html");
    auto inForeign = utf8_string(u8"<svg width=280 height=180><foreignObject x=10 y=10 width=100 height=60>");
    inForeign += Text;
    inForeign += u8"</foreignObject></svg>";
    auto inBox = utf8_string(u8"<svg width=280 height=180></svg><div class=o style='left:18px'>");
    inBox += Text;
    inBox += u8"</div>";
    CheckSceneIs("svg-foreign-selection", 0, paint(inForeign).first, paint(inBox).second);
    // Its overflow makes no difference.
    auto visible = inForeign;
    visible.insert(visible.find(u8" x=10"), u8" style='overflow:visible'");
    inBox.insert(inBox.find(u8"left:18px"), u8"overflow:visible;position:absolute;");
    CheckSceneIs("svg-foreign-selection", 1, paint(visible).first, paint(inBox).second);

    // One that goes on past the `<svg>` doesn't highlight that. (Its text would be at a fraction of a pixel
    // in the box.)
    constexpr auto Before = utf8_stringview(u8"<div><span id=a>one two</span> <svg width=150 height=60 "
                                            u8"style='display:inline'><rect width=20 height=20 />");
    auto through = utf8_string(Before);
    through += u8"<foreignObject x=30 y=5 width=60 height=50 color=transparent>in it</foreignObject></svg> "
               u8"after</div>"
               u8"<p id=b>four five</p>";
    auto over = utf8_string(Before);
    over += u8"</svg><span class=o style='left:auto;top:auto;margin:5px 0 0 "
            u8"-120px;width:60px;height:50px;color:transparent'>"
            u8"in it</span> after</div><p id=b>four five</p>";
    CheckSceneIs("svg-foreign-selection", 2, paint(through).first, paint(over).second);
  }

  TEST_CASE("FragmentPainting: foreign objects match the render tree's",
            "[FragmentPainting][svg:ForeignObjectElement]")
  {
    CheckScenesMatchRenderTree(
      "svg-foreign-objects",
      {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="10" y="10" width="100" height="60">)html"
       u8R"html(<p style="margin:0;background:#cde">Some text that wraps in it and goes past its )html"
       u8R"html(end, twice over</p></foreignObject><foreignObject x="20" y="90" width="80" )html"
       u8R"html(height="50" style="background:#fd6;border:5px solid #238;padding:6px;)html"
       u8R"html(margin:20px">ab</foreignObject><foreignObject x="130" y="90" width="80" height="50" )html"
       u8R"html(style="border-radius:20px;background:#3a6;box-sizing:content-box;border:4px solid">)html"
       u8R"html(</foreignObject><foreignObject x="130" y="10" width="40" height="20" )html"
       u8R"html(style="overflow:visible"><div style="background:#c35;height:30px;)html"
       u8R"html(width:60px">ab cd</div></foreignObject></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="5" y="5" width="120" height="80">)html"
       u8R"html(<div style="display:flex;gap:4px"><div style="flex:1;background:#cde">a</div>)html"
       u8R"html(<div style="background:#fd6">bb</div></div><div style="float:right;width:30px;)html"
       u8R"html(height:30px;background:#3a6"></div>text beside it<ul style="margin:0;)html"
       u8R"html(padding-left:20px"><li>x</ul></foreignObject><foreignObject x="135" y="5" )html"
       u8R"html(width="120" height="80"><table border=1><tr><td>1<td>22<tr><td>3<td>4</table>)html"
       u8R"html(</foreignObject><foreignObject x="5" y="95" width="120" height="80">)html"
       u8R"html(<button>Press</button> <input value="text" style="width:60px"></foreignObject></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="20" y="20" width="100" height="100" style="background:#fd6">)html"
       u8R"html(<div style="position:absolute;right:0;bottom:0;width:30px;height:30px;)html"
       u8R"html(background:#c35"></div><div style="position:fixed;left:5px;top:5px;width:30px;)html"
       u8R"html(height:30px;background:#3a6"></div><div style="position:relative;left:20px;top:20px;)html"
       u8R"html(width:50px;height:50px;background:#238"></div></foreignObject>)html"
       u8R"html(<rect x="60" y="60" width="150" height="20" fill="teal"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="10" y="10" width="100" height="100">)html"
       u8R"html(<rect width="50" height="50" fill="red"/><svg width="50" height="50" )html"
       u8R"html(style="background:#cde"><circle cx="25" cy="25" r="20" fill="#3a6"/>)html"
       u8R"html(<foreignObject x="10" y="15" width="30" height="20"><i style="font-size:12px">in</i>)html"
       u8R"html(</foreignObject></svg> after</foreignObject></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="10" y="10" width="80" height="40" style="opacity:.5;)html"
       u8R"html(background:#238"><div style="background:#c35;height:30px;width:60px">ab cd</div>)html"
       u8R"html(</foreignObject><foreignObject x="10" y="90" width="80" height="40" )html"
       u8R"html(style="clip-path:circle(18px)"><div style="background:#c35;height:30px;)html"
       u8R"html(width:60px">ab cd</div></foreignObject><foreignObject x="230" y="10" width="40" )html"
       u8R"html(height="40" style="backdrop-filter:invert(1)"><div style="background:#c35;)html"
       u8R"html(height:30px;width:60px">ab cd</div></foreignObject><g opacity=".5">)html"
       u8R"html(<foreignObject x="130" y="130" width="80" height="40">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(<rect x="170" y="140" width="40" height="30" fill="teal"/></g><g>)html"
       u8R"html(<foreignObject x="130" y="70" width="80" height="40" )html"
       u8R"html(style="mix-blend-mode:multiply"><div style="background:#c35;height:30px;)html"
       u8R"html(width:60px">ab cd</div></foreignObject></g></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="10" y="10" width="80" height="40" style="direction:rtl;)html"
       u8R"html(background:#cde">abc</foreignObject><foreignObject x="130" y="10" width="80" )html"
       u8R"html(height="60" style="writing-mode:vertical-rl;background:#cde">abc def</foreignObject>)html"
       u8R"html(<foreignObject x="10" y="90" width="80" height="60" style="writing-mode:vertical-lr;)html"
       u8R"html(background:#cde">abc def</foreignObject></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee"><defs>)html"
       u8R"html(<foreignObject x="0" y="0" width="50" height="50" id="d">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(</defs><symbol id="s"><foreignObject x="0" y="0" width="50" height="50">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(</symbol><use href="#s"/><use href="#d"/><g id="g">)html"
       u8R"html(<foreignObject x="10" y="100" width="60" height="40">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(<rect x="80" y="100" width="20" height="20"/></g><use href="#g" x="120"/>)html"
       u8R"html(<mask id="m"><foreignObject x="0" y="0" width="280" height="180">)html"
       u8R"html(<div style="height:180px;background:#fff"></div></foreignObject></mask>)html"
       u8R"html(<rect x="150" y="10" width="50" height="50" fill="red" mask="url(#m)"/>)html"
       u8R"html(<clipPath id="c"><foreignObject x="0" y="0" width="280" height="180">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(</clipPath><rect x="210" y="10" width="50" height="50" fill="red" )html"
       u8R"html(clip-path="url(#c)"/><pattern id="p" width="1" height="1">)html"
       u8R"html(<foreignObject x="0" y="0" width="50" height="50">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(</pattern><rect x="210" y="70" width="50" height="50" fill="url(#p)"/>)html"
       u8R"html(<marker id="k" markerWidth="60" markerHeight="60" markerUnits="userSpaceOnUse">)html"
       u8R"html(<foreignObject x="0" y="0" width="50" height="50">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(</marker><path d="M200 130h9" marker-start="url(#k)"/></svg>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="10" y="10" width="80" height="40" style="display:contents">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(<foreignObject x="130" y="10" width="80" height="40" style="display:none">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(<foreignObject x="10" y="90" width="80" height="40" style="visibility:hidden;)html"
       u8R"html(background:#cde"><div style="background:#c35;height:30px;width:60px">ab cd</div>)html"
       u8R"html(<div style="visibility:visible;height:10px;width:20px;background:#3a6"></div>)html"
       u8R"html(</foreignObject><g style="display:contents"><foreignObject x="130" y="90" width="80" )html"
       u8R"html(height="40"><div style="background:#c35;height:30px;width:60px">ab cd</div>)html"
       u8R"html(</foreignObject></g><g style="display:none"><foreignObject x="130" y="90" width="80" )html"
       u8R"html(height="40">xx</foreignObject></g></svg>)html",
       u8R"html(<style>.b::before{content:"<";color:red}.b::after{content:">";)html"
       u8R"html(color:red}.l::first-line{color:blue}.f::first-letter{color:green;)html"
       u8R"html(font-size:2em}</style><svg width="280" height="180" style="display:block;)html"
       u8R"html(background:#eee"><foreignObject x="10" y="10" width="80" height="40" )html"
       u8R"html(class="b">ab</foreignObject><foreignObject x="130" y="10" width="80" height="60" )html"
       u8R"html(class="l">one two three four</foreignObject><foreignObject x="10" y="90" width="80" )html"
       u8R"html(height="60" class="f">one two three</foreignObject>)html"
       u8R"html(<foreignObject x="130" y="90" width="80" height="60">)html"
       u8R"html(<p class="f l" style="margin:0">one two three</p></foreignObject></svg>)html",
       u8R"html(<div style="text-transform:capitalize;counter-reset:n">ab<svg width="60" )html"
       u8R"html(height="30"><foreignObject x="0" y="0" width="60" height="30">cd <i )html"
       u8R"html(style="counter-increment:n"></i></foreignObject></svg>ef<svg width="60" height="30">)html"
       u8R"html(<foreignObject x="0" y="0" width="60" height="30">g<b>h</b></foreignObject></svg>)html"
       u8R"html(<span class="n" style="counter-increment:n"></span></div>)html"
       u8R"html(<style>.n::before{content:counter(n)}</style><ol><li>a<li>)html"
       u8R"html(<svg width="100" height="50"><foreignObject x="0" y="0" width="100" height="50">)html"
       u8R"html(<ol style="margin:0"><li value="4">b<li>c</ol></foreignObject></svg><li>d</ol>)html",
       u8R"html(<div style="zoom:1.5"><svg width="180" height="120" style="background:#eee">)html"
       u8R"html(<foreignObject x="10" y="10" width="80" height="40" style="background:#cde">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(<foreignObject x="10" y="60" width="80" height="40" style="zoom:2;background:#cde">)html"
       u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
       u8R"html(</svg></div>)html",
       u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
       u8R"html(<foreignObject x="130" y="10" width="80" height="40"><svg width="60" height="30">)html"
       u8R"html(<linearGradient id="g"><stop stop-color="red"/><stop offset="1" stop-color="blue"/>)html"
       u8R"html(</linearGradient><rect width="60" height="30" fill="url(#g)"/></svg></foreignObject>)html"
       u8R"html(<rect x="10" y="90" width="80" height="40" fill="url(#g)"/></svg>)html"});
  }

  TEST_CASE("FragmentPainting: foreign objects where the render tree is wrong",
            "[FragmentPainting][svg:ForeignObjectElement]")
  {
    CheckScenesPaintLike(
      "svg-foreign-objects-fixed",
      {{u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="130" y="10" width="60" height="60" style="width:100px;height:20px;)html"
        u8R"html(x:140px;y:30px"><div style="background:#c35;height:30px;width:60px">ab cd</div>)html"
        u8R"html(</foreignObject><foreignObject x="10" y="90" width="0" height="0" style="width:25%;)html"
        u8R"html(height:calc(10% + 2px)"><div style="background:#c35;height:30px;)html"
        u8R"html(width:60px">ab cd</div></foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="140" y="30" width="100" height="20">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="10" y="90" width="70" height="20">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(</svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="10" y="10" style="overflow:visible">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="130" y="10" width="40" height="0" style="overflow:visible">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="10" y="90" width="0" height="20" style="overflow:visible">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="130" y="90" width="40" height="20" style="overflow:visible;)html"
        u8R"html(width:auto"><div style="background:#c35;height:30px;width:60px">ab cd</div>)html"
        u8R"html(</foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="130" y="20" width="80" height="50" style="box-shadow:4px 4px 3px )html"
        u8R"html(#000;background:#fff">cd</foreignObject><foreignObject x="20" y="100" width="80" )html"
        u8R"html(height="50" style="outline:3px solid #c35;outline-offset:2px">ef</foreignObject>)html"
        u8R"html(</svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:138px;top:28px;width:80px;height:50px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;box-shadow:4px 4px 3px #000;)html"
        u8R"html(background:#fff">cd</div><div style="position:absolute;left:28px;top:108px;)html"
        u8R"html(width:80px;height:50px;box-sizing:border-box;overflow:hidden;outline:3px solid #c35;)html"
        u8R"html(outline-offset:2px">ef</div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="130" y="90" width="80" height="50" style="border-radius:20px;)html"
        u8R"html(background:#3a6;border:4px solid">gh</foreignObject>)html"
        u8R"html(<foreignObject x="130" y="10" width="80" height="40" style="filter:blur(2px)">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<filter id="f" color-interpolation-filters="sRGB"><feOffset dx="10" dy="5"/>)html"
        u8R"html(</filter><foreignObject x="10" y="10" width="80" height="40" )html"
        u8R"html(style="filter:url(#f)"><div style="background:#c35;height:30px;)html"
        u8R"html(width:60px">ab cd</div></foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:138px;top:98px;width:80px;height:50px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;border-radius:20px;background:#3a6;)html"
        u8R"html(border:4px solid">gh</div><div style="position:absolute;left:138px;top:18px;)html"
        u8R"html(width:80px;height:40px;box-sizing:border-box;overflow:hidden;filter:blur(2px)">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></div>)html"
        u8R"html(<div style="position:absolute;left:28px;top:23px;width:80px;height:40px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;"><div style="background:#c35;height:30px;)html"
        u8R"html(width:60px">ab cd</div></div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1"><feFlood flood-color="#3a6"/>)html"
        u8R"html(</filter><filter id="i" filterUnits="userSpaceOnUse" x="0" y="0" width="280" )html"
        u8R"html(height="180"><feImage href="#o"/></filter><filter id="c"><feImage href="#p"/>)html"
        u8R"html(</filter><foreignObject x="10" y="10" width="80" height="40" )html"
        u8R"html(style="background:#fd6"><div style="filter:url(#f);width:40px;height:20px"></div>)html"
        u8R"html(</foreignObject><foreignObject x="10" y="90" width="80" height="40" id="o">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<g transform="translate(120 -80)"><rect width="1" height="1" filter="url(#i)"/></g>)html"
        u8R"html(<foreignObject x="130" y="90" width="80" height="40" style="background:#fd6" )html"
        u8R"html(id="p"><div style="filter:url(#c);background:#c35;width:40px;height:20px"></div>)html"
        u8R"html(</foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="10" y="10" width="80" height="40" style="background:#fd6">)html"
        u8R"html(<div style="width:40px;height:20px;background:#3a6"></div></foreignObject>)html"
        u8R"html(<foreignObject x="10" y="90" width="80" height="40">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="130" y="10" width="80" height="40">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="130" y="90" width="80" height="40" style="background:#fd6">)html"
        u8R"html(</foreignObject></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="20" y="20" width="100" height="100" style="background:#fd6">)html"
        u8R"html(<div style="position:relative;z-index:-1;left:20px;top:20px;width:50px;height:50px;)html"
        u8R"html(background:#238"></div></foreignObject><foreignObject x="140" y="20" width="100" )html"
        u8R"html(height="60" style="background:#cde"><div style="height:50%;width:50%;)html"
        u8R"html(background:#3a6"></div></foreignObject><rect x="60" y="60" width="150" height="20" )html"
        u8R"html(fill="teal"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:28px;top:28px;width:100px;height:100px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:#fd6">)html"
        u8R"html(<div style="margin:20px;width:50px;height:50px;background:#238"></div></div>)html"
        u8R"html(<div style="position:absolute;left:148px;top:28px;width:100px;height:60px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:#cde">)html"
        u8R"html(<div style="height:30px;width:50px;background:#3a6"></div></div>)html"
        u8R"html(<div style="position:absolute;left:68px;top:68px;width:150px;height:20px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:teal"></div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="10" y="10" width="100" height="50" style="columns:2;)html"
        u8R"html(column-rule:1px solid red;background:#cde">one two three four five six )html"
        u8R"html(seven</foreignObject><foreignObject x="130.5" y="10.5" width="50.3" height="40.7" )html"
        u8R"html(style="background:#cde;border:1px solid">ab</foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:18px;top:18px;width:100px;height:50px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;columns:2;column-rule:1px solid red;)html"
        u8R"html(background:#cde">one two three four five six seven</div>)html"
        u8R"html(<div style="position:absolute;left:138.5px;top:18.5px;width:50.3px;height:40.7px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:#cde;border:1px solid">ab</div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<clipPath id="c"><circle cx="40" cy="30" r="15"/></clipPath><mask id="m">)html"
        u8R"html(<rect x="10" y="90" width="40" height="40" fill="#fff"/></mask>)html"
        u8R"html(<foreignObject x="10" y="10" width="80" height="40" style="clip-path:url(#c)">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="10" y="90" width="80" height="40" style="mask:url(#m)">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(<foreignObject x="130" y="10" width="80" height="40" )html"
        u8R"html(style="mask-image:linear-gradient(90deg,#000,transparent)">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject>)html"
        u8R"html(</svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:18px;top:18px;width:80px;height:40px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;clip-path:circle(15px at 30px 20px)">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></div>)html"
        u8R"html(<div style="position:absolute;left:18px;top:98px;width:40px;height:40px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;"><div style="background:#c35;height:30px;)html"
        u8R"html(width:60px">ab cd</div></div><div style="position:absolute;left:138px;top:18px;)html"
        u8R"html(width:80px;height:40px;box-sizing:border-box;overflow:hidden;)html"
        u8R"html(mask-image:linear-gradient(90deg,#000,transparent)">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="10" y="10" width="80" height="40">)html"
        u8R"html(<div style="mix-blend-mode:multiply;background:#c35;width:60px;height:30px"></div>)html"
        u8R"html(</foreignObject><foreignObject x="130" y="10" width="80" height="40" )html"
        u8R"html(style="background:#fd6"><div style="mix-blend-mode:multiply;background:#c35;)html"
        u8R"html(width:60px;height:30px"></div></foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:18px;top:18px;width:60px;height:30px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:#c35"></div>)html"
        u8R"html(<div style="position:absolute;left:138px;top:18px;width:80px;height:40px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:#fd6">)html"
        u8R"html(<div style="mix-blend-mode:multiply;background:#c35;width:60px;height:30px"></div>)html"
        u8R"html(</div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<foreignObject x="10" y="10" width="80" height="40">)html"
        u8R"html(<div style="background:linear-gradient(90deg,red,blue) fixed;width:70px;)html"
        u8R"html(height:30px"></div></foreignObject><foreignObject x="10" y="90" width="80" )html"
        u8R"html(height="40" style="background:linear-gradient(90deg,red,blue) fixed">)html"
        u8R"html(</foreignObject><g transform="translate(120)"><foreignObject x="10" y="10" )html"
        u8R"html(width="80" height="40" style="background:linear-gradient(90deg,red,blue) fixed">)html"
        u8R"html(</foreignObject></g><foreignObject x="10" y="90" width="80" height="40" )html"
        u8R"html(style="transform:translate(120px);background:linear-gradient(90deg,red,blue) )html"
        u8R"html(fixed"></foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:18px;top:18px;width:70px;height:30px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:linear-gradient(90deg,red,blue) )html"
        u8R"html(fixed"></div><div style="position:absolute;left:18px;top:98px;width:80px;)html"
        u8R"html(height:40px;box-sizing:border-box;overflow:hidden;)html"
        u8R"html(background:linear-gradient(90deg,red,blue) fixed"></div>)html"
        u8R"html(<div style="position:absolute;left:138px;top:18px;width:80px;height:40px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:linear-gradient(90deg,red,blue)">)html"
        u8R"html(</div><div style="position:absolute;left:138px;top:98px;width:80px;height:40px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:linear-gradient(90deg,red,blue)">)html"
        u8R"html(</div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;)html"
        u8R"html(background:#eee" viewBox="0 0 140 90"><foreignObject x="5" y="5" width="40" )html"
        u8R"html(height="20" style="background:linear-gradient(90deg,red,blue) fixed">)html"
        u8R"html(</foreignObject></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:18px;top:18px;width:80px;height:40px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;background:linear-gradient(90deg,red,blue) )html"
        u8R"html(fixed"></div>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<g opacity=".5"><foreignObject x="20" y="20" width="20" height="10" )html"
        u8R"html(style="overflow:visible"><div style="background:#c35;height:30px;)html"
        u8R"html(width:60px">ab cd</div></foreignObject></g><g style="filter:drop-shadow(3px 3px 0 )html"
        u8R"html(#238)"><foreignObject x="130" y="20" width="20" height="10" )html"
        u8R"html(style="overflow:visible"><div style="position:relative;left:20px;)html"
        u8R"html(transform:scale(1.2,1.5);width:60px;height:20px;background:#3a6"></div>)html"
        u8R"html(</foreignObject></g><g style="outline:2px solid red">)html"
        u8R"html(<foreignObject x="20" y="90" width="40" height="20" style="overflow:visible">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></foreignObject></g>)html"
        u8R"html(<g style="outline:2px solid red"><foreignObject x="130" y="90" width="40" )html"
        u8R"html(height="20" style="box-shadow:8px 8px 0 #238"></foreignObject></g></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"></svg>)html"
        u8R"html(<div style="position:absolute;left:28px;top:28px;width:20px;height:10px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;overflow:visible;opacity:.5">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></div>)html"
        u8R"html(<div style="position:absolute;left:138px;top:28px;width:20px;height:10px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;overflow:visible">)html"
        u8R"html(<div style="position:absolute;left:23px;top:3px;transform:scale(1.2,1.5);width:60px;)html"
        u8R"html(height:20px;background:#238"></div><div style="position:relative;left:20px;)html"
        u8R"html(transform:scale(1.2,1.5);width:60px;height:20px;background:#3a6"></div></div>)html"
        u8R"html(<div style="position:absolute;left:28px;top:98px;width:40px;height:20px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;overflow:visible">)html"
        u8R"html(<div style="background:#c35;height:30px;width:60px">ab cd</div></div>)html"
        u8R"html(<div style="position:absolute;left:138px;top:98px;width:40px;height:20px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;box-shadow:8px 8px 0 #238"></div>)html"
        u8R"html(<div style="position:absolute;left:26px;top:96px;width:44px;height:24px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;border:2px solid red"></div>)html"
        u8R"html(<div style="position:absolute;left:136px;top:96px;width:44px;height:24px;)html"
        u8R"html(box-sizing:border-box;overflow:hidden;border:2px solid red"></div>)html"}});
  }

  namespace
  {
    /// @brief How different glyphs can be from the shapes they look like: their edges are to the nearest
    /// sixty-fourth of a pixel.
    constexpr uint32 SVGTextTolerance = 6u;
  }

  namespace
  { /// @brief @p content in a 280x160 `<svg>` whose text is in 20px squares, with @p style.
    KRYS_NODISCARD utf8_string SVGScene(utf8_stringview content, utf8_stringview style = u8"")
    {
      auto scene =
        utf8_string(u8"<style>body{margin:0}text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}"
                    u8"text,tspan{text-decoration-thickness:4px}");
      scene += style;
      scene += u8"</style><svg width=280 height=160 style='display:block;background:#eee'>";
      scene += content;
      scene += u8"</svg>";
      return scene;
    }

    /// @brief Checks that the new pipeline paints the first of each of @p pairs, the content of an
    /// SVGScene(), as the render tree paints the second.
    void CheckSVGScenesPaintLike(const std::string &name,
                                 std::initializer_list<Pair<utf8_stringview, utf8_stringview>> pairs)
    {
      REQUIRE(AddSquareFont());
      for (size_t index = 0; index < pairs.size(); ++index)
      {
        const auto &[content, reference] = pairs.begin()[index];
        CheckSceneIs(name, index, PaintSceneWithBoth(SVGScene(content)).first,
                     PaintSceneWithBoth(SVGScene(reference)).second, SVGTextTolerance);
      }
    }
  }

  TEST_CASE("FragmentPainting: SVG text is filled where it is laid out", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-fill",
      {{u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="10" y="26" fill="#238">XX</text>)html"
        u8R"html(<text x="60" y="26" fill="none">XX</text><text x="110" y="26" color="#3a6" )html"
        u8R"html(fill="currentcolor">X X</text><text x="10" y="66">X<tspan fill="#c35">X</tspan>)html"
        u8R"html(<tspan fill="#238" dx="10" dy="5">Xp</tspan></text>)html"
        u8R"html(<text x="110" y="66" fill="#c35">X<tspan visibility="hidden">X</tspan>X<tspan )html"
        u8R"html(style="display:none">X</tspan>X</text><text x="200" y="66" )html"
        u8R"html(visibility="hidden">X<tspan visibility="visible" fill="#238">X</tspan></text>)html"
        u8R"html(<text x="10" y="106" style="fill:url(#none)">XX</text>)html"
        u8R"html(<text x="60" y="106" style="fill:url(#none) #c35">XX</text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 10h40v20H10z" fill="#238"/><path d="M110 10h20v20h-20zM150 )html"
        u8R"html(10h20v20h-20z" fill="#3a6"/><path d="M10 50h20v20H10z"/>)html"
        u8R"html(<path d="M30 50h20v20H30z" fill="#c35"/><path d="M60 55h20v20H60zM80 71h20v4H80z" )html"
        u8R"html(fill="#238"/><path d="M110 50h20v20h-20zM150 50h40v20h-40z" fill="#c35"/>)html"
        u8R"html(<path d="M220 50h20v20h-20z" fill="#238"/><path d="M60 90h40v20H60z" fill="#c35"/>)html"
        u8R"html(</svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="10 40 80" y="26 36" )html"
        u8R"html(fill="#238">XXX</text><text x="150" y="40" rotate="45 0" fill="#c35">XX</text>)html"
        u8R"html(<text x="10" y="96" textLength="80" fill="#3a6">XX</text>)html"
        u8R"html(<text x="120" y="96" textLength="80" lengthAdjust="spacingAndGlyphs" )html"
        u8R"html(fill="#238">XX</text><path id="p" d="M20 150h60v-40" fill="none"/>)html"
        u8R"html(<text fill="#c35"><textPath href="#p" startOffset="20">XXX</textPath></text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 10h20v20H10zM40 20h20v20H40zM80 20h20v20H80z" fill="#238"/>)html"
        u8R"html(<path d="M150 24h20v20h-20z" transform="rotate(45 150 40)" fill="#c35"/>)html"
        u8R"html(<path d="M170 24h20v20h-20z" fill="#c35"/><path d="M10 80h20v20H10zM70 )html"
        u8R"html(80h20v20H70z" fill="#3a6"/><path d="M120 80h80v20h-80z" fill="#238"/>)html"
        u8R"html(<path d="M40 134h20v20H40zM60 134h20v20H60zM64 150v-20h20v20z" fill="#c35"/></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="10" y="26" fill="#238" )html"
        u8R"html(fill-opacity=".5">X<tspan dx="-10">X</tspan></text>)html"
        u8R"html(<text x="60" y="26" fill="rgb(200 50 80/.5)" fill-opacity=".5">X<tspan dx="-10" )html"
        u8R"html(dy="5">X</tspan></text><text x="110 120" y="26" fill="#238" )html"
        u8R"html(fill-opacity=".5">XX</text><text x="160" y="26" fill="#238" )html"
        u8R"html(fill-opacity=".5">X<tspan dx="-10" fill="#c35">X</tspan></text>)html"
        u8R"html(<text x="10" y="66" fill="#238" fill-opacity=".5">X<tspan dx="-10" )html"
        u8R"html(stroke-width="3">X</tspan></text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 10h30v20H10z" fill="#238" fill-opacity=".5"/>)html"
        u8R"html(<path d="M60 10h20v20H60zM70 15h20v20H70z" fill="rgb(200 50 80)" )html"
        u8R"html(fill-opacity=".25"/><g fill="#238" fill-opacity=".5"><path d="M110 10h20v20h-20z"/>)html"
        u8R"html(<path d="M120 10h20v20h-20z"/><path d="M160 10h20v20h-20z"/></g>)html"
        u8R"html(<path d="M170 10h20v20h-20z" fill="#c35" fill-opacity=".5"/>)html"
        u8R"html(<path d="M10 50h30v20H10z" fill="#238" fill-opacity=".5"/></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: SVG text chunks are stroked as one shape", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-stroke",
      {{u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><g stroke="#c35" stroke-width="6" )html"
        u8R"html(fill="#238"><text x="10" y="26">XX</text><text x="70" y="26">X<tspan )html"
        u8R"html(fill="#3a6">X</tspan></text><text x="130" y="26" paint-order="stroke">X<tspan )html"
        u8R"html(fill="#3a6">X</tspan></text><text x="190 210" y="26" fill="#238">XX</text>)html"
        u8R"html(<text x="10" y="76" paint-order="markers stroke">X</text>)html"
        u8R"html(<text x="50" y="76">X<tspan paint-order="stroke" fill="#3a6">X</tspan></text>)html"
        u8R"html(<text x="110" y="76" stroke="none">X</text><text x="150" y="76" )html"
        u8R"html(stroke-width="0">X</text><text x="190" y="76" fill="none">XX</text></g></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<g stroke="#c35" stroke-width="6" fill="#238"><path d="M10 10h20v20h-20z M30 )html"
        u8R"html(10h20v20h-20z"/><path d="M70 10h20v20h-20z" stroke="none"/>)html"
        u8R"html(<path d="M90 10h20v20h-20z" stroke="none" fill="#3a6"/>)html"
        u8R"html(<path d="M70 10h20v20h-20z M90 10h20v20h-20z" fill="none"/>)html"
        u8R"html(<path d="M130 10h20v20h-20z M150 10h20v20h-20z" fill="none"/>)html"
        u8R"html(<path d="M130 10h20v20h-20z" stroke="none"/><path d="M150 10h20v20h-20z" )html"
        u8R"html(stroke="none" fill="#3a6"/><path d="M190 10h20v20h-20z"/>)html"
        u8R"html(<path d="M210 10h20v20h-20z"/><path d="M10 60h20v20h-20z" paint-order="stroke"/>)html"
        u8R"html(<path d="M50 60h20v20h-20z" stroke="none"/><path d="M70 60h20v20h-20z" )html"
        u8R"html(fill="none"/><path d="M50 60h20v20h-20z" fill="none"/>)html"
        u8R"html(<path d="M70 60h20v20h-20z" stroke="none" fill="#3a6"/>)html"
        u8R"html(<path d="M110 60h20v20h-20zM150 60h20v20h-20z" stroke="none"/>)html"
        u8R"html(<path d="M190 60h20v20h-20z M210 60h20v20h-20z" fill="none"/></g></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><g stroke="#c35" fill="none" )html"
        u8R"html(stroke-width="6"><text x="10" y="26" stroke-opacity=".5">XX</text>)html"
        u8R"html(<text x="70" y="26" stroke-opacity=".5">X<tspan fill-opacity=".3">X</tspan></text>)html"
        u8R"html(<text x="130" y="26" stroke-dasharray="6 4" stroke-dashoffset="3" )html"
        u8R"html(stroke-width="3">XX</text><text x="190" y="26" stroke-linejoin="round">X</text>)html"
        u8R"html(<text x="230" y="26" stroke-linejoin="bevel">X</text>)html"
        u8R"html(<text x="10" y="76" stroke-width="2%">X</text><g transform="translate(50 40) )html"
        u8R"html(scale(2 1)"><text x="0" y="36">X</text><text x="30" y="36" )html"
        u8R"html(vector-effect="non-scaling-stroke">X<tspan>X</tspan></text>)html"
        u8R"html(<text x="80" y="36">X<tspan vector-effect="non-scaling-stroke">X</tspan></text></g>)html"
        u8R"html(<text x="10" y="136" stroke-dasharray="none" rotate="20">XX</text></g></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<g stroke="#c35" fill="none" stroke-width="6"><path d="M10 10h20v20h-20z M30 )html"
        u8R"html(10h20v20h-20z" stroke-opacity=".5"/><path d="M70 10h20v20h-20z M90 10h20v20h-20z" )html"
        u8R"html(stroke-opacity=".5"/><path d="M130 10h20v20h-20z M150 10h20v20h-20z" )html"
        u8R"html(stroke-dasharray="6 4" stroke-dashoffset="3" stroke-width="3"/>)html"
        u8R"html(<path d="M190 10h20v20h-20z" stroke-linejoin="round"/>)html"
        u8R"html(<path d="M230 10h20v20h-20z" stroke-linejoin="bevel"/>)html"
        u8R"html(<path d="M10 60h20v20h-20z" stroke-width="2%"/>)html"
        u8R"html(<g transform="translate(50 40) scale(2 1)"><path d="M0 20h20v20h-20z"/>)html"
        u8R"html(<path d="M30 20h20v20h-20z" vector-effect="non-scaling-stroke"/>)html"
        u8R"html(<path d="M50 20h20v20h-20z"/><path d="M80 20h20v20h-20z"/>)html"
        u8R"html(<path d="M100 20h20v20h-20z" vector-effect="non-scaling-stroke"/></g>)html"
        u8R"html(<path d="M10 120h20v20h-20z" transform="rotate(20 10 136)"/>)html"
        u8R"html(<path d="M30 120h20v20h-20z" transform="rotate(20 30 136)"/></g></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: SVG text takes gradients and patterns", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-paint-servers",
      {{u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><linearGradient id="g">)html"
        u8R"html(<stop stop-color="red"/><stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<linearGradient id="u" gradientUnits="userSpaceOnUse" x1="50" x2="200">)html"
        u8R"html(<stop stop-color="lime"/><stop offset="1" stop-color="navy"/></linearGradient>)html"
        u8R"html(<linearGradient id="v" x2="0" y2="1"><stop stop-color="red"/>)html"
        u8R"html(<stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<pattern id="p" width="8" height="8" patternUnits="userSpaceOnUse">)html"
        u8R"html(<rect width="8" height="8" fill="#fd6"/><circle cx="4" cy="4" r="3" fill="#238"/>)html"
        u8R"html(</pattern><pattern id="q" width=".25" height=".5">)html"
        u8R"html(<rect width="7" height="5" fill="#3a6"/></pattern>)html"
        u8R"html(<text x="10" y="26" fill="url(#g)">XX XX</text>)html"
        u8R"html(<text x="130" y="26">X<tspan fill="url(#g)">X<tspan dx="20">X</tspan>)html"
        u8R"html(</tspan>X</text><text x="10" y="66" fill="url(#u)">XX<tspan dx="50" )html"
        u8R"html(dy="5">XX</tspan></text><text x="10" y="106" fill="url(#p)">XX<tspan dx="4" )html"
        u8R"html(dy="3">X</tspan></text><text x="110" y="106" fill="url(#q)">XX<tspan )html"
        u8R"html(dy="20">XX</tspan></text><text x="10" y="156" fill="none" stroke="url(#g)" )html"
        u8R"html(stroke-width="5">XX X</text><text x="110" y="156" fill="url(#g)" )html"
        u8R"html(fill-opacity=".5">XX</text><text x="180" y="156" fill="url(#g)" rotate="30 0" )html"
        u8R"html(textLength="60">XX</text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<linearGradient id="g"><stop stop-color="red"/><stop offset="1" stop-color="blue"/>)html"
        u8R"html(</linearGradient><linearGradient id="u" gradientUnits="userSpaceOnUse" x1="50" )html"
        u8R"html(x2="200"><stop stop-color="lime"/><stop offset="1" stop-color="navy"/>)html"
        u8R"html(</linearGradient><linearGradient id="v" x2="0" y2="1"><stop stop-color="red"/>)html"
        u8R"html(<stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<pattern id="p" width="8" height="8" patternUnits="userSpaceOnUse">)html"
        u8R"html(<rect width="8" height="8" fill="#fd6"/><circle cx="4" cy="4" r="3" fill="#238"/>)html"
        u8R"html(</pattern><pattern id="q" width=".25" height=".5">)html"
        u8R"html(<rect width="7" height="5" fill="#3a6"/></pattern>)html"
        u8R"html(<path d="M10 10h40v20H10zM70 10h40v20H70z" fill="url(#g)"/>)html"
        u8R"html(<path d="M130 10h20v20h-20zM210 10h20v20h-20z"/>)html"
        u8R"html(<path d="M130 10h0v20h0z M150 10h20v20h-20zM190 10h20v20h-20zM230 10h0v20h0z" )html"
        u8R"html(fill="url(#g)"/><path d="M10 50h40v20H10zM100 55h40v20h-40z" fill="url(#u)"/>)html"
        u8R"html(<path d="M10 90h40v20H10zM54 93h20v20H54z" fill="url(#p)"/>)html"
        u8R"html(<path d="M110 90h40v20h-40zM150 110h40v20h-40z" fill="url(#q)"/>)html"
        u8R"html(<path d="M10 140h20v20h-20z M30 140h20v20h-20z M70 140h20v20h-20z" fill="none" )html"
        u8R"html(stroke="url(#g)" stroke-width="5"/><path d="M110 140h40v20h-40z" fill="url(#g)" )html"
        u8R"html(fill-opacity=".5"/><path d="M188 142.144l17.321 10l-10 17.321l-17.321-10zM220 )html"
        u8R"html(140h20v20h-20z" fill="url(#g)"/></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><linearGradient id="g">)html"
        u8R"html(<stop stop-color="red"/><stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<linearGradient id="u" gradientUnits="userSpaceOnUse" x1="50" x2="200">)html"
        u8R"html(<stop stop-color="lime"/><stop offset="1" stop-color="navy"/></linearGradient>)html"
        u8R"html(<linearGradient id="v" x2="0" y2="1"><stop stop-color="red"/>)html"
        u8R"html(<stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<pattern id="p" width="8" height="8" patternUnits="userSpaceOnUse">)html"
        u8R"html(<rect width="8" height="8" fill="#fd6"/><circle cx="4" cy="4" r="3" fill="#238"/>)html"
        u8R"html(</pattern><pattern id="q" width=".25" height=".5">)html"
        u8R"html(<rect width="7" height="5" fill="#3a6"/></pattern>)html"
        u8R"html(<text x="30" y="10" style="writing-mode:vertical-rl;)html"
        u8R"html(text-orientation:upright" fill="url(#v)">XX</text>)html"
        u8R"html(<text x="80" y="10" style="writing-mode:vertical-rl" fill="url(#v)">XX</text>)html"
        u8R"html(<text x="130" y="10" style="writing-mode:vertical-rl;)html"
        u8R"html(text-orientation:upright" fill="url(#p)">XX</text>)html"
        u8R"html(<text x="180" y="10" style="writing-mode:vertical-rl;)html"
        u8R"html(text-orientation:upright" fill="none" stroke="url(#v)" stroke-width="6">XX</text>)html"
        u8R"html(<text x="10" y="100" lengthAdjust="spacingAndGlyphs" textLength="100" )html"
        u8R"html(fill="url(#p)">XX</text><g transform="translate(140 100) skewX(20)">)html"
        u8R"html(<text fill="url(#g)">X</text></g></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<linearGradient id="g"><stop stop-color="red"/><stop offset="1" stop-color="blue"/>)html"
        u8R"html(</linearGradient><linearGradient id="u" gradientUnits="userSpaceOnUse" x1="50" )html"
        u8R"html(x2="200"><stop stop-color="lime"/><stop offset="1" stop-color="navy"/>)html"
        u8R"html(</linearGradient><linearGradient id="v" x2="0" y2="1"><stop stop-color="red"/>)html"
        u8R"html(<stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<pattern id="p" width="8" height="8" patternUnits="userSpaceOnUse">)html"
        u8R"html(<rect width="8" height="8" fill="#fd6"/><circle cx="4" cy="4" r="3" fill="#238"/>)html"
        u8R"html(</pattern><pattern id="q" width=".25" height=".5">)html"
        u8R"html(<rect width="7" height="5" fill="#3a6"/></pattern>)html"
        u8R"html(<path d="M20 10h20v40H20z" fill="url(#v)"/><path d="M70 10h20v40H70z" )html"
        u8R"html(fill="url(#v)"/><path d="M120 10h20v40h-20z" fill="url(#p)"/>)html"
        u8R"html(<path d="M170 10h20v20h-20zM170 30h20v20h-20z" fill="none" stroke="url(#v)" )html"
        u8R"html(stroke-width="6"/><path d="M10 84h100v20H10z" fill="url(#p)"/>)html"
        u8R"html(<g transform="translate(140 100) skewX(20)"><path d="M0-16h20v20H0z" )html"
        u8R"html(fill="url(#g)"/></g></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: effects on SVG text and elements in it", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-effects",
      {{u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><clipPath id="c" )html"
        u8R"html(clipPathUnits="objectBoundingBox"><path d="M0 0h.75v.5H0z"/></clipPath>)html"
        u8R"html(<clipPath id="d"><path d="M0 0h300v20H0z"/></clipPath>)html"
        u8R"html(<mask id="m" maskContentUnits="objectBoundingBox">)html"
        u8R"html(<path d="M0 0h.5v1H0z" fill="#fff"/><path d="M.5 0h.5v1H.5z" fill="#888"/></mask>)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1"><feFlood flood-color="#3a6"/>)html"
        u8R"html(</filter><filter id="o" x="-1" y="-1" width="3" height="3">)html"
        u8R"html(<feOffset dx="5" dy="5"/></filter><text x="10" y="26" opacity=".5" stroke="#c35" )html"
        u8R"html(stroke-width="6">XX</text><text x="70" y="26" clip-path="url(#c)">XX</text>)html"
        u8R"html(<text x="130" y="26" style="clip-path:inset(0 25% 0 0)">XX</text>)html"
        u8R"html(<text x="190" y="26" mask="url(#m)">XX</text><text x="10" y="76" )html"
        u8R"html(filter="url(#f)">XX</text><text x="70" y="76" filter="url(#o)">XX</text>)html"
        u8R"html(<text x="130" y="76" fill="#3a6" style="mix-blend-mode:multiply">XX</text>)html"
        u8R"html(<text x="190" y="76" clip-path="url(#d)" transform="translate(0 0)">XX</text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<clipPath id="c" clipPathUnits="objectBoundingBox"><path d="M0 0h.75v.5H0z"/>)html"
        u8R"html(</clipPath><clipPath id="d"><path d="M0 0h300v20H0z"/></clipPath>)html"
        u8R"html(<mask id="m" maskContentUnits="objectBoundingBox">)html"
        u8R"html(<path d="M0 0h.5v1H0z" fill="#fff"/><path d="M.5 0h.5v1H.5z" fill="#888"/></mask>)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1"><feFlood flood-color="#3a6"/>)html"
        u8R"html(</filter><filter id="o" x="-1" y="-1" width="3" height="3">)html"
        u8R"html(<feOffset dx="5" dy="5"/></filter><path d="M10 10h20v20h-20z M30 10h20v20h-20z" )html"
        u8R"html(opacity=".5" stroke="#c35" stroke-width="6"/><path d="M70 10h30v10H70zM130 )html"
        u8R"html(10h30v20h-30z"/><path d="M190 10h40v20h-40z" mask="url(#m)"/>)html"
        u8R"html(<path d="M10 60h40v20H10z" fill="#3a6"/><path d="M75 65h40v20H75z"/>)html"
        u8R"html(<path d="M130 60h40v20h-40z" fill="#3a6" style="mix-blend-mode:multiply"/></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF'}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><clipPath id="c" )html"
        u8R"html(clipPathUnits="objectBoundingBox"><path d="M0 0h.75v.5H0z"/></clipPath>)html"
        u8R"html(<clipPath id="d"><path d="M0 0h300v20H0z"/></clipPath>)html"
        u8R"html(<mask id="m" maskContentUnits="objectBoundingBox">)html"
        u8R"html(<path d="M0 0h.5v1H0z" fill="#fff"/><path d="M.5 0h.5v1H.5z" fill="#888"/></mask>)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1"><feFlood flood-color="#3a6"/>)html"
        u8R"html(</filter><filter id="o" x="-1" y="-1" width="3" height="3">)html"
        u8R"html(<feOffset dx="5" dy="5"/></filter><text x="10" y="26">X<tspan opacity=".5" )html"
        u8R"html(stroke="#c35" stroke-width="6">X</tspan>X</text>)html"
        u8R"html(<text x="90" y="26">XX<tspan clip-path="url(#c)">XX</tspan></text>)html"
        u8R"html(<text x="190" y="26">X<tspan style="clip-path:inset(0 25% 0 0)">XX</tspan>X</text>)html"
        u8R"html(<text x="10" y="76">XX<tspan mask="url(#m)">XX</tspan></text>)html"
        u8R"html(<text x="110" y="76" fill="#c35">X<tspan filter="url(#f)">X</tspan>X</text>)html"
        u8R"html(<text x="190" y="76" fill="#c35">X<tspan fill="#238" )html"
        u8R"html(filter="url(#o)">X</tspan>X</text><text x="10" y="126" fill="#fd6">X<tspan )html"
        u8R"html(style="mix-blend-mode:multiply" dx="-10" fill="#3a6">X</tspan></text>)html"
        u8R"html(<text x="70" y="126" fill="#c35">X<tspan opacity=".5" dx="-10" fill="#238">X<tspan )html"
        u8R"html(opacity=".5" dx="-10">X</tspan></tspan>X</text>)html"
        u8R"html(<text x="150" y="126" opacity=".5" fill="#c35">X<tspan fill="#238" )html"
        u8R"html(dx="-10">X</tspan></text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<clipPath id="c" clipPathUnits="objectBoundingBox"><path d="M0 0h.75v.5H0z"/>)html"
        u8R"html(</clipPath><clipPath id="d"><path d="M0 0h300v20H0z"/></clipPath>)html"
        u8R"html(<mask id="m" maskContentUnits="objectBoundingBox">)html"
        u8R"html(<path d="M0 0h.5v1H0z" fill="#fff"/><path d="M.5 0h.5v1H.5z" fill="#888"/></mask>)html"
        u8R"html(<filter id="f" x="0" y="0" width="1" height="1"><feFlood flood-color="#3a6"/>)html"
        u8R"html(</filter><filter id="o" x="-1" y="-1" width="3" height="3">)html"
        u8R"html(<feOffset dx="5" dy="5"/></filter><path d="M10 10h20v20H10z"/>)html"
        u8R"html(<path d="M30 10h20v20H30z" opacity=".5" stroke="#c35" stroke-width="6"/>)html"
        u8R"html(<path d="M50 10h20v20H50z"/><path d="M90 10h40v20H90zM130 10h20v10h-20z"/>)html"
        u8R"html(<path d="M190 10h60v20h-60zM250 10h20v20h-20z"/><path d="M10 60h40v20H10z"/>)html"
        u8R"html(<g mask="url(#m)"><path d="M10 60h80v20H10z" fill="none"/>)html"
        u8R"html(<path d="M50 60h40v20H50z"/></g><path d="M110 60h60v20h-60z" fill="#3a6"/>)html"
        u8R"html(<path d="M150 60h20v20h-20z" fill="#c35"/><path d="M190 60h20v20h-20z" )html"
        u8R"html(fill="#c35"/><path d="M215 65h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M230 60h20v20h-20z" fill="#c35"/><path d="M10 110h20v20H10z" fill="#fd6"/>)html"
        u8R"html(<path d="M20 110h20v20H20z" fill="#3a6" style="mix-blend-mode:multiply"/>)html"
        u8R"html(<path d="M70 110h20v20H70z" fill="#c35"/><g opacity=".5" fill="#238">)html"
        u8R"html(<path d="M80 110h20v20H80z"/><path d="M90 110h20v20H90z" opacity=".5"/></g>)html"
        u8R"html(<path d="M110 110h20v20h-20z" fill="#c35"/><g opacity=".5">)html"
        u8R"html(<path d="M150 110h20v20h-20z" fill="#c35"/><path d="M160 110h20v20h-20z" )html"
        u8R"html(fill="#238"/></g></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: SVG text's line decorations", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-lines",
      {{u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="10" y="30" fill="#238" )html"
        u8R"html(text-decoration="underline">XX</text><text x="70" y="30" fill="#238" )html"
        u8R"html(text-decoration="overline underline" stroke="#c35">X</text>)html"
        u8R"html(<g fill="#3a6" text-decoration="underline"><text x="110" y="30" fill="#238">X<tspan )html"
        u8R"html(fill="#fd6" text-decoration="line-through">X</tspan></text></g>)html"
        u8R"html(<text x="170" y="30" fill="#238" text-decoration="underline">X<tspan fill="#c35" )html"
        u8R"html(text-decoration="underline">X</tspan>X</text><text x="10" y="80" fill="none" )html"
        u8R"html(text-decoration="line-through">XX</text><text x="70" y="80" fill="none" )html"
        u8R"html(stroke="#c35" stroke-width="2" paint-order="stroke" )html"
        u8R"html(text-decoration="line-through">X</text><text x="110" y="80" fill="#238" )html"
        u8R"html(fill-opacity=".5" text-decoration="underline">X<tspan fill="none">XX</tspan></text>)html"
        u8R"html(<text x="190" y="80" fill="#238" text-decoration="underline">X<tspan )html"
        u8R"html(visibility="hidden">X</tspan>X</text><text x="10" y="130" fill="#238" )html"
        u8R"html(text-decoration="underline">X<tspan opacity=".5">X</tspan>X</text>)html"
        u8R"html(<text x="90" y="130" fill="#238" text-decoration="underline">X<tspan fill="#c35" )html"
        u8R"html(baseline-shift="10">X</tspan>X</text><text x="170" y="130" fill="#238" )html"
        u8R"html(text-decoration="underline">X<tspan fill="#c35" dy="10">X</tspan>X</text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 31h40v4h-40z" fill="#238"/><path d="M10 14h20v20h-20z M30 )html"
        u8R"html(14h20v20h-20z" fill="#238"/><path d="M70 31h20v4h-20z" fill="#238" stroke="#c35"/>)html"
        u8R"html(<path d="M70 11.25h20v4h-20z" fill="#238" stroke="#c35"/>)html"
        u8R"html(<path d="M70 14h20v20h-20z" fill="#238" stroke="#c35"/>)html"
        u8R"html(<path d="M110 31h40v4h-40z" fill="#3a6"/><path d="M110 14h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M130 14h20v20h-20z" fill="#fd6"/><path d="M130 23.2917h20v4h-20z" )html"
        u8R"html(fill="#fd6"/><path d="M170 31h60v4h-60z" fill="#238"/>)html"
        u8R"html(<path d="M190 31h20v4h-20z" fill="#c35"/><path d="M170 14h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M190 14h20v20h-20z" fill="#c35"/><path d="M210 14h20v20h-20z" )html"
        u8R"html(fill="#238"/><path d="M70 64h20v20h-20z" fill="none" stroke="#c35" )html"
        u8R"html(stroke-width="2"/><path d="M70 73.2917h20v4h-20z" fill="none" stroke="#c35" )html"
        u8R"html(stroke-width="2"/><path d="M110 81h60v4h-60z" fill="#238" fill-opacity=".5"/>)html"
        u8R"html(<path d="M110 64h20v20h-20z" fill="#238" fill-opacity=".5"/>)html"
        u8R"html(<path d="M190 81h20v4h-20zM230 81h20v4h-20zM190 64h20v20h-20zM230 64h20v20h-20z" )html"
        u8R"html(fill="#238"/><path d="M10 131h20v4h-20zM10 114h20v20h-20zM50 131h20v4h-20zM50 )html"
        u8R"html(114h20v20h-20z" fill="#238"/><g opacity=".5" fill="#238">)html"
        u8R"html(<path d="M30 131h20v4h-20z" /><path d="M30 114h20v20h-20z" /></g>)html"
        u8R"html(<path d="M90 131h60v4h-60z" fill="#238"/><path d="M90 114h20v20h-20zM130 )html"
        u8R"html(114h20v20h-20z" fill="#238"/><path d="M110 104h20v20h-20z" fill="#c35"/>)html"
        u8R"html(<path d="M170 131h20v4h-20zM190 141h40v4h-40z" fill="#238"/>)html"
        u8R"html(<path d="M170 114h20v20h-20zM210 124h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M190 124h20v20h-20z" fill="#c35"/></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><g fill="none"><g fill="#238">)html"
        u8R"html(<text x="10" y="10" style="text-decoration:underline double">  </text>)html"
        u8R"html(<text x="70" y="10" style="text-decoration:underline dashed">  </text>)html"
        u8R"html(<text x="130" y="10" style="text-decoration:underline dotted">  </text>)html"
        u8R"html(<text x="190" y="10" style="text-decoration:underline;)html"
        u8R"html(text-underline-offset:9px"> <tspan style="text-decoration:overline"> </tspan>)html"
        u8R"html(</text><text x="10" y="60" style="text-decoration:underline" )html"
        u8R"html(textLength="60">  </text><text x="90" y="60" style="text-decoration:underline" )html"
        u8R"html(textLength="60" lengthAdjust="spacingAndGlyphs">  </text>)html"
        u8R"html(<text x="170" y="60" style="text-decoration:underline" rotate="30">  </text>)html"
        u8R"html(<text x="10" y="110" style="text-decoration:underline;)html"
        u8R"html(text-underline-position:under"> <tspan font-size="40"> </tspan></text>)html"
        u8R"html(<text x="100" y="110" style="text-decoration:underline" stroke="#c35" )html"
        u8R"html(stroke-width="2"> <tspan> </tspan> </text><text x="190" y="110" )html"
        u8R"html(style="text-decoration:underline;text-decoration-thickness:auto!important"> <tspan )html"
        u8R"html(font-size="40"> </tspan></text></g></g></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee"><g fill="#238">)html"
        u8R"html(<path d="M10 11h40v4h-40zM10 19h40v4h-40z" /><path d="M70 11h8v4h-8zM86 )html"
        u8R"html(11h8v4h-8zM102 11h8v4h-8z" /><ellipse cx="132" cy="13" rx="2" ry="2"/>)html"
        u8R"html(<ellipse cx="140" cy="13" rx="2" ry="2"/><ellipse cx="148" cy="13" rx="2" ry="2"/>)html"
        u8R"html(<ellipse cx="156" cy="13" rx="2" ry="2"/><ellipse cx="164" cy="13" rx="2" ry="2"/>)html"
        u8R"html(<path d="M190 19h40v4h-40z" /><path d="M210 -8.75h20v4h-20z" />)html"
        u8R"html(<path d="M10 61h20v4h-20zM50 61h20v4h-20z" /><path d="M90 61h60v4h-60z" />)html"
        u8R"html(<g transform="rotate(30 170 60)"><path d="M170 61h20v4h-20z" /></g>)html"
        u8R"html(<g transform="rotate(30 190 60)"><path d="M190 61h20v4h-20z" /></g>)html"
        u8R"html(<path d="M10 119h60v4H10z" /><path d="M100 111h60v4h-60z" stroke="#c35" )html"
        u8R"html(stroke-width="2"/><path d="M190 111h60v1.25h-60z" /></g></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: SVG text's shadows", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-shadows",
      {{u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="10" y="30" fill="#238" )html"
        u8R"html(style="text-shadow:5px 8px #c35">XX</text><text x="70" y="30" fill="#238" )html"
        u8R"html(stroke="#3a6" stroke-width="4" style="text-shadow:8px 8px rgb(200 50 )html"
        u8R"html(80/.5)">X</text><text x="120" y="30" fill="#238" text-decoration="underline" )html"
        u8R"html(style="text-shadow:30px 0 #c35">X</text><text x="190" y="30" fill="#238" )html"
        u8R"html(style="text-shadow:4px 4px #c35,8px 8px #3a6">X</text>)html"
        u8R"html(<text x="230" y="30" fill="none" style="text-shadow:4px 4px #c35">X</text>)html"
        u8R"html(<text x="10" y="80" fill="#238" fill-opacity=".3" style="text-shadow:25px 0 )html"
        u8R"html(#c35">X</text><text x="70" y="80" fill="transparent" style="text-shadow:5px 5px )html"
        u8R"html(#c35">X</text><text x="120" y="80" fill="#238" color="#fd6" style="text-shadow:0 )html"
        u8R"html(10px">X<tspan style="text-shadow:none">X</tspan>)html"
        u8R"html(<tspan style="text-shadow:0 10px #c35">X</tspan></text>)html"
        u8R"html(<text x="200" y="80" fill="#238" rotate="90" style="text-shadow:25px 0 )html"
        u8R"html(#c35">X</text><text x="10" y="130" fill="#238" style="text-shadow:0 10px )html"
        u8R"html(#c35">X<tspan dx="-10" fill="#fd6">X</tspan></text>)html"
        u8R"html(<g transform="translate(70 100) scale(2 1)"><text y="20" fill="#238" )html"
        u8R"html(style="text-shadow:10px 10px #c35">X</text></g></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M15 22h20v20h-20z M35 22h20v20h-20z" fill="#c35"/>)html"
        u8R"html(<path d="M10 14h20v20h-20z M30 14h20v20h-20z" fill="#238"/><g opacity=".5">)html"
        u8R"html(<path d="M78 22h20v20h-20z" fill="rgb(200 50 80)" stroke="rgb(200 50 80)" )html"
        u8R"html(stroke-width="4"/></g><path d="M70 14h20v20h-20z" fill="#238" stroke="#3a6" )html"
        u8R"html(stroke-width="4"/><path d="M150 14h20v20h-20zM150 31h20v4h-20z" fill="#c35"/>)html"
        u8R"html(<path d="M120 14h20v20h-20zM120 31h20v4h-20z" fill="#238"/>)html"
        u8R"html(<path d="M198 22h20v20h-20z" fill="#3a6"/><path d="M194 18h20v20h-20z" )html"
        u8R"html(fill="#c35"/><path d="M190 14h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M35 64h20v20h-20z" fill="#c35"/><path d="M10 64h20v20h-20z" fill="#238" )html"
        u8R"html(fill-opacity=".3"/><path d="M75 69h20v20h-20z" fill="#c35"/>)html"
        u8R"html(<path d="M120 74h20v20h-20z" fill="#fd6"/><path d="M160 74h20v20h-20z" )html"
        u8R"html(fill="#c35"/><path d="M120 64h20v20h-20z M140 64h20v20h-20z M160 64h20v20h-20z" )html"
        u8R"html(fill="#238"/><path d="M221 80h20v20h-20z" fill="#c35"/>)html"
        u8R"html(<path d="M196 80h20v20h-20z" fill="#238"/><path d="M10 124h30v20H10z" fill="#c35"/>)html"
        u8R"html(<path d="M10 114h20v20h-20z" fill="#238"/><path d="M20 114h20v20h-20z" )html"
        u8R"html(fill="#fd6"/><g transform="translate(70 100) scale(2 1)">)html"
        u8R"html(<path d="M10 14h20v20h-20z" fill="#c35"/><path d="M0 4h20v20h-20z" fill="#238"/>)html"
        u8R"html(</g></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="30" y="60" fill="#238" )html"
        u8R"html(style="text-shadow:5px 5px 6px #c35">XX</text><text x="150" y="60" fill="#238" )html"
        u8R"html(opacity=".5" style="text-shadow:5px 5px 6px #c35">XX</text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M30 44h20v20h-20z M50 44h20v20h-20z" fill="#238" )html"
        u8R"html(style="filter:drop-shadow(5px 5px 3px #c35)"/><g opacity=".5">)html"
        u8R"html(<path d="M150 44h20v20h-20z M170 44h20v20h-20z" fill="#238" )html"
        u8R"html(style="filter:drop-shadow(5px 5px 3px #c35)"/></g></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: SVG text in clip paths and other resources", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-clips",
      {{u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><clipPath id="a">)html"
        u8R"html(<text x="10" y="30" fill="none" stroke="red" stroke-width="9" opacity="0">X<tspan )html"
        u8R"html(visibility="hidden">X</tspan>X<tspan opacity=".5" dx="5">X</tspan></text>)html"
        u8R"html(</clipPath><clipPath id="b"><text x="130" y="30" )html"
        u8R"html(text-decoration="underline">XX</text><path d="M190 20h30v5h-30z"/></clipPath>)html"
        u8R"html(<clipPath id="c"><text x="10" y="80" clip-path="url(#h)">XX</text></clipPath>)html"
        u8R"html(<clipPath id="h"><path d="M20 60h30v15H20z"/></clipPath><clipPath id="d">)html"
        u8R"html(<text x="70" y="80">X<tspan clip-path="url(#i)">X</tspan>X</text></clipPath>)html"
        u8R"html(<clipPath id="i"><path d="M70 60h80v15H70z"/></clipPath>)html"
        u8R"html(<clipPath id="e" clipPathUnits="objectBoundingBox">)html"
        u8R"html(<text transform="scale(.025)" x="0" y="16">XX</text></clipPath><clipPath id="g">)html"
        u8R"html(<use href="#t" x="5"/></clipPath><text id="t" x="200" y="80" fill="none">XX</text>)html"
        u8R"html(<path d="M0 0h120v45H0z" fill="#238" clip-path="url(#a)"/>)html"
        u8R"html(<path d="M120 0h120v45H120z" fill="#c35" clip-path="url(#b)"/>)html"
        u8R"html(<path d="M0 50h60v45H0z" fill="#3a6" clip-path="url(#c)"/>)html"
        u8R"html(<path d="M60 50h80v45H60z" fill="#238" clip-path="url(#d)"/>)html"
        u8R"html(<path d="M10 110h80v40H10z" fill="#c35" clip-path="url(#e)"/>)html"
        u8R"html(<path d="M180 50h90v45h-90z" fill="#3a6" clip-path="url(#g)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 14h20v20h-20zM50 14h20v20h-20zM75 14h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M130 14h20v20h-20z M150 14h20v20h-20zM130 31h40v4h-40zM190 20h30v5h-30z" )html"
        u8R"html(fill="#c35"/><path d="M20 64h30v11H20z" fill="#3a6"/>)html"
        u8R"html(<path d="M70 64h20v20h-20zM110 64h20v20h-20zM90 64h20v11H90z" fill="#238"/>)html"
        u8R"html(<path d="M10 110h80v20H10z" fill="#c35"/><path d="M205 64h20v20h-20z M225 )html"
        u8R"html(64h20v20h-20z" fill="#3a6"/></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><mask id="m">)html"
        u8R"html(<text x="10" y="30" fill="#fff">XX</text></mask>)html"
        u8R"html(<path d="M0 0h60v45H0z" fill="#238" mask="url(#m)"/>)html"
        u8R"html(<pattern id="p" width="30" height="30" patternUnits="userSpaceOnUse">)html"
        u8R"html(<text y="16" fill="#c35">X</text></pattern><path d="M90 0h60v60H90z" )html"
        u8R"html(fill="url(#p)"/><marker id="k" markerWidth="20" markerHeight="20" )html"
        u8R"html(markerUnits="userSpaceOnUse"><text y="16" fill="#3a6">X</text></marker>)html"
        u8R"html(<path d="M170 10h50" marker-start="url(#k)" marker-end="url(#k)"/>)html"
        u8R"html(<g transform="translate(10 60)"><text id="t" y="16" fill="#238">X</text></g>)html"
        u8R"html(<use href="#t" x="60" y="60"/><filter id="f" x="0" y="0" width="1" height="1">)html"
        u8R"html(<feImage href="#t"/></filter><path d="M100 60h40v40h-40z" fill="red" )html"
        u8R"html(filter="url(#f)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 14h20v20h-20z M30 14h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M90 0h20v20H90zM120 0h20v20h-20zM90 30h20v20H90zM120 30h20v20h-20z" )html"
        u8R"html(fill="#c35"/><path d="M170 10h20v20h-20zM220 10h20v20h-20z" fill="#3a6"/>)html"
        u8R"html(<path d="M10 60h20v20H10zM60 60h20v20H60zM100 60h20v20h-20z" fill="#238"/></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: SVG text's outlines, boxes and first letters", "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    // The reference's wave is stroked as a curve, not drawn in short lines.
    CheckScenesPaintLike(
      "svg-text-boxes",
      {{u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="10" y="26" fill="#fd6" )html"
        u8R"html(style="outline:2px solid #c35">XX</text><text x="80" y="26" fill="#fd6">X<tspan )html"
        u8R"html(style="outline:2px solid #238">X</tspan>X</text><g style="outline:2px solid #3a6">)html"
        u8R"html(<text x="170" y="26" fill="#fd6">XX</text></g><text x="10" y="76" fill="#238" )html"
        u8R"html(stroke="#c35" stroke-width="8" style="clip-path:inset(0 0 0 50%) )html"
        u8R"html(stroke-box">XX</text><text x="80" y="76" fill="#238">)html"
        u8R"html(<tspan stroke="#c35" stroke-width="8">X</tspan>)html"
        u8R"html(<tspan style="clip-path:inset(0 0 0 50%) stroke-box">X</tspan>X</text>)html"
        u8R"html(<text x="170" y="76" fill="#238" transform="rotate(90)" )html"
        u8R"html(style="transform-box:stroke-box;transform-origin:0 0" stroke="#c35" )html"
        u8R"html(stroke-width="8">X</text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 10h20v20h-20z M30 10h20v20h-20z" fill="#fd6"/>)html"
        u8R"html(<path d="M9 9h42v22h-42z" fill="none" stroke="#c35" stroke-width="2"/>)html"
        u8R"html(<path d="M80 10h20v20h-20z M100 10h20v20h-20z M120 10h20v20h-20z" fill="#fd6"/>)html"
        u8R"html(<path d="M99 9h22v22h-22z" fill="none" stroke="#238" stroke-width="2"/>)html"
        u8R"html(<path d="M170 10h20v20h-20z M190 10h20v20h-20z" fill="#fd6"/>)html"
        u8R"html(<path d="M169 9h42v22h-42z" fill="none" stroke="#3a6" stroke-width="2"/>)html"
        u8R"html(<g transform="translate(0 0)"><clipPath id="r"><path d="M30 0h40v180H30z"/>)html"
        u8R"html(</clipPath><path d="M10 60h20v20h-20z M30 60h20v20h-20z" clip-path="url(#r)" )html"
        u8R"html(fill="#238" stroke="#c35" stroke-width="8"/></g>)html"
        u8R"html(<path d="M80 60h20v20h-20z" fill="#238" stroke="#c35" stroke-width="8"/>)html"
        u8R"html(<path d="M108 60h32v20h-32z" fill="#238"/><path d="M142 60h20v20h-20z" fill="#238" )html"
        u8R"html(stroke="#c35" stroke-width="8"/></svg>)html"},
       {u8R"html(<style>text{font:20px 'Ahem CFF';}text,tspan,g{text-decoration-thickness:4px!importa)html"
        u8R"html(nt}</style><svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<text x="10" y="16" fill="#238" text-decoration="underline">X  X </text>)html"
        u8R"html(<text x="10" y="30" fill="#c35" style="text-decoration:underline wavy">    </text>)html"
        u8R"html(<linearGradient id="g"><stop stop-color="red"/><stop offset="1" stop-color="blue"/>)html"
        u8R"html(</linearGradient><text x="130" y="30" fill="url(#g)" )html"
        u8R"html(text-decoration="line-through">  <tspan fill="none">  </tspan></text>)html"
        u8R"html(<text x="30" y="60" fill="#238" style="writing-mode:vertical-rl" )html"
        u8R"html(text-decoration="line-through">  </text><style>.l::first-letter{fill:#c35;)html"
        u8R"html(font-size:40px}.n::first-line{fill:#3a6}</style>)html"
        u8R"html(<text class="l" x="60" y="92" fill="#238">XX</text>)html"
        u8R"html(<text class="n" x="140" y="76" fill="#238">XX</text>)html"
        u8R"html(<text x="220" y="60" fill="#238" style="writing-mode:vertical-rl;)html"
        u8R"html(text-combine-upright:all">XX</text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 0h20v20h-20zM70 0h20v20h-20zM34 17h32v4H34zM94 17h16v4H94z" )html"
        u8R"html(fill="#238"/><path d="M10 32c4.44444 1.875 4.44444 -1.875 8.88889 0c4.44444 1.875 )html"
        u8R"html(4.44444 -1.875 8.88889 0c4.44444 1.875 4.44444 -1.875 8.88889 0c4.44444 1.875 )html"
        u8R"html(4.44444 -1.875 8.88889 0c4.44444 1.875 4.44444 -1.875 8.88889 0c4.44444 1.875 )html"
        u8R"html(4.44444 -1.875 8.88889 0c4.44444 1.875 4.44444 -1.875 8.88889 0c4.44444 1.875 )html"
        u8R"html(4.44444 -1.875 8.88889 0c4.44444 1.875 4.44444 -1.875 8.88889 0" fill="none" )html"
        u8R"html(stroke="#c35" stroke-width="4"/><linearGradient id="g"><stop stop-color="red"/>)html"
        u8R"html(<stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<path d="M130 23.2917h80v4h-80z" fill="url(#g)"/>)html"
        u8R"html(<path d="M26.7083 60h4v40h-4z" fill="#238"/><path d="M60 60h40v40H60z" )html"
        u8R"html(fill="#c35"/><path d="M100 76h20v20h-20z" fill="#238"/>)html"
        u8R"html(<path d="M140 60h20v20h-20z M160 60h20v20h-20z" fill="#3a6"/>)html"
        u8R"html(<path d="M210 60h20v20h-20z" fill="#238"/></svg>)html"}},
      2 * SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: wrapped SVG text is clipped where it overflows",
            "[FragmentPainting][svg:TextOverflowProperty]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "svg-text-overflow",
      {{u8R"html(<style>text{font:20px 'Ahem CFF';text-decoration-skip-ink:none}text,tspan,g{text-dec)html"
        u8R"html(oration-thickness:4px!important}</style><svg width="280" height="180" )html"
        u8R"html(style="display:block;background:#eee"><text x="10" y="26" fill="#238" )html"
        u8R"html(style="inline-size:50px;" >XXXX</text><text x="110" y="26" fill="#238" )html"
        u8R"html(style="inline-size:50px;" text-anchor="middle">XXXX</text>)html"
        u8R"html(<text x="210" y="26" fill="#238" style="inline-size:50px;)html"
        u8R"html(" text-anchor="end">XXXX</text><text x="10" y="76" fill="#238" )html"
        u8R"html(style="inline-size:50px;text-shadow:0 5px #c35" stroke="#c35" stroke-width="6">XXXX )html"
        u8R"html(X</text><text x="100" y="76" fill="#238" style="inline-size:50px;)html"
        u8R"html(" text-decoration="underline">XX XXX</text><text x="220" y="76" fill="#238" )html"
        u8R"html(style="inline-size:50px;direction:rtl" >XXXX</text>)html"
        u8R"html(<text x="20" y="110" fill="#238" style="inline-size:50px;)html"
        u8R"html(writing-mode:vertical-rl" >XXXX</text><text x="60" y="120" fill="#238" )html"
        u8R"html(style="inline-size:50px;" >X<tspan opacity=".5">XXX</tspan></text></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 10h50v20H10zM85 10h50v20H85zM160 10h50v20h-50z" fill="#238"/>)html"
        u8R"html(<clipPath id="z"><path d="M10 0h50v180H10z"/></clipPath><g clip-path="url(#z)">)html"
        u8R"html(<path d="M10 65h20v20h-20z M30 65h20v20h-20z M50 65h20v20h-20z M70 65h20v20h-20z" )html"
        u8R"html(fill="#c35" stroke="#c35" stroke-width="6"/><path d="M10 60h20v20h-20z M30 )html"
        u8R"html(60h20v20h-20z M50 60h20v20h-20z M70 60h20v20h-20z" fill="#238" stroke="#c35" )html"
        u8R"html(stroke-width="6"/></g><path d="M10 85h20v20h-20z" fill="#c35" stroke="#c35" )html"
        u8R"html(stroke-width="6"/><path d="M10 80h20v20h-20z" fill="#238" stroke="#c35" )html"
        u8R"html(stroke-width="6"/><path d="M100 77h40v4h-40zM100 60h20v20h-20z M120 )html"
        u8R"html(60h20v20h-20zM100 80h50v20h-50zM100 97h50v4h-50z" fill="#238"/>)html"
        u8R"html(<path d="M170 60h50v20h-50z" fill="#238"/><path d="M10 110h20v50H10z" fill="#238"/>)html"
        u8R"html(<path d="M60 104h20v20H60z" fill="#238"/><path d="M80 104h30v20H80z" fill="#238" )html"
        u8R"html(opacity=".5"/></svg>)html"}},
      SVGTextTolerance);
  }

  TEST_CASE("FragmentPainting: SVG text's highlights", "[FragmentPainting][css-pseudo-4:highlight-pseudos]")
  {
    REQUIRE(AddSquareFont());
    auto scene = [](utf8_stringview style, utf8_stringview content)
    {
      return utf8_string(u8"<!DOCTYPE html><style>body{margin:0}text{font:20px 'Ahem CFF';")
             + u8"text-decoration-skip-ink:none}" + utf8_string(style)
             + u8"</style><svg width='280' height='160' style='display:block;background:#eee'>"
             + utf8_string(content) + u8"</svg>";
    };
    auto textOf = [](web::Document &document, utf8_stringview id) -> web::Node &
    {
      return *document.GetElementById(utf8_string(id))->FirstChild();
    };

    SECTION("the selection goes behind the cells it covers, and changes their paint, as in the render tree")
    {
      auto [actual, expected] = PaintFragmentsAndRenderTree(
        scene(u8"::selection{fill:#c35;stroke:#238;background:#fd6}",
              u8"<text x='10' y='26' fill='#3a6' id='a'>XpX<tspan fill='none' dx='10'>XX</tspan></text>"
              u8"<text x='10' y='66' dx='0 20 20 20'>pp<tspan id='c'>pp</tspan></text>"),
        {},
        [&](web::Document &document)
        {
          document.Selection().MoveTo(
            web::CreateContainerOffsetPosition(ShareRefPtr(&textOf(document, u8"a")), 1),
            web::CreateContainerOffsetPosition(ShareRefPtr(&textOf(document, u8"c")), 1),
            web::Affinity::Downstream);
          document.Selection().UpdateAppearance();
        });
      CheckSceneIs("svg-text-selection", 0, actual, expected, SVGTextTolerance);
    }

    SECTION("custom highlights are over each other by priority, with their lines and shadows")
    {
      auto highlighted = PaintFragmentsAndRenderTree(
        scene(u8"::highlight(under){background-color:#fd6;fill:#c35;text-decoration:underline 4px}"
              u8"::highlight(over){background-color:rgb(0 0 255/.5);text-shadow:0 30px #3a6}",
              u8"<text x='10' y='26' fill='#238' id='a'>XppXp</text>"),
        {},
        [&](web::Document &document)
        {
          auto &text = textOf(document, u8"a");
          auto highlight = [&](const char8 *name, uint32 start, uint32 end, int32 priority)
          {
            auto init = web::dom::StaticRangeInit::Create({ShareRef(text), start}, {ShareRef(text), end});
            REQUIRE_FALSE(init.HasException());
            auto made = web::Highlight::Create(
              {Ref<web::dom::AbstractRange>(CreateRef<web::dom::StaticRange>(init.ReleaseValue()))});
            made->SetPriority(priority);
            document.GetHighlightRegistry().Set(name, krys::move(made));
          };
          highlight(u8"over", 2, 5, 1);
          highlight(u8"under", 1, 3, 0);
          document.UpdateHighlightPositions();
        });
      // The one on top paints what they're both over, but both decorate it.
      auto reference = PaintFragmentsAndRenderTree(scene(
        u8"", u8"<path d='M30 10h40v20H30z' fill='#fd6'/><path d='M50 10h60v20H50z' fill='rgb(0 0 255/.5)'/>"
              u8"<path d='M50 56h20v5H50zM70 40h20v20H70zM90 56h20v4H90z' fill='#3a6'/>"
              u8"<path d='M30 27h40v4H30z' fill='#c35'/>"
              u8"<path d='M10 10h20v20H10zM50 26h20v4H50zM70 10h20v20H70zM90 26h20v4H90z' fill='#238'/>"
              u8"<path d='M30 26h20v4H30z' fill='#c35'/>"));
      CheckSceneIs("svg-text-highlights", 0, highlighted.first, reference.second, SVGTextTolerance);
    }
  }

  TEST_CASE("FragmentPainting: context-fill and context-stroke in what a use element draws",
            "[FragmentPainting][svg:SpecifyingPaint]")
  {
    CheckScenesPaintLike(
      "svg-use-context-paint",
      {{u8R"html(<svg width="280" height="180" style="display:block;background:#eee"><defs>)html"
        u8R"html(<linearGradient id="g"><stop stop-color="red"/><stop offset="1" stop-color="blue"/>)html"
        u8R"html(</linearGradient><rect id="a" width="40" height="40" fill="context-stroke" )html"
        u8R"html(stroke="context-fill" stroke-width="4"/><use id="b" href="#a" fill="context-stroke" )html"
        u8R"html(stroke="#3a6"/><g id="c" color="green"><rect width="30" height="30" )html"
        u8R"html(fill="context-fill"/></g><g id="d"><rect width="40" height="20" )html"
        u8R"html(fill="context-fill"/><g transform="translate(60) scale(2)">)html"
        u8R"html(<rect width="20" height="10" fill="context-fill"/></g></g></defs>)html"
        u8R"html(<use href="#a" x="10" y="10" fill="#238" stroke="#c35"/>)html"
        u8R"html(<use href="#b" x="70" y="10" fill="#238" stroke="#c35"/>)html"
        u8R"html(<use href="#c" x="130" y="10" color="#c35" fill="currentcolor"/>)html"
        u8R"html(<rect x="190" y="10" width="40" height="40" fill="context-fill" )html"
        u8R"html(stroke="context-stroke"/><use href="#d" x="10" y="80" fill="url(#g)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<linearGradient id="g" gradientUnits="userSpaceOnUse" x1="10" x2="110">)html"
        u8R"html(<stop stop-color="red"/><stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<rect x="10" y="10" width="40" height="40" fill="#c35" stroke="#238" )html"
        u8R"html(stroke-width="4"/><rect x="70" y="10" width="40" height="40" fill="#3a6" )html"
        u8R"html(stroke="#c35" stroke-width="4"/><rect x="130" y="10" width="30" height="30" )html"
        u8R"html(fill="green"/><path d="M10 80h40v20H10zM70 80h40v20H70z" fill="url(#g)"/></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG markers take the paint and stroke width of what they're on",
            "[FragmentPainting][svg:MarkerElement]")
  {
    CheckScenesPaintLike(
      "svg-marker-context",
      {{u8R"html(<svg width="280" height="180" style="display:block;background:#eee"><defs>)html"
        u8R"html(<linearGradient id="g" gradientUnits="userSpaceOnUse" x1="0" x2="200">)html"
        u8R"html(<stop stop-color="red"/><stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<marker id="m" markerUnits="userSpaceOnUse" markerWidth="20" markerHeight="20" )html"
        u8R"html(refX="10" refY="10" orient="auto"><rect width="20" height="10" )html"
        u8R"html(fill="context-fill"/><rect y="10" width="20" height="10" fill="context-stroke"/>)html"
        u8R"html(</marker></defs><path d="M20 40H120V100" fill="url(#g)" fill-opacity=".5" )html"
        u8R"html(stroke="#3a6" stroke-width="2" marker-end="url(#m)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<linearGradient id="g" gradientUnits="userSpaceOnUse" x1="0" x2="200">)html"
        u8R"html(<stop stop-color="red"/><stop offset="1" stop-color="blue"/></linearGradient>)html"
        u8R"html(<path d="M20 40H120V100" fill="url(#g)" fill-opacity=".5" stroke="#3a6" )html"
        u8R"html(stroke-width="2"/><path d="M120 90h10v20h-10z" fill="url(#g)"/>)html"
        u8R"html(<path d="M110 90h10v20h-10z" fill="#3a6"/></svg>)html"},
       {u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<marker id="m" refY="5" orient="0" markerWidth="10" markerHeight="10">)html"
        u8R"html(<rect width="10" height="10" fill="#238"/></marker>)html"
        u8R"html(<path d="M1 5h1" vector-effect="non-scaling-stroke" stroke="none" stroke-width="5" )html"
        u8R"html(marker-start="url(#m)" transform="scale(10)"/><path d="M10 60h10" stroke="none" )html"
        u8R"html(stroke-width="5" marker-start="url(#m)"/></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M10 25h50v50H10zM10 35h50v50H10z" fill="#238"/></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: an inner svg element is transformed with its viewport",
            "[FragmentPainting][svg:TransformProperty]")
  {
    CheckScenesPaintLike(
      "svg-inner-transform",
      {{u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<svg x="20" y="10" width="40" height="30" viewBox="0 0 20 15" )html"
        u8R"html(transform="translate(50 20) scale(2)"><rect width="30" height="15" fill="#238"/>)html"
        u8R"html(</svg><svg x="200" y="100" width="40" height="20" style="transform:rotate(90deg);)html"
        u8R"html(transform-box:fill-box;transform-origin:center">)html"
        u8R"html(<rect width="40" height="20" fill="#c35"/></svg>)html"
        u8R"html(<svg transform="scale(.5)" overflow="visible"><path d="M20 240h40" stroke="#3a6" )html"
        u8R"html(stroke-width="10" vector-effect="non-scaling-stroke"/></svg></svg>)html",
        u8R"html(<svg width="280" height="180" style="display:block;background:#eee">)html"
        u8R"html(<path d="M90 40h80v60H90z" fill="#238"/><path d="M210 90h20v40h-20z" fill="#c35"/>)html"
        u8R"html(<path d="M10 115h20v10H10z" fill="#3a6"/></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG text's line decorations over moved, raised and right-to-left text",
            "[FragmentPainting][svg:text]")
  {
    CheckSVGScenesPaintLike(
      "svg-text-line-parts",
      {{u8R"html(<text x=10 y=26 fill=#238 text-decoration='underline dashed' )html"
        u8R"html(style='text-underline-position:under'><tspan fill=none>XX<tspan dy=2>XXX</tspan>)html"
        u8R"html(<tspan dx=20>XX</tspan></tspan></text>)html",
        u8R"html(<path d='M10 31h8v4h-8zM26 31h8v4h-8zM42 31h8v4h-8zM58 33h8v4h-8zM74 33h8v4h-8zM90 )html"
        u8R"html(33h8v4h-8zM106 33h4v4h-4zM130 33h8v4h-8zM146 33h8v4h-8zM162 33h8v4h-8z' fill=#238 )html"
        u8R"html(/>)html"},
       {u8R"html(<text x=110 y=26 fill=#c35 text-decoration='underline dashed' style='direction:rtl;)html"
        u8R"html(unicode-bidi:bidi-override;text-underline-position:under'>XX<tspan )html"
        u8R"html(fill=#238>X</tspan>X</text>)html",
        u8R"html(<path d='M30 31h8v4h-8zM46 31h8v4h-8zM62 31h8v4h-8zM78 31h8v4h-8zM94 31h8v4h-8zM30 )html"
        u8R"html(10h20v20H30zM70 10h40v20H70z' fill=#c35 /><path d='M50 10h20v20H50z' fill=#238 />)html"},
       {u8R"html(<g transform='scale(4) translate(0 -10)'><text y=26 fill=#238 )html"
        u8R"html(text-decoration='underline dashed' style='text-decoration-thickness:.5px'>)html"
        u8R"html(<tspan fill=none>XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX)html"
        u8R"html(XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX</tspan></text></g>)html",
        u8R"html(<path d='M0 68h280v2H0z' fill=#238 />)html"},
       {u8R"html(<text x=10 y=26 fill=red text-decoration=underline>)html"
        u8R"html(<tspan fill=blue text-decoration=underline>XX</tspan>XX</text>)html",
        u8R"html(<path d='M10 10h40v21H10z' fill=blue /><path d='M50 10h40v21H50z' fill=red />)html"},
       {u8R"html(<text x=10 y=26 fill=#c35 text-decoration=line-through )html"
        u8R"html(style='text-decoration-skip-ink:auto'>X<tspan fill=#238>XX</tspan></text>)html",
        u8R"html(<path d='M10 10h20v20H10z' fill=#c35 /><path d='M30 10h40v20H30z' fill=#238 />)html"
        u8R"html(<path d='M30 19.31h40v4H30z' fill=#c35 />)html"},
       {u8R"html(<text x=60 y=10 fill=#c35 text-decoration=overline style='writing-mode:vertical-rl;)html"
        u8R"html(text-decoration-skip-ink:auto'>X<tspan fill=#238>XpX</tspan></text>)html",
        u8R"html(<path d='M69.75 10h4v80h-4zM50 10h20v20H50z' fill=#c35 />)html"
        u8R"html(<path d='M50 30h20v20H50zM50 50h4v20h-4zM50 70h20v20H50z' fill=#238 />)html"},
       {u8R"html(<text x=10 y=26 fill=#c35 text-decoration=underline )html"
        u8R"html(style='text-underline-position:under'>X<tspan fill=#238 )html"
        u8R"html(baseline-shift=-10>X</tspan>X</text>)html",
        u8R"html(<path d='M10 10h20v20H10zM50 10h20v20H50zM10 41h60v4H10z' fill=#c35 />)html"
        u8R"html(<path d='M30 20h20v20H30z' fill=#238 />)html"}});
  }

  TEST_CASE("FragmentPainting: SVG text next to other text that's painted another way",
            "[FragmentPainting][svg:text]")
  {
    CheckSVGScenesPaintLike(
      "svg-text-paints",
      {{u8R"html(<text x=10 y=26 fill=#238 stroke=red vector-effect=non-scaling-stroke )html"
        u8R"html(transform='scale(0 1)'>XX</text>)html",
        u8R"html()html"},
       {u8R"html(<text x=10 y=26 fill=#238 fill-opacity=.5>XX<tspan fill-opacity=1>XX</tspan></text>)html",
        u8R"html(<path d='M10 10h40v20H10z' fill=#238 fill-opacity=.5 />)html"
        u8R"html(<path d='M50 10h40v20H50z' fill=#238 />)html"},
       {u8R"html(<text x=10 y=26 fill=currentcolor color=#238>XX<tspan color=#c35>XX</tspan></text>)html",
        u8R"html(<path d='M10 10h40v20H10z' fill=#238 /><path d='M50 10h40v20H50z' fill=#c35 />)html"},
       {u8R"html(<text x=10 y=26 fill=none stroke=#238 stroke-width=6 stroke-opacity=.5>XX<tspan )html"
        u8R"html(stroke-opacity=1>XX</tspan></text>)html",
        u8R"html(<path d='M10 10h20v20H10zM30 10h20v20H30z' fill=none stroke=#238 stroke-width=6 )html"
        u8R"html(stroke-opacity=.5 /><path d='M50 10h20v20H50zM70 10h20v20H70z' fill=none )html"
        u8R"html(stroke=#238 stroke-width=6 />)html"},
       {u8R"html(<text x=10 y=26 fill=none stroke=#238 stroke-width=4 stroke-opacity=.3 )html"
        u8R"html(style='text-shadow:0 50px #c35'>XX</text>)html",
        u8R"html(<path d='M10 60h20v20H10zM30 60h20v20H30z' fill=none stroke=#c35 stroke-width=4 />)html"
        u8R"html(<path d='M10 10h20v20H10zM30 10h20v20H30z' fill=none stroke=#238 stroke-width=4 )html"
        u8R"html(stroke-opacity=.3 />)html"},
       {u8R"html(<text x=10 y=26 fill=#238>X<tspan style='isolation:isolate'>X<tspan )html"
        u8R"html(style='outline:4px solid rgb(204 51 85/.5)'>X</tspan></tspan>X</text>)html",
        u8R"html(<path d='M10 10h60v20H10z' fill=#238 /><path d='M48 8h24v24H48z' fill=none )html"
        u8R"html(stroke='rgb(204 51 85/.5)' stroke-width=4 /><path d='M70 10h20v20H70z' fill=#238 />)html"},
       {u8R"html(<g opacity=.5><text x=30 y=46 fill=#238>X<tspan style='outline:6px solid #c35;)html"
        u8R"html(outline-offset:4px'>X</tspan></text></g>)html",
        u8R"html(<g opacity=.5><path d='M30 30h40v20H30z' fill=#238 />)html"
        u8R"html(<path d='M43 23h34v34H43z' fill=none stroke=#c35 stroke-width=6 /></g>)html"},
       {u8R"html(<g style='outline:4px solid #c35'><text x=30 y=46 fill=#238 )html"
        u8R"html(style='inline-size:50px'>XXXX</text></g>)html",
        u8R"html(<path d='M30 30h50v20H30z' fill=#238 /><path d='M28 28h54v24H28z' fill=none )html"
        u8R"html(stroke=#c35 stroke-width=4 />)html"}});
  }

  TEST_CASE("FragmentPainting: SVG shapes' rarer strokes, patterns, images and outlines",
            "[FragmentPainting][SVG]")
  {
    CheckSVGScenesPaintLike(
      "svg-rarer-shapes",
      {{u8R"html(<linearGradient id=g gradientUnits=userSpaceOnUse x2=120><stop stop-color=red />)html"
        u8R"html(<stop offset=1 stop-color=blue /></linearGradient>)html"
        u8R"html(<path d='M100 40h0' stroke=url(#g) stroke-width=40 stroke-linecap=square />)html",
        u8R"html(<linearGradient id=g gradientUnits=userSpaceOnUse x2=120><stop stop-color=red />)html"
        u8R"html(<stop offset=1 stop-color=blue /></linearGradient>)html"
        u8R"html(<path d='M80 20h40v40H80z' fill=url(#g) />)html"},
       {u8R"html(<pattern id=t width=10 height=10 patternUnits=userSpaceOnUse>)html"
        u8R"html(<rect width=5 height=10 fill=#c35 /></pattern>)html"
        u8R"html(<path d='M100 40h0' stroke=url(#t) stroke-width=40 stroke-linecap=square />)html",
        u8R"html(<pattern id=t width=10 height=10 patternUnits=userSpaceOnUse>)html"
        u8R"html(<rect width=5 height=10 fill=#c35 /></pattern>)html"
        u8R"html(<path d='M80 20h40v40H80z' fill=url(#t) />)html"},
       {u8R"html(<rect x=10 y=10 width=40 height=40 fill=none stroke=red stroke-width=0 />)html"
        u8R"html(<circle cx=90 cy=30 r=20 fill=none stroke=red stroke-width=0 />)html"
        u8R"html(<path d='M130 10h40v40M200 30h0' fill=none stroke=red stroke-width=0 )html"
        u8R"html(stroke-linecap=round />)html",
        u8R"html()html"},
       {u8R"html(<path d='M40 40L100 100' stroke=#238 stroke-width=30 stroke-linecap=square )html"
        u8R"html(stroke-linejoin=round opacity=.5 />)html",
        u8R"html(<path d='M40 40L100 100' stroke=#238 stroke-width=30 stroke-linecap=square )html"
        u8R"html(stroke-opacity=.5 />)html"},
       {u8R"html(<path d='M10 10h30v20' fill=none stroke=#238 stroke-width=16 )html"
        u8R"html(vector-effect=non-scaling-stroke transform=scale(3) opacity=.5 />)html"
        u8R"html(<path d='M400 100h200v200' fill=none stroke=#c35 stroke-width=16 )html"
        u8R"html(vector-effect=non-scaling-stroke transform=scale(.3) opacity=.5 />)html",
        u8R"html(<path d='M30 30h90v60' fill=none stroke=#238 stroke-width=16 stroke-opacity=.5 />)html"
        u8R"html(<path d='M120 30h60v60' fill=none stroke=#c35 stroke-width=16 stroke-opacity=.5 />)html"},
       {u8R"html(<rect x=20 y=20 width=40 height=40 fill=#238 visibility=hidden style='outline:4px )html"
        u8R"html(solid red' /><g visibility=hidden style='outline:4px solid red'>)html"
        u8R"html(<rect x=100 y=20 width=40 height=40 fill=#238 visibility=visible /></g>)html",
        u8R"html(<path d='M100 20h40v40h-40z' fill=#238 />)html"},
       {u8R"html(<defs><pattern id=t width=20 height=20 patternUnits=userSpaceOnUse>)html"
        u8R"html(<rect width=10 height=20 fill=context-fill /><rect x=10 width=5 height=20 )html"
        u8R"html(fill=#c35 /></pattern><rect id=r width=80 height=60 fill=url(#t) /></defs>)html"
        u8R"html(<use href=#r x=20 y=20 fill=#238 />)html",
        u8R"html(<path d='M30 20h5v60h-5zM50 20h5v60h-5zM70 20h5v60h-5zM90 20h5v60h-5z' fill=#c35 />)html"},
       {u8R"html(<image href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' )html"
        u8R"html(width='40' height='20'%3E%3Crect width='40' height='20' )html"
        u8R"html(fill='%23238'/%3E%3C/svg%3E" x=10.5 y=10 width=30.5 height=60 )html"
        u8R"html(preserveAspectRatio="xMidYMid slice" /><image href="data:image/svg+xml,%3Csvg )html"
        u8R"html(xmlns='http://www.w3.org/2000/svg' width='40' height='20'%3E%3Crect width='40' )html"
        u8R"html(height='20' fill='%23238'/%3E%3C/svg%3E" x=80 y=10.3 width=60 height=20.4 )html"
        u8R"html(preserveAspectRatio="xMidYMid slice" />)html",
        u8R"html(<rect x=10.5 y=10 width=30.5 height=60 fill=#238 />)html"
        u8R"html(<rect x=80 y=10.3 width=60 height=20.4 fill=#238 />)html"}});
  }

  TEST_CASE("FragmentPainting: SVG clip paths, masks and filters of more than one part",
            "[FragmentPainting][SVG]")
  {
    CheckSVGScenesPaintLike(
      "svg-effect-parts",
      {{u8R"html(<clipPath id=c clipPathUnits=objectBoundingBox><rect width=.5 height=1 />)html"
        u8R"html(</clipPath><path d='M10 30h100' stroke=#238 stroke-width=20 clip-path=url(#c) />)html"
        u8R"html(<path d='M150 10v60' stroke=#c35 stroke-width=20 clip-path=url(#c) />)html",
        u8R"html(<path d='M10 20h100v20H10z' fill=#238 /><path d='M140 10h20v60h-20z' fill=#c35 />)html"},
       {u8R"html(<clipPath id=c><path d='M10 10h100v100H10zM40 40h40v40H40z' clip-rule=evenodd />)html"
        u8R"html(<path d='M130 10h30v30h-30z' /></clipPath><path d='M0 0h280v160H0z' fill=#238 )html"
        u8R"html(clip-path=url(#c) />)html",
        u8R"html(<path d='M10 10h100v100H10zM40 40v40h40V40zM130 10h30v30h-30z' fill=#238 />)html"},
       {u8R"html(<defs><rect id=r width=60 height=60 /></defs><clipPath id=c>)html"
        u8R"html(<use href=#r x=10 y=10 style='clip-path:inset(0 30px 0 0)' />)html"
        u8R"html(<path d='M100 10h30v30h-30z' /></clipPath><path d='M0 0h280v160H0z' fill=#238 )html"
        u8R"html(clip-path=url(#c) />)html",
        u8R"html(<path d='M10 10h30v60H10zM100 10h30v30h-30z' fill=#238 />)html"},
       {u8R"html(<mask id=m maskUnits=userSpaceOnUse x=0 width=40 height=100>)html"
        u8R"html(<path d='M0 0h200v100H0z' fill=#fff /></mask><mask id=n maskUnits=userSpaceOnUse )html"
        u8R"html(x=80 width=40 height=100><path d='M0 0h200v100H0z' fill=#fff /></mask>)html"
        u8R"html(<path d='M0 0h200v80H0z' fill=#238 style='mask:url(#m),url(#n)' />)html",
        u8R"html(<path d='M0 0h40v80H0zM80 0h40v80H80z' fill=#238 />)html"},
       {u8R"html(<defs><rect id=r x=10.4 y=10.4 width=40.3 height=30.3 fill=#238 /></defs>)html"
        u8R"html(<filter id=f filterUnits=userSpaceOnUse x=-20 y=-10 width=280 height=160>)html"
        u8R"html(<feImage href=#r /></filter><path d='M0 0h100v100H0z' filter=url(#f) />)html",
        u8R"html(<rect x=-9.6 y=.4 width=40.3 height=30.3 fill=#238 />)html"},
       {u8R"html(<filter id=u filterUnits=userSpaceOnUse x=0 y=0 width=280 height=160>)html"
        u8R"html(<feOffset dy=30 /></filter><filter id=b><feFlood flood-color=red /></filter>)html"
        u8R"html(<path d='M10 20h100' stroke=#238 stroke-width=10 style='filter:url(#u) url(#b)' />)html",
        u8R"html(<path d='M10 45h100v10H10z' fill=#238 />)html"}});
  }

  TEST_CASE("FragmentPainting: selected SVG text keeps what the selection doesn't change",
            "[FragmentPainting][css-pseudo-4:highlight-pseudos]")
  {
    REQUIRE(AddSquareFont());

    struct Scene
    {
      utf8_stringview Style;
      utf8_stringview Content;
      uint32 SelectionEnd;
      utf8_stringview Reference;
    };

    size_t index = 0;
    for (const auto &[style, content, selectionEnd, reference] : std::initializer_list<Scene> {
           {u8R"html(::selection{fill:#c35})html",
            u8R"html(<text x=5 y=16 id=a fill=#238 stroke=#3a6 stroke-width=6 )html"
            u8R"html(vector-effect=non-scaling-stroke transform=scale(2)>XXX</text>)html",
            2,
            u8R"html(<path d='M10 0h80v40H10z' fill=#c35 /><path d='M90 0h40v40H90z' fill=#238 />)html"
            u8R"html(<path d='M10 0h40v40H10zM50 0h40v40H50zM90 0h40v40H90z' fill=none stroke=#3a6 )html"
            u8R"html(stroke-width=6 />)html"},
           {u8R"html(::selection{stroke:#c35})html",
            u8R"html(<linearGradient id=g gradientUnits=userSpaceOnUse x2=120><stop stop-color=red />)html"
            u8R"html(<stop offset=1 stop-color=blue /></linearGradient>)html"
            u8R"html(<text x=10 y=26 id=a fill=url(#g) stroke=#3a6 stroke-width=4>XXX</text>)html",
            2,
            u8R"html(<linearGradient id=g gradientUnits=userSpaceOnUse x2=120><stop stop-color=red />)html"
            u8R"html(<stop offset=1 stop-color=blue /></linearGradient>)html"
            u8R"html(<path d='M10 10h60v20H10z' fill=url(#g) /><path d='M10 10h20v20H10zM30 )html"
            u8R"html(10h20v20H30z' fill=none stroke=#c35 stroke-width=4 />)html"
            u8R"html(<path d='M50 10h20v20H50z' fill=none stroke=#3a6 stroke-width=4 />)html"},
           {u8R"html(::selection{fill:#c35})html",
            u8R"html(<linearGradient id=g gradientUnits=userSpaceOnUse x2=120><stop stop-color=red />)html"
            u8R"html(<stop offset=1 stop-color=blue /></linearGradient>)html"
            u8R"html(<text x=10 y=26 id=a fill=#3a6 stroke=url(#g) stroke-width=6>XXX</text>)html",
            2,
            u8R"html(<linearGradient id=g gradientUnits=userSpaceOnUse x2=120><stop stop-color=red />)html"
            u8R"html(<stop offset=1 stop-color=blue /></linearGradient>)html"
            u8R"html(<path d='M10 10h40v20H10z' fill=#c35 /><path d='M50 10h20v20H50z' fill=#3a6 />)html"
            u8R"html(<path d='M10 10h20v20H10zM30 10h20v20H30zM50 10h20v20H50z' fill=none )html"
            u8R"html(stroke=url(#g) stroke-width=6 />)html"},
           {u8R"html(::selection{background:rgb(204 51 85/.5)})html",
            u8R"html(<text x=10 y=26 id=a fill=none dx='0 -10 -10'>XXX</text>)html", 3,
            u8R"html(<path d='M10 10h40v20H10z' fill='rgb(204 51 85/.5)' />)html"},
           {u8R"html(::selection{background:#fd6})html",
            u8R"html(<text x=10 y=26 id=a fill=none style='inline-size:50px'>XXXX</text>)html", 4,
            u8R"html(<path d='M10 10h50v20H10z' fill=#fd6 />)html"},
           {u8R"html(::selection{background:#fd6})html",
            u8R"html(<g opacity=.5><text x=10 y=26 id=a fill=#238>ppp</text></g>)html", 2,
            u8R"html(<g opacity=.5><path d='M10 10h40v20H10z' fill=#fd6 />)html"
            u8R"html(<path d='M10 26h60v4H10z' fill=#238 /></g>)html"},
           {u8R"html(::selection{text-decoration:overline 4px;fill:#c35})html",
            u8R"html(<text x=10 y=26 id=a fill=#238>ppp</text>)html", 2,
            u8R"html(<path d='M10 26h40v4H10z' fill=#c35 /><path d='M50 26h20v4H50z' fill=#238 />)html"}})
    {
      auto [actual, unused] = PaintFragmentsAndRenderTree(
        utf8_string(u8"<!DOCTYPE html>") + SVGScene(content, style), {},
        [&](web::Document &document)
        {
          web::Node &text = *document.GetElementById(u8"a")->FirstChild();
          document.Selection().MoveTo(web::CreateContainerOffsetPosition(ShareRefPtr(&text), 0),
                                      web::CreateContainerOffsetPosition(ShareRefPtr(&text), selectionEnd),
                                      web::Affinity::Downstream);
          document.Selection().UpdateAppearance();
        });
      // The selection's background is a little see-through.
      CheckSceneIs("svg-text-selections", index++, actual, PaintSceneWithBoth(SVGScene(reference)).second,
                   8u);
    }
  }

  TEST_CASE("FragmentPainting: a wavy line goes on where SVG text is moved a little",
            "[FragmentPainting][svg:text]")
  {
    REQUIRE(AddSquareFont());
    auto scene = [](utf8_stringview left, utf8_stringview right)
    {
      auto content = utf8_string(u8"<clipPath id=l><path d='M0 0h48v160H0z' /></clipPath><clipPath id=r>"
                                 u8"<path d='M52 0h228v160H52z' /></clipPath><g fill=none><g fill=#238 "
                                 u8"text-decoration='underline wavy' "
                                 u8"style='text-decoration-thickness:4px;text-underline-position:under'>"
                                 u8"<g clip-path=url(#l)>");
      content += left;
      content += u8"</g><g clip-path=url(#r)>";
      content += right;
      content += u8"</g></g></g>";
      return SVGScene(content);
    };
    // Its ends are cut off where the text is, but not straight down, so the last few pixels aren't compared.
    auto moved = utf8_stringview(u8"<text x=10 y=26 fill=none>XX<tspan dy=3>XXX</tspan></text>");
    CheckSceneIs("svg-text-wave", 0, PaintSceneWithBoth(scene(moved, moved)).first,
                 PaintSceneWithBoth(
                   scene(u8"<text x=10 y=26 fill=none>XX</text>", u8"<text x=10 y=29 fill=none>XXXXX</text>"))
                   .first,
                 SVGTextTolerance);
  }

  // FIXME: The renderer always antialiases: nothing reads GraphicsContext::ShouldAntialias().
  TEST_CASE("FragmentPainting: SVG shapes with crisp edges aren't antialiased",
            "[FragmentPainting][SVG][svg:ShapeRendering][!shouldfail]")
  {
    CheckSVGScenesPaintLike("svg-crisp-edges",
                            {{u8"<path d='M10.5 10.5h40v40h-40z' fill=#238 shape-rendering=crispEdges />",
                              u8"<path d='M11 11h40v40h-40z' fill=#238 />"}});
  }

  // FIXME: The edges of an SVG image that are between pixels are antialiased by each clip around it too.
  TEST_CASE("FragmentPainting: an SVG image's edges between pixels are antialiased once",
            "[FragmentPainting][SVG][!shouldfail]")
  {
    CheckSVGScenesPaintLike(
      "svg-image-edges",
      {{u8R"html(<image href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' )html"
        u8R"html(width='40' height='20'%3E%3Crect width='40' height='20' )html"
        u8R"html(fill='%23238'/%3E%3C/svg%3E" x=10.5 y=10.5 width=60 height=30 />)html",
        u8"<path d='M10.5 10.5h60v30h-60z' fill=#238 />"}});
  }

  TEST_CASE("FragmentPainting: line decorations are those of each box around the text",
            "[FragmentPainting][css-text-decor-4:line-decoration]")
  {
    REQUIRE(AddSquareFont());
    CheckScenesPaintLike(
      "line-decorations",
      {// Each keeps its own colour, over that of the box around it.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><div style='text-decoration:underline overline 2px red'>)html"
        u8R"html(<u style='text-decoration:underline 2px blue'>XX</u>X</div>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:27px;width:60px;height:2px;)html"
        u8R"html(background:red'></b><b style='left:0px;top:27px;width:40px;height:2px;)html"
        u8R"html(background:blue'></b><b style='left:0px;top:10px;width:60px;height:2px;)html"
        u8R"html(background:red'></b>)html"},
       // Those of blocks around the line's keep their thickness.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><div style='text-decoration:underline 4px red'><p>XX</p>)html"
        u8R"html(</div>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:27px;width:40px;height:4px;)html"
        u8R"html(background:red'></b>)html"},
       // A line-through goes through the middle of each font.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><s style='text-decoration:line-through 4px red'>X<span )html"
        u8R"html(style='font-size:40px'>X</span></s>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:26px;width:20px;height:4px;)html"
        u8R"html(background:red'></b><b style='left:20px;top:21px;width:40px;height:4px;)html"
        u8R"html(background:red'></b>)html"},
       // A block and its `::first-line` both decorate its first line.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none}.l::first-line{text-decoration:overline 2px blue} )html"
        u8R"html(div{width:240px}p{margin:0}b{position:absolute;display:block}</style>)html"
        u8R"html(<div class=l style='text-decoration:underline 4px red'>XX<br>X</div>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:27px;width:40px;height:4px;)html"
        u8R"html(background:red'></b><b style='left:0px;top:10px;width:40px;height:2px;)html"
        u8R"html(background:blue'></b><b style='left:0px;top:67px;width:20px;height:4px;)html"
        u8R"html(background:red'></b>)html"},
       // `currentcolor` is that of the first line in it.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none}.l::first-line{color:green} )html"
        u8R"html(div{width:240px}p{margin:0}b{position:absolute;display:block}</style><div class=l>)html"
        u8R"html(<span style='text-decoration:overline 2px'>pp</span></div>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:26px;width:40px;height:4px;)html"
        u8R"html(background:green'></b><b style='left:0px;top:10px;width:40px;height:2px;)html"
        u8R"html(background:green'></b>)html"},
       // They go on through word spacing.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><u style='word-spacing:20px;)html"
        u8R"html(text-decoration:underline 4px red'>X X</u>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:27px;width:80px;height:4px;)html"
        u8R"html(background:red'></b>)html"},
       // They don't go into atomic inlines.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><div style='text-decoration:underline 4px red'>X<span )html"
        u8R"html(style='display:inline-block'>X</span>X</div>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:27px;width:20px;height:4px;)html"
        u8R"html(background:red'></b><b style='left:40px;top:27px;width:20px;height:4px;)html"
        u8R"html(background:red'></b>)html"},
       // Down vertical lines, they're beside the text.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><div style='writing-mode:vertical-rl;width:40px;height:100px;)html"
        u8R"html(text-decoration:underline 4px red'>X<u style='text-decoration:underline 2px )html"
        u8R"html(blue'>X</u></div>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:5px;top:0px;width:4px;height:40px;)html"
        u8R"html(background:red'></b><b style='left:7px;top:20px;width:2px;height:20px;)html"
        u8R"html(background:blue'></b>)html"},
       // Thick dots are round.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><u style='text-decoration:underline dotted 6px red'>XXX</u>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:27px;width:6px;height:6px;)html"
        u8R"html(background:red;border-radius:50%'></b><b style='left:12px;top:27px;width:6px;)html"
        u8R"html(height:6px;background:red;border-radius:50%'></b>)html"
        u8R"html(<b style='left:24px;top:27px;width:6px;height:6px;background:red;)html"
        u8R"html(border-radius:50%'></b><b style='left:36px;top:27px;width:6px;height:6px;)html"
        u8R"html(background:red;border-radius:50%'></b><b style='left:48px;top:27px;width:6px;)html"
        u8R"html(height:6px;background:red;border-radius:50%'></b>)html"},
       // A floated first letter's is under it.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none}.f::first-letter{float:left;font-size:40px;)html"
        u8R"html(text-decoration:underline 4px red} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><p class=f>X</p>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:34px;width:40px;height:4px;)html"
        u8R"html(background:red'></b>)html"},
       // What's in a layer isn't cut off where its text's own line would end.
       {u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><div style='line-height:20px;opacity:.5;)html"
        u8R"html(text-decoration:underline 12px red'><span style='text-decoration-thickness:1px'>XX<)html"
        u8R"html(/span></div>)html",
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;)html"
        u8R"html(text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;)html"
        u8R"html(display:block}</style><b style='left:0px;top:17px;width:40px;height:12px;)html"
        u8R"html(background:red;opacity:.5'></b>)html"}},
      8u);
  }

  TEST_CASE("FragmentPainting: a highlight's line decorations are as thick as it says",
            "[FragmentPainting][css-pseudo-4:highlight-pseudos]")
  {
    REQUIRE(AddSquareFont());
    auto actual =
      PaintFragmentsAndRenderTree(
        utf8_string(
          u8"<!DOCTYPE html><style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;"
          u8"text-decoration-skip-ink:none}::highlight(h){text-decoration:underline 6px red}</style>"
          u8"<div id=a style='text-decoration:underline 2px blue'>XXX</div>"),
        {},
        [&](web::Document &document)
        {
          web::Node &text = *document.GetElementById(u8"a")->FirstChild();
          auto init = web::dom::StaticRangeInit::Create({ShareRef(text), 1}, {ShareRef(text), 2});
          REQUIRE_FALSE(init.HasException());
          document.GetHighlightRegistry().Set(
            u8"h", web::Highlight::Create(
                     {Ref<web::dom::AbstractRange>(CreateRef<web::dom::StaticRange>(init.ReleaseValue()))}));
          document.UpdateHighlightPositions();
        })
        .first;
    CheckSceneIs(
      "highlight-line-decorations", 0, actual,
      PaintSceneWithBoth(
        u8R"html(<style>body{margin:0;font:20px/40px 'Ahem CFF';color:transparent;text-decoration-skip-ink:none} div{width:240px}p{margin:0}b{position:absolute;display:block}</style><b style='left:0px;top:27px;width:60px;height:2px;background:blue'></b><b style='left:20px;top:27px;width:20px;height:6px;background:red'></b>)html")
        .second);
  }

  // FIXME: Text is transformed before it's known what's on the first line.
  TEST_CASE("FragmentPainting: a first line's text is transformed as it says",
            "[FragmentPainting][css-pseudo-4:first-line-styling]")
  {
    CheckScenesPaintLike(
      "first-line-transform",
      {{u8"<style>p::first-line{text-transform:uppercase}</style><p>first<br>second</p>",
        u8"<p>FIRST<br>second</p>"},
       {u8"<style>p::first-line{text-transform:uppercase}</style><p>\u00df\ufb01n<br>\ufb01n</p>",
        u8"<p>SSFIN<br>\ufb01n</p>"},
       {u8"<style>p{text-transform:uppercase}p::first-line{text-transform:capitalize}</style>"
        u8"<p>one t<b>wo</b><br>three</p>",
        u8"<p>One T<b>wo</b><br>THREE</p>"}});
  }

  TEST_CASE("FragmentPainting: tables, flex containers and grids that columns break",
            "[FragmentPainting][css-break-3:break-decoration]")
  {
    // Each part has its own share of their items' and rows' backgrounds, and of a table's columns'.
    CheckScenesPaintLike(
      "broken-items",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.c{width:290px;)html"
        u8R"html(columns:3;column-gap:10px;height:60px;column-fill:auto}</style><div class="c">)html"
        u8R"html(<table style=""><col><col style="background:#fd6"><tr style="background:#8cf">)html"
        u8R"html(<td>one<td>two<tr><td style="background:#c35">a<br>b<td>c<br>d<tr )html"
        u8R"html(style="background:#6a4"><td>three<td>four</table></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.k{position:absol)html"
        u8R"html(ute;top:8px;width:90px;height:60px;overflow:hidden}</style>)html"
        u8R"html(<div class="k" style="left:8px"><table style=""><col><col style="background:#fd6">)html"
        u8R"html(<tr style="background:#8cf"><td>one<td>two<tr><td )html"
        u8R"html(style="background:#c35">a<br>b<td>c<br>d</table></div>)html"
        u8R"html(<div class="k" style="left:108px"><table style=""><col>)html"
        u8R"html(<col style="background:#fd6"><tr style="background:#6a4"><td>three<td>four</table>)html"
        u8R"html(</div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.c{width:290px;)html"
        u8R"html(columns:3;column-gap:10px;height:60px;column-fill:auto}</style><div class="c">)html"
        u8R"html(<table style=""><col><col style="background:#fd6"><tr style="background:#8cf">)html"
        u8R"html(<td>a<br>b<br>c<br>d<td style="background:#c35">x<br>y<br>z</table></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.k{position:absol)html"
        u8R"html(ute;top:8px;width:90px;height:60px;overflow:hidden}</style>)html"
        u8R"html(<div class="k" style="left:8px"><table style=""><col><col style="background:#fd6">)html"
        u8R"html(<tr style="background:#8cf"><td>a<br>b<br>c<td )html"
        u8R"html(style="background:#c35">x<br>y<br>z</table></div><div class="k" style="left:108px">)html"
        u8R"html(<table style=""><col><col style="background:#fd6"><tr style="background:#8cf">)html"
        u8R"html(<td>d<td style="background:#c35"></table></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.c{width:290px;)html"
        u8R"html(columns:3;column-gap:10px;height:60px;column-fill:auto}</style><div class="c">)html"
        u8R"html(<div style="display:flex;background:#fd6"><div style="background:#8cf;)html"
        u8R"html(width:40px">a<br>b<br>c<br>d</div><div style="background:#c35;)html"
        u8R"html(width:20px">x<br>y</div></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.k{position:absol)html"
        u8R"html(ute;top:8px;width:90px;height:60px;overflow:hidden}</style>)html"
        u8R"html(<div class="k" style="left:8px"><div style="display:flex;background:#fd6">)html"
        u8R"html(<div style="background:#8cf;width:40px">a<br>b<br>c</div>)html"
        u8R"html(<div style="background:#c35;width:20px">x<br>y</div></div></div>)html"
        u8R"html(<div class="k" style="left:108px"><div style="display:flex;background:#fd6">)html"
        u8R"html(<div style="background:#8cf;width:40px">d</div>)html"
        u8R"html(<div style="background:#c35;width:20px"></div></div></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.c{width:290px;)html"
        u8R"html(columns:3;column-gap:10px;height:60px;column-fill:auto}</style><div class="c">)html"
        u8R"html(<div style="display:grid;grid-template-columns:40px 20px;background:#fd6">)html"
        u8R"html(<div style="background:#8cf">a<br>b</div><div style="background:#c35">x</div>)html"
        u8R"html(<div style="background:#6a4">c<br>d</div><div style="background:#a4c">y</div></div>)html"
        u8R"html(</div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;)html"
        u8R"html(widows:1}p{margin:0}table{border-spacing:0;table-layout:fixed;width:90px}td{padding:0}.k{position:absol)html"
        u8R"html(ute;top:8px;width:90px;height:60px;overflow:hidden}</style>)html"
        u8R"html(<div class="k" style="left:8px"><div style="display:grid;)html"
        u8R"html(grid-template-columns:40px 20px;background:#fd6">)html"
        u8R"html(<div style="background:#8cf">a<br>b</div><div style="background:#c35">x</div>)html"
        u8R"html(<div style="background:#6a4">c</div><div style="background:#a4c">y</div></div>)html"
        u8R"html(</div><div class="k" style="left:108px"><div style="display:grid;)html"
        u8R"html(grid-template-columns:40px 20px;background:#fd6">)html"
        u8R"html(<div style="background:#6a4">d</div><div style="background:#a4c"></div></div></div>)html"}});
  }

  TEST_CASE("FragmentPainting: columns that the columns around them break",
            "[FragmentPainting][css-multicol-1:pagination-and-overflow-outside-multicol]")
  {
    // Each row of them has its own rules.
    CheckScenesPaintLike(
      "nested-columns",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:290px;)html"
        u8R"html(columns:3;column-gap:10px;height:60px;column-fill:auto}</style><div class=c><p style='back)html"
        u8R"html(ground:#fd6'>one</p><div style='columns:2;column-gap:10px;column-rule:2px solid #c35;backg)html"
        u8R"html(round:#8cf'><p style='background:#6a4'>a<br>b<br>c<br>d<br>e<br>f</p></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}div{position:ab)html"
        u8R"html(solute}</style><div style='left:8px;top:8px;width:90px;height:20px;background:#fd6'>one</d)html"
        u8R"html(iv><div style='left:8px;top:28px;width:90px;height:40px;background:#8cf'></div><div style=)html"
        u8R"html('left:52px;top:28px;width:2px;height:40px;background:#c35'></div><div style='left:8px;top:)html"
        u8R"html(28px;width:40px;height:40px;background:#6a4'>a<br>b</div><div style='left:58px;top:28px;wi)html"
        u8R"html(dth:40px;height:40px;background:#6a4'>c<br>d</div><div style='left:108px;top:8px;width:90p)html"
        u8R"html(x;height:20px;background:#8cf'></div><div style='left:152px;top:8px;width:2px;height:20px;)html"
        u8R"html(background:#c35'></div><div style='left:108px;top:8px;width:40px;height:20px;background:#6)html"
        u8R"html(a4'>e</div><div style='left:158px;top:8px;width:40px;height:20px;background:#6a4'>f</div>)html"}});
  }

  TEST_CASE("FragmentPainting: the rules between columns that end above their container's bottom",
            "[FragmentPainting][css-multicol-1:column-rule]")
  {
    // They reach down to it, but not next to columns with only what's clipped.
    CheckScenesPaintLike(
      "column-rules",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:190px;)html"
        u8R"html(columns:2;column-gap:10px;column-rule:2px solid #c35;height:60px}</style><div class=c><p>a)html"
        u8R"html(<br>b</p></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.k{position:abs)html"
        u8R"html(olute}</style><div class=k style='left:8px;top:8px;width:90px;height:20px;background:none')html"
        u8R"html(>a</div><div class=k style='left:108px;top:8px;width:90px;height:20px;background:none'>b</)html"
        u8R"html(div><div class=k style='left:102px;top:8px;width:2px;height:60px;background:#c35'></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:190px;)html"
        u8R"html(columns:2;column-gap:10px;column-rule:2px solid #c35;height:90px}</style><div class=c><p>a)html"
        u8R"html(<br>b</p><p style='column-span:all'>s</p><p>c<br>d</p></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.k{position:abs)html"
        u8R"html(olute}</style><div class=k style='left:8px;top:8px;width:90px;height:20px;background:none')html"
        u8R"html(>a</div><div class=k style='left:108px;top:8px;width:90px;height:20px;background:none'>b</)html"
        u8R"html(div><div class=k style='left:8px;top:28px;width:90px;height:20px;background:none'>s</div><)html"
        u8R"html(div class=k style='left:8px;top:48px;width:90px;height:20px;background:none'>c</div><div c)html"
        u8R"html(lass=k style='left:108px;top:48px;width:90px;height:20px;background:none'>d</div><div clas)html"
        u8R"html(s=k style='left:102px;top:8px;width:2px;height:20px;background:#c35'></div><div class=k st)html"
        u8R"html(yle='left:102px;top:48px;width:2px;height:50px;background:#c35'></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:190px;)html"
        u8R"html(columns:2;column-gap:10px;column-rule:2px solid #c35;height:40px;column-fill:auto}</style>)html"
        u8R"html(<div class=c><div style='overflow:clip'><div style='height:40px'><div style='height:300px;)html"
        u8R"html(background:#6a4'></div></div></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.k{position:abs)html"
        u8R"html(olute}</style><div class=k style='left:8px;top:8px;width:90px;height:40px;background:#6a4')html"
        u8R"html(></div>)html"}});
  }

  TEST_CASE("FragmentPainting: rules next to columns with only absolutely positioned boxes",
            "[FragmentPainting][css-multicol-1:column-rule]")
  {
    CheckScenesPaintLike(
      "column-rules-positioned",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:190px;)html"
        u8R"html(columns:2;column-gap:10px;column-rule:2px solid #c35;height:40px;column-fill:auto}</style>)html"
        u8R"html(<div class=c><div style='position:relative'><p>a</p><div style='position:absolute;top:0;wi)html"
        u8R"html(dth:20px;height:80px;background:#6a4'></div></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.k{position:abs)html"
        u8R"html(olute}</style><div class=k style='left:102px;top:8px;width:2px;height:40px;background:#c35)html"
        u8R"html('></div><div class=k style='left:8px;top:8px;width:20px;height:40px;background:#6a4'></div)html"
        u8R"html(><div class=k style='left:108px;top:8px;width:20px;height:40px;background:#6a4'></div>)html"}});
  }

  TEST_CASE("FragmentPainting: cloned decorations in columns",
            "[FragmentPainting][css-break-3:break-decoration]")
  {
    // Each fragment is painted like a box of its own.
    CheckScenesPaintLike(
      "column-clones",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:190px;)html"
        u8R"html(columns:2;column-gap:10px;height:60px;column-fill:auto}</style><div class=c><div style='bo)html"
        u8R"html(x-decoration-break:clone;border:5px solid #c35;border-radius:12px;background:#8cf;padding:)html"
        u8R"html(5px 0'><p>a<br>b<br>c<br>d</p></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.k{position:abs)html"
        u8R"html(olute;box-sizing:border-box;width:90px;height:60px;top:8px}</style><div class=k style='lef)html"
        u8R"html(t:8px;border:5px solid #c35;border-radius:12px;background:#8cf;padding:5px 0'><p>a<br>b</p)html"
        u8R"html(></div><div class=k style='left:108px;border:5px solid #c35;border-radius:12px;background:)html"
        u8R"html(#8cf;padding:5px 0'><p>c<br>d</p></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:190px;)html"
        u8R"html(columns:2;column-gap:10px;height:60px;column-fill:auto}</style><div class=c><div style='bo)html"
        u8R"html(x-decoration-break:clone;border:10px solid #c35;background:linear-gradient(#8cf,#fd6);box-)html"
        u8R"html(shadow:inset 0 0 0 4px #284'><p>a<br>b<br>c<br>d</p></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.k{position:abs)html"
        u8R"html(olute;box-sizing:border-box;width:90px;height:60px;top:8px}</style><div class=k style='lef)html"
        u8R"html(t:8px;border:10px solid #c35;background:linear-gradient(#8cf,#fd6);box-shadow:inset 0 0 0 )html"
        u8R"html(4px #284'><p>a<br>b</p></div><div class=k style='left:108px;border:10px solid #c35;backgro)html"
        u8R"html(und:linear-gradient(#8cf,#fd6);box-shadow:inset 0 0 0 4px #284'><p>c<br>d</p></div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.c{width:190px;)html"
        u8R"html(columns:2;column-gap:10px;height:60px;column-fill:auto}</style><div class=c><div style='bo)html"
        u8R"html(x-decoration-break:clone;border:10px solid;border-image:linear-gradient(#c35,#36c) 10;outl)html"
        u8R"html(ine:2px solid #284;outline-offset:-4px'><p>a<br>b<br>c<br>d</p></div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p{margin:0}.k{position:abs)html"
        u8R"html(olute;box-sizing:border-box;width:90px;height:60px;top:8px}</style><div class=k style='lef)html"
        u8R"html(t:8px;border:10px solid;border-image:linear-gradient(#c35,#36c) 10;outline:2px solid #284;)html"
        u8R"html(outline-offset:-4px'><p>a<br>b</p></div><div class=k style='left:108px;border:10px solid;b)html"
        u8R"html(order-image:linear-gradient(#c35,#36c) 10;outline:2px solid #284;outline-offset:-4px'><p>c)html"
        u8R"html(<br>d</p></div>)html"}});
  }

  TEST_CASE("FragmentPainting: cloned decorations around legends, captions and content boxes in columns",
            "[FragmentPainting][css-break-3:break-decoration]")
  {
    CheckScenesPaintLike(
      "column-clones-around",
      {{u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><div class=c><fieldset class=b style='border:5px solid #c35;background:#8cf'><legend>L<)html"
        u8R"html(/legend>a<br>b<br>c</fieldset></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><fieldset class=k style='border:5px solid #c35;background:#8cf'><legend>L</legend>a</fi)html"
        u8R"html(eldset><div class='k l' style='border:5px solid #c35;background:#8cf;height:auto'>b<br>c</div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><div class=c><table class=b style='border:5px solid #c35;background:#8cf;width:90px'><c)html"
        u8R"html(aption style='caption-side:bottom'>T<tr><td>a<br>b<br>c</table></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><table class=k style='border:5px solid #c35;background:#8cf;width:90px'><tr><td>a<br>b<)html"
        u8R"html(/table><table class='k l' style='border:5px solid #c35;background:#8cf;width:90px;height:a)html"
        u8R"html(uto'><caption style='caption-side:bottom'>T<tr><td>c</table>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><div class=c><div class=b style='border:5px solid #c35;padding:5px;background:#8cf cont)html"
        u8R"html(ent-box'>a<br>b<br>c</div></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><div class=k style='border:5px solid #c35;padding:5px;background:#8cf content-box'>a<br)html"
        u8R"html(>b</div><div class='k l' style='border:5px solid #c35;padding:5px;background:#8cf content-)html"
        u8R"html(box;height:auto'>c</div>)html"},
       {u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><div class=c><fieldset class=b style='border:8px solid #c35;background:#8cf'><legend st)html"
        u8R"html(yle='height:4px;width:20px'></legend>a<br>b<br>c</fieldset></div>)html",
        u8R"html(<style>body{font:12px/20px 'Liberation Sans';orphans:1;widows:1}p,fieldset{margin:0}fields)html"
        u8R"html(et,legend,td{padding:0}td{vertical-align:top}table{border-spacing:0}.c{width:190px;columns)html"
        u8R"html(:2;column-gap:10px;height:60px;column-fill:auto}.k{position:absolute;box-sizing:border-box)html"
        u8R"html(;width:90px;height:60px;top:8px;left:8px}.l{left:108px}.b{box-decoration-break:clone}</sty)html"
        u8R"html(le><fieldset class=k style='border:8px solid #c35;background:#8cf'><legend style='height:4px;width:20px'></legend>a<br>b</fieldset><div class='k l' style='border:8px solid #c35;background:#8c)html"
        u8R"html(f;height:auto'>c</div>)html"}});
  }

  TEST_CASE("FragmentPainting: layers, clips and rules in columns",
            "[FragmentPainting][css-multicol-1:the-multi-column-model]")
  {
    // Layers that start in different columns are painted in tree order; what clips along one axis does in
    // columns past its end too; and rules reach as far as absolutely positioned boxes make columns go on.
    CheckScenesPaintLike(
      "column-layers",
      {{u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v class=c style='columns:2;background:red'><div style='position:relative;height:200px'><di)html"
        u8R"html(v class=a style='width:50px;height:200px;background:red'></div><div class=a style='top:100)html"
        u8R"html(px;width:50px;height:100px;background:red'></div><div class=a style='width:50px;height:200)html"
        u8R"html(px;background:green'></div></div></div>)html",
        u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v style='width:100px;height:100px;background:green'></div>)html"},
       {u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v class=c style='columns:4;background:red'><div style='overflow-x:clip;height:200px'><div )html"
        u8R"html(style='width:100px;background:red'><div style='width:25px;height:400px;background:green'><)html"
        u8R"html(/div></div></div></div>)html",
        u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v style='width:100px;height:100px;background:green'></div>)html"},
       {u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v class=c style='columns:2;background:red'><div style='position:relative;height:100px'><di)html"
        u8R"html(v class=a style='width:25px;height:200px;background:red'></div><div style='height:100px'><)html"
        u8R"html(/div></div><div style='position:relative;margin-top:-100px;height:200px;background:green'>)html"
        u8R"html(</div></div>)html",
        u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v style='width:100px;height:100px;background:green'></div>)html"},
       {u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v class=c style='columns:2;column-gap:4px;column-rule:4px solid green;background:red'><div)html"
        u8R"html( style='columns:4;column-gap:4px;column-rule:4px solid green;column-fill:auto'><div style=)html"
        u8R"html('position:relative;height:450px'><div class=a style='width:9px;height:800px;background:gre)html"
        u8R"html(en'></div></div></div></div>)html",
        u8R"html(<style>.c{width:100px;height:100px;gap:0;column-fill:auto}.a{position:absolute}</style><di)html"
        u8R"html(v style='width:100px;height:100px;background:green'></div>)html"}});
  }

  TEST_CASE("FragmentPainting: boxes in absolutely positioned ones aren't clipped by what's outside those",
            "[FragmentPainting][css-overflow-3:overflow-control]")
  {
    CheckScenesPaintLike(
      "nested-out-of-flow-clips",
      {{u8R"html(<div style='overflow:hidden;height:10px;background:red'><div style='position:absolute;top:30px;width:100px;)html"
        u8R"html(height:60px;background:blue'><div style='position:absolute;top:10px;left:10px;width:50px;height:20px;)html"
        u8R"html(background:green'></div><div style='position:relative;top:35px;width:50px;height:20px;background:lime'>)html"
        u8R"html(</div></div></div>)html",
        u8R"html(<div style='height:10px;background:red'></div><div style='position:absolute;top:30px;width:100px;)html"
        u8R"html(height:60px;background:blue'></div><div style='position:absolute;top:40px;left:18px;width:50px;height:20px;)html"
        u8R"html(background:green'></div><div style='position:absolute;top:65px;width:50px;height:20px;background:lime'></div>)html"}});
  }

  TEST_CASE("FragmentPainting: letters join up across inline boxes",
            "[FragmentPainting][css-text-3:boundary-shaping]")
  {
    CheckScenesPaintAlike(
      "joined-letters",
      {{u8R"html(<div dir=rtl style='font-size:40px;line-height:50px'>ع<span style=color:blue>ع</span>ع</div>)html",
        u8R"html(<div dir=rtl style='font-size:40px;line-height:50px'>ع&zwj;<span style=color:blue>&zwj;ع&zwj;</span>&zwj;ع</div>)html"},
       {u8R"html(<div dir=rtl style='font-size:40px;line-height:50px;writing-mode:vertical-rl;height:180px'>ع<span style=color:blue>ع</span>ع</div>)html",
        u8R"html(<div dir=rtl style='font-size:40px;line-height:50px;writing-mode:vertical-rl;height:180px'>ع&zwj;<span style=color:blue>&zwj;ع&zwj;</span>&zwj;ع</div>)html"},
       {u8R"html(<div dir=rtl style='font-size:40px;line-height:50px'>عع<span style=color:blue>ع</span> ع<b style=font-weight:400;color:red>ع</b></div>)html",
        u8R"html(<div dir=rtl style='font-size:40px;line-height:50px'>عع&zwj;<span style=color:blue>&zwj;ع</span> ع&zwj;<b style=font-weight:400;color:red>&zwj;ع</b></div>)html"}});
  }

  TEST_CASE("FragmentPainting: lines around an <svg> don't decorate its text",
            "[FragmentPainting][css-text-decor-4:line-decoration]")
  {
    CheckScenesPaintAlike(
      "decorated-svg-text",
      {{u8R"html(<span style='text-decoration:underline'><svg width=200 height=50><text x=5 y=30>Not underlined</text></svg></span>)html",
        u8R"html(<svg width=200 height=50><text x=5 y=30>Not underlined</text></svg>)html"},
       {u8R"html(<svg width=200 height=50 style='text-decoration:underline'><text x=5 y=30>Underlined</text></svg>)html",
        u8R"html(<svg width=200 height=50><text x=5 y=30 style='text-decoration:underline'>Underlined</text></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: backgrounds that scroll with the content",
            "[FragmentPainting][css-backgrounds-3:background-attachment]")
  {
    CheckScenesPaintAlike(
      "local-backgrounds",
      {{u8R"html(<div style='width:100px;height:50px;overflow:hidden;background:linear-gradient(red,blue) local'><div style='height:150px'></div></div>)html",
        u8R"html(<div style='width:100px;height:50px;overflow:hidden'><div style='height:150px;background:linear-gradient(red,blue)'></div></div>)html"},
       {u8R"html(<div style='width:100px;height:50px;overflow:hidden;border:5px solid;background:linear-gradient(lime,lime) 100% 100%/20px 20px no-repeat local'><div style='height:60px;width:110px'></div></div>)html",
        u8R"html(<div style='width:100px;height:50px;overflow:hidden;border:5px solid'><div style='height:60px;width:110px;background:linear-gradient(lime,lime) 100% 100%/20px 20px no-repeat'></div></div>)html"},
       {u8R"html(<div style='width:100px;height:50px;background:linear-gradient(red,blue) local'></div>)html",
        u8R"html(<div style='width:100px;height:50px;background:linear-gradient(red,blue)'></div>)html"}});
  }

  TEST_CASE("FragmentPainting: backgrounds in collapsed borders",
            "[FragmentPainting][css-tables-3:drawing-backgrounds-and-borders]")
  {
    CheckScenesPaintAlike(
      "collapsed-cell-backgrounds",
      {{u8R"html(<table style='border-collapse:collapse'><td style='border:20px solid transparent;padding:0;width:40px;height:40px;background:lime content-box'><div style='width:40px;height:40px'></div></table>)html",
        u8R"html(<div style='position:absolute;left:28px;top:28px;width:40px;height:40px;background:lime'></div>)html"},
       {u8R"html(<table style='border-collapse:collapse'><td style='border:20px solid transparent;padding:0;width:40px;height:40px;background:linear-gradient(lime,lime) 0 0/15px 15px no-repeat'></table>)html",
        u8R"html(<div style='position:absolute;left:28px;top:28px;width:15px;height:15px;background:lime'></div>)html"}});
  }

  TEST_CASE("FragmentPainting: a positioned body paints the canvas",
            "[FragmentPainting][css-backgrounds-3:body-background]")
  {
    CheckScenesPaintAlike(
      "positioned-body-background",
      {{u8R"html(<!DOCTYPE html><body style='position:absolute;left:50px;top:50px;width:50px;height:50px;background:yellow;margin:0'>)html",
        u8R"html(<!DOCTYPE html><html style='background:yellow'>)html"},
       {u8R"html(<!DOCTYPE html><html style='display:table'><body style='position:absolute;left:50px;top:50px;width:50px;height:50px;background:yellow;margin:0'>)html",
        u8R"html(<!DOCTYPE html><html style='background:yellow'>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG text in a zoomed page", "[FragmentPainting][css-viewport-1:zoom-property]")
  {
    CheckScenesPaintAlike(
      "zoomed-svg-text",
      {{u8R"html(<div style='zoom:2'><svg width=100 height=40><text x=5 y=20>zoomed</text></svg></div>)html",
        u8R"html(<svg width=200 height=80><text x=10 y=40 font-size=32>zoomed</text></svg>)html"},
       {u8R"html(<div style='zoom:2'><svg width=100 height=40><text x=5 y=20 font-size=20>zoomed</text></svg></div>)html",
        u8R"html(<svg width=200 height=80><text x=10 y=40 font-size=40>zoomed</text></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: SVG images with a size of 0 keep the ratio of their view box",
            "[FragmentPainting][css-images-3:natural-dimensions]")
  {
    CheckScenesPaintAlike(
      "svg-image-ratio",
      {{u8R"html(<img style='display:block;width:100px;background:green' src="data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' width='0' height='50px' viewBox='0 0 1 1'></svg>">)html",
        u8R"html(<div style='width:100px;height:100px;background:green'></div>)html"},
       {u8R"html(<img style='display:block;height:50px;background:green' src="data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' width='0' height='0' viewBox='0 0 2 1'></svg>">)html",
        u8R"html(<div style='width:100px;height:50px;background:green'></div>)html"}});
  }

  TEST_CASE("FragmentPainting: groups in SVG keep the edges of what they hold",
            "[FragmentPainting][svg2:Groups]")
  {
    CheckScenesPaintAlike(
      "svg-group-edges",
      {{u8R"html(<svg width=100 height=60><rect x=10.5 y=10.3 width=40.2 height=30.4 opacity=.5 /></svg>)html",
        u8R"html(<svg width=100 height=60><rect x=10.5 y=10.3 width=40.2 height=30.4 fill-opacity=.5 /></svg>)html"}});
  }

  TEST_CASE("FragmentPainting: blocks at a trimmed end", "[FragmentPainting][css-box-4:margin-trim-block]")
  {
    CheckScenesPaintAlike(
      "margin-trim-end",
      {{u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div style='margin-trim:block'><div class=a></div><div class=o style='margin:20px 0 40px'></div></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div class=a></div><div class=o style='position:absolute;top:50px;left:0'></div>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div style='margin-trim:block'><div><div class=a></div><div class=o style='margin:20px 0 40px'></div></div></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div class=a></div><div class=o style='position:absolute;top:50px;left:0'></div>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div style='margin-trim:block'><div class=a></div><div style='margin:10px 0'><div class=o style='margin:-40px 0 50px'></div></div></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div class=a></div><div class=o style='position:absolute;top:50px;left:0'></div>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div style='margin-trim:block'><div class=a></div><div style='padding-bottom:1px'><div style='height:9px'></div><div class=o style='margin:20px 0'></div></div></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div class=a></div><div class=o style='position:absolute;top:79px;left:0'></div>)html"}});
  }

  TEST_CASE("FragmentPainting: blocks whose heights go in steps",
            "[FragmentPainting][css-rhythm-1:block-step-size]")
  {
    CheckScenesPaintAlike(
      "block-steps",
      {{u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div style='block-step-size:80px;display:flow-root' class=a></div><div class=o></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div class=a style='margin-top:15px'></div><div class=o style='margin-top:15px'></div>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div class=a style='block-step-size:25px'></div><div class=o></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div class=a></div><div class=o style='position:absolute;top:50px;left:0'></div>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><canvas width=20 height=20 style='display:block;block-step-size:100px;background:lime'></canvas><div class=o></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}div{width:50px}.a{height:50px;background:lime}.o{outline:2px solid blue}</style><div style='margin:40px 0;width:20px;height:20px;background:lime'></div><div class=o></div>)html"}});
  }

  TEST_CASE("FragmentPainting: column rules move with aligned columns",
            "[FragmentPainting][css-align-3:distribution-block]")
  {
    CheckScenesPaintAlike(
      "aligned-column-rules",
      {{u8R"html(<!DOCTYPE html><style>body{margin:0}</style><div style='height:80px;align-content:unsafe end;column-span:none;columns:2;column-gap:10px;column-rule:4px solid red;width:110px'><div style='height:40px;background:lime'></div><div style='column-span:all;height:20px'></div></div>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}</style><div style='margin-top:40px;columns:2;column-gap:10px;column-rule:4px solid red;width:110px'><div style='height:40px;background:lime'></div></div>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}</style><table style='border-spacing:0'><td style='padding:0;height:80px;vertical-align:bottom'><div style='columns:2;column-gap:10px;column-rule:4px solid red;width:110px'><div style='height:40px;background:lime'></div></div></table>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}</style><div style='margin-top:60px;columns:2;column-gap:10px;column-rule:4px solid red;width:110px'><div style='height:40px;background:lime'></div></div>)html"}});
  }

  TEST_CASE("FragmentPainting: markers of list items that are pseudo-elements match the render tree's",
            "[FragmentPainting][css-lists-3:marker-pseudo]")
  {
    CheckScenesMatchRenderTree(
      "pseudo-element-markers",
      {u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}div{margin-left:60px;text-transform:uppercase}div::before{content:'x';display:list-item;list-style:inside 'abc '}</style><div>y</div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}div{margin-left:60px;font-variant-numeric:oldstyle-nums proportional-nums;font-family:'Constantia'}div::before{content:'x';display:list-item;list-style:outside decimal}</style><div>y</div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}div{margin-left:60px;unicode-bidi:bidi-override;direction:rtl;width:200px}div::before{content:'xy';display:list-item;list-style:inside 'ab1 '}</style><div>y</div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}div{margin-left:60px;white-space:normal}div::before{content:'x';display:list-item;list-style:inside 'a   b  '}</style><div>y</div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}div{margin-left:60px;width:30px}div::before{content:'x';display:list-item;list-style:inside 'ab cd ef '}</style><div>y</div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}div{margin-left:60px;}div::after{content:'x';display:list-item;list-style:outside lower-roman;counter-set:list-item 3}</style><div>y</div>)html"});
  }

  TEST_CASE("FragmentPainting: backgrounds that scroll with their content match the render tree's",
            "[FragmentPainting][css-backgrounds-3:valdef-background-attachment-local]")
  {
    CheckScenesMatchRenderTree(
      "local-backgrounds",
      {u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}#a{width:120px;height:80px;overflow:hidden;border:6px dashed red;scrollbar-width:none;margin:20px;box-shadow:0 0 8px 6px blue;background:linear-gradient(lime,blue) local;}</style><div id=a><div style='height:200px;width:90px'></div></div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}#a{width:120px;height:80px;overflow:hidden;border:6px solid rgb(255 0 0/50%);scrollbar-width:none;margin:20px;box-shadow:inset 0 0 8px 6px blue;background:linear-gradient(lime,blue) local;}</style><div id=a><div style='height:200px;width:90px'></div></div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}#a{width:120px;height:80px;overflow:scroll;border:5px dotted navy;scrollbar-width:none;margin:20px;box-shadow:8px 8px 0 teal;background:linear-gradient(lime,blue) local, orange;}</style><div id=a><div style='height:200px;width:90px'></div></div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}#a{width:120px;height:80px;overflow:hidden;border:9px dashed navy;scrollbar-width:none;margin:20px;box-shadow:0 0 0 9px teal;background:linear-gradient(lime,blue) local, pink;border-radius:20px;border-left-width:3px}</style><div id=a><div style='height:200px;width:90px'></div></div>)html"});
  }

  TEST_CASE("FragmentPainting: boxes on motion paths inside others match the render tree's",
            "[FragmentPainting][motion-1:offset-path-property]")
  {
    CheckScenesMatchRenderTree("nested-motion-paths", {u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}.c{position:relative;width:200px;height:150px;padding:9px;background:#eee}i{display:block;width:20px;height:12px;background:teal}</style><div class=c><div style='margin:15px 0 0 25px;border:3px solid'><b style='display:block;padding:7px'>a</b><div style='padding:4px'><i style='offset-path:ray(120deg closest-side);offset-distance:60%'></i></div><i style='position:absolute;offset-path:circle(30px at 60px 70px);offset-distance:30%'></i></div><i style='offset-path:inset(10px);offset-distance:40%'></i></div>)html", u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}i{display:block;width:20px;height:12px;background:teal}</style><svg width=250 height=180><foreignObject x=20 y=15 width=200 height=150><div style='width:150px;height:100px;background:#eee'><div style='padding:6px'><i style='offset-path:circle(30px at 60px 50px);offset-distance:30%'></i></div><i style='offset-path:ray(45deg farthest-side);offset-distance:50%'></i></div></foreignObject></svg>)html", u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}i{display:block;width:20px;height:12px;background:teal}</style><div style='position:relative;width:150px;height:100px;background:#eee;margin:20px'><div style='transform:translate(9px,5px);padding:6px'><i style='offset-path:inset(5px round 9px);offset-distance:70%'></i></div><p style='margin:0 0 0 30px'><i style='offset-path:ray(200deg sides);offset-distance:50%'></i></p></div>)html"});
  }

  TEST_CASE("FragmentPainting: subgrids in a `<foreignObject>` match the render tree's",
            "[FragmentPainting][css-grid-2:subgrid-box-alignment]")
  {
    CheckScenesMatchRenderTree(
      "subgrids-in-foreign-objects",
      {u8R"html(<!DOCTYPE html><style>body{margin:0}#g{display:grid;grid-template:40px 50px/60px 70px;background:#eee}#s{display:grid;grid-area:1/1/3/3;grid-template:subgrid/subgrid;background:pink;width:20px;height:300px}#s div{background:teal;margin:3px}</style><svg width=200 height=150><foreignObject x=5 y=6 width=180 height=130><div id=g><div id=s><div></div><div></div><div></div><div></div></div></div></foreignObject></svg>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0}#g{display:grid;grid-template:40px 50px/60px 70px;background:#eee}#s{display:grid;grid-area:1/1/3/3;grid-template:subgrid/subgrid;background:pink;align-self:end;justify-self:center;max-height:5px}#s div{background:teal;margin:3px}</style><svg width=200 height=150><foreignObject x=5 y=6 width=180 height=130><div id=g><div id=s><div></div><div></div><div></div><div></div></div></div></foreignObject></svg>)html"});
  }

  TEST_CASE("FragmentPainting: one-way clips match the render tree's in columns and around what's positioned",
            "[FragmentPainting][css-overflow-3:overflow-properties]")
  {
    CheckScenesMatchRenderTree(
      "one-way-clips",
      {u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}#c{columns:2;column-gap:0;column-fill:auto;width:240px;height:60px}#a{overflow-y:clip;height:90px;width:60px;background:#eee}</style><div id=c><div id=a><div style='width:100px;height:160px;background:linear-gradient(lime,blue)'></div></div></div>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px 'Arial'}#c{columns:2;column-gap:0;column-fill:auto;width:240px;height:60px}#a{overflow-x:clip;height:90px;width:60px;background:#eee}</style><div id=c><div id=a><div style='width:100px;height:100px;background:linear-gradient(lime,blue)'></div></div></div>)html",
       u8R"html(<!DOCTYPE html><style>html{overflow:clip}body{margin:0;height:100px;overflow:clip;width:100px}</style><div style='position:absolute;left:60px;top:60px;width:90px;height:90px;background:teal'></div><div style='width:200px;height:30px;background:orange'></div>)html"});
  }

  TEST_CASE("FragmentPainting: text split into inline boxes looks as it does whole",
            "[FragmentPainting][css-text-3:boundary-shaping]")
  {
    CheckScenesPaintAlike(
      "split-text",
      {{u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=rtl>س<b style='font-weight:normal'>ل</b>ا<span>م ع</span>لي</p>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=rtl>سلام علي</p>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=rtl><span>سل</span><span>ام</span> <span>ع</span>لي</p>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=rtl>سلام علي</p>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=ltr>س<b style='font-weight:normal'>ل</b>ا<span>م ع</span>لي</p>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=ltr>سلام علي</p>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=ltr><span>سل</span><span>ام</span> <span>ع</span>لي</p>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=ltr>سلام علي</p>)html"},
       {u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=rtl><span>سل</span><span>ام</span> <span>ع</span>لي abc س<b style='font-weight:normal'>ل</b>ا<span>م ع</span>لي</p>)html",
        u8R"html(<!DOCTYPE html><style>body{margin:0}p{margin:4px;font:32px 'Arial'}</style><p dir=rtl>سلام علي abc سلام علي</p>)html"}});
  }

  TEST_CASE(
    "FragmentPainting: image buttons without images and strokes scaled by an `<svg>` match the render tree's",
    "[FragmentPainting][svg-2:VectorEffectProperty]")
  {
    CheckScenesMatchRenderTree(
      "image-buttons-and-svg-strokes",
      {u8R"html(<!DOCTYPE html><style>body{margin:0;font:16px Arial}</style><input type=image><input type=image alt='abc'><input type=image style='width:50px;height:30px' alt=''>)html",
       u8R"html(<!DOCTYPE html><style>body{margin:0}</style><svg viewBox='0 0 50 40' width=200 height=160 style='vector-effect:non-scaling-stroke'><rect x=5 y=5 width=30 height=20 fill=pink stroke=teal stroke-width=4 /><g style='mix-blend-mode:multiply'><circle cx=30 cy=20 r=12 fill=orange stroke=navy stroke-width=3 /></g></svg>)html"});
  }
}
