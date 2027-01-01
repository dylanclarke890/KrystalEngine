#include "catch2/catch_test_macros.hpp"
#include "Krystal.Booey.Tests/RepaintFixture.hpp"
#include "Krystal.Booey.Tests/ViewTestUtils.hpp"
#include "Krystal.Booey/EngineTexture.hpp"
#include "Krystal.Booey/View.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Gfx.Tests/Golden.hpp"
#include "Krystal.Gfx.Tests/TestDevice.hpp"
#include "Krystal.Gfx/Render2D/Renderer2D.hpp"
#include "Krystal.Web/Animation/KeyframeEffect.hpp"
#include "Krystal.Web/Animation/Timelines/DocumentTimeline.hpp"
#include "Krystal.Web/Animation/WebAnimation.hpp"
#include "Krystal.Web/CSS/HighlightApi/Highlight.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Ranges/Range.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Geometry/DOMRect.hpp"
#include "Krystal.Web/Graphics/Layers/GraphicsLayer.hpp"
#include "Krystal.Web/HTML/Canvas/CanvasRenderingContext2D.hpp"
#include "Krystal.Web/HTML/Canvas/EngineTextureRenderingContext.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLDialogElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerBacking.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerCompositor.hpp"
#include "Krystal.Web/Rendering/RenderLayerModelObject.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace krys::boo::tests
{
  using namespace gfx::tests;
  using namespace std::chrono_literals;

  namespace
  {
    /// @brief Writes a 1x1 GIF of two frames, red then blue, 100ms each, repeating forever, to @p path.
    void WriteAnimatedGif(const std::filesystem::path &path)
    {
      const unsigned char gif[] = {
        71, 73,  70, 56, 57,  97, 1,  0,  1,  0,  129, 0,  0,  255, 0,  0,  0,  0, 0, 0, 0,   0,
        0,  0,   0,  33, 255, 11, 78, 69, 84, 83, 67,  65, 80, 69,  50, 46, 48, 3, 1, 0, 0,   0,
        33, 249, 4,  0,  10,  0,  0,  0,  44, 0,  0,   0,  0,  1,   0,  1,  0,  0, 8, 4, 0,   1,
        4,  4,   0,  33, 249, 4,  1,  10, 0,  1,  0,   44, 0,  0,   0,  0,  1,  0, 1, 0, 129, 0,
        0,  255, 0,  0,  0,   0,  0,  0,  0,  0,  0,   8,  4,  0,   1,  4,  4,  0, 59};
      std::ofstream image(path, std::ios::binary);
      image.write(reinterpret_cast<const char *>(gif), sizeof(gif));
    }

    /// @brief The layer in @p layer called what those of the box layout's are for the element @p id, or null.
    KRYS_NODISCARD web::GraphicsLayer *FindBoxLayer(web::GraphicsLayer &layer, const utf8_string &id) noexcept
    {
      if (layer.Name().ends_with(u8"#" + id))
      {
        return &layer;
      }
      for (const auto &child : layer.Children())
      {
        if (auto *found = FindBoxLayer(*child, id))
        {
          return found;
        }
      }
      return nullptr;
    }

    KRYS_NODISCARD bool UsesBoxLayout(View &view) noexcept
    {
      return view.Document().GetSettings().UsesBoxLayout;
    }

    /// @brief Whether the element @p id has a layer.
    KRYS_NODISCARD bool HasLayer(View &view, utf8_stringview id) noexcept
    {
      return UsesBoxLayout(view)
               ? FindBoxLayer(*view.Document().View()->UpdateFragmentLayers(), utf8_string(id)) != nullptr
               : view.Document().GetElementById(id)->Renderer()->IsComposited();
    }
  }

  TEST_CASE("View: repainting only the damage leaves no stale pixels", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;

    RepaintFixture fixture(320u, 240u);
    View view({320, 240});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>"
      u8"body { margin: 8px; font: 14px 'Liberation Sans'; background: #f4f4f4 }"
      u8"#box { width: 60px; height: 30px; background: red; border-radius: 6px; box-shadow: 2px 2px 6px "
      u8"#0008 }"
      u8"#box:hover { background: blue }"
      u8"#spin { position: absolute; left: 200px; top: 20px; width: 30px; height: 30px; background: teal }"
      u8"#scroller { width: 120px; height: 60px; overflow: auto; border: 1px solid black }"
      u8"#scroller div { height: 30px; background: linear-gradient(orange, purple) }"
      u8"#moved { position: absolute; left: 10px; top: 200px; width: 20px; height: 20px; background: green;"
      u8" outline: 2px solid black }"
      u8"</style>"
      u8"<div id=box></div><p id=text>Some text that changes.</p>"
      u8"<div id=spin></div><div id=scroller><div></div><div></div><div></div><div></div></div>"
      u8"<div id=moved></div><div id=list></div>");
    WaitForLoad(view);

    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&]
    {
      time += 16ms;
      (void)view.Update(time);
    };
    frame();
    CheckNoStalePixels(fixture, view, "first");

    auto &document = view.Document();
    auto set = [&](utf8_stringview id, utf8_stringview style)
    {
      auto element = document.GetElementById(id);
      REQUIRE(element);
      REQUIRE_FALSE(element->SetAttribute(u8"style", utf8_string(style)).HasException());
    };

    SECTION("changes one after another")
    {
      set(u8"box", u8"background: green");
      frame();
      CheckNoStalePixels(fixture, view, "colour");

      view.MouseMoved({20, 20});
      frame();
      CheckNoStalePixels(fixture, view, "hover");

      set(u8"box", u8"width: 120px");
      frame();
      CheckNoStalePixels(fixture, view, "wider");

      set(u8"box", u8"width: 40px; height: 50px");
      frame();
      CheckNoStalePixels(fixture, view, "narrower");

      auto text = document.GetElementById(u8"text");
      REQUIRE(text);
      REQUIRE_FALSE(
        text->TextContent(u8"Other, longer text that wraps onto a second line here.").HasException());
      frame();
      CheckNoStalePixels(fixture, view, "text");

      set(u8"spin", u8"transform: rotate(30deg)");
      frame();
      CheckNoStalePixels(fixture, view, "rotate");

      set(u8"spin", u8"transform: rotate(60deg) scale(1.5); opacity: 0.5");
      frame();
      CheckNoStalePixels(fixture, view, "rotate-again");

      set(u8"moved", u8"left: 150px; top: 180px");
      frame();
      CheckNoStalePixels(fixture, view, "moved");

      // Changes far apart in one frame are painted as separate rects.
      set(u8"moved", u8"left: 280px; top: 200px; background: purple");
      set(u8"box", u8"width: 40px; height: 50px; background: orange");
      frame();
      CheckNoStalePixels(fixture, view, "far-apart");

      set(u8"box", u8"display: none");
      frame();
      CheckNoStalePixels(fixture, view, "hidden");

      set(u8"box", u8"visibility: hidden");
      frame();
      CheckNoStalePixels(fixture, view, "shown-invisible");

      auto list = document.GetElementById(u8"list");
      REQUIRE(list);
      auto created = document.CreateElement(u8"span");
      REQUIRE_FALSE(created.HasException());
      auto inserted = created.ReleaseValue();
      REQUIRE_FALSE(inserted->TextContent(u8"inserted text").HasException());
      REQUIRE_FALSE(list->AppendChild(*inserted).HasException());
      frame();
      CheckNoStalePixels(fixture, view, "inserted");

      REQUIRE_FALSE(inserted->Remove().HasException());
      frame();
      CheckNoStalePixels(fixture, view, "removed");

      auto scroller = document.GetElementById(u8"scroller");
      REQUIRE(scroller);
      scroller->SetScrollTop(25);
      frame();
      CheckNoStalePixels(fixture, view, "scrolled");

      view.ScrollTo({0, 20});
      frame();
      CheckNoStalePixels(fixture, view, "page-scrolled");
    }

    SECTION("an animation")
    {
      set(u8"spin", u8"transition: transform 100ms linear; transform: rotate(90deg)");
      for (int32 i = 0; i < 8; ++i)
      {
        frame();
        CheckNoStalePixels(fixture, view, "animation-" + std::to_string(i));
      }
    }
  }

  TEST_CASE("View: starting to fade, stack or transform a box leaves no stale pixels", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    // The render tree leaves what's positioned in the box as it was. Documents share their settings.
    auto restore = MakeScopeExit([&, was = UsesBoxLayout(view)] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0 } .in { height: 30px; margin: 10px; background: #8ac }"
      u8".in i { left: 60px; top: 12px; width: 50px; height: 40px; background: #0a08 }"
      u8"#columns { columns: 2; height: 60px } #columns b { display: block; column-span: all;"
      u8" height: 10px; background: #a40 }</style>"
      u8"<div class=in id=plain></div>"
      u8"<div class=in id=relative><i style='position: relative; display: block'></i></div>"
      u8"<div class=in id=absolute><i style='position: absolute'></i></div>"
      u8"<div class=in id=fixed style='position: relative'><i style='position: fixed'></i></div>"
      u8"<div id=columns><div class=in id=spanned><b></b></div></div>");
    WaitForLoad(view);
    auto time = web::html::EventLoop::Current().Now() + 1s;
    const auto frame = [&]
    {
      time += 16ms;
      (void)view.Update(time);
    };
    frame();
    CheckNoStalePixels(fixture, view, "starts-first");
    for (const auto *id : {u8"plain", u8"relative", u8"absolute", u8"fixed", u8"spanned"})
    {
      auto element = view.Document().GetElementById(id);
      const auto kept = utf8_string(utf8_stringview(id) == u8"fixed" ? u8"position: relative; " : u8"");
      for (const auto *style :
           {u8"opacity: .5", u8"position: relative; z-index: 1", u8"position: relative; z-index: -1",
            u8"transform: translate(9px, 5px)", u8"rotate: 8deg", u8"scale: 1.2; opacity: .7",
            u8"filter: blur(2px)", u8"filter: invert(1)", u8"will-change: transform",
            u8"backdrop-filter: invert(1)"})
      {
        for (const auto &now : {kept + style, kept})
        {
          REQUIRE_FALSE(element->SetAttribute(u8"style", now).HasException());
          frame();
          const auto name = std::string(reinterpret_cast<const char *>(id)) + ": "
                            + std::string(reinterpret_cast<const char *>(now.c_str()));
          INFO(name);
          CheckNoStalePixels(fixture, view, "starts");
        }
      }
    }
  }

  TEST_CASE("View: a dialog's ::backdrop leaves no stale pixels", "[UI][GPU]")
  {
    RepaintFixture fixture(320u, 240u);
    View view({320, 240});
    view.LoadHTML(u8"<!DOCTYPE html><style>"
                  u8"body { margin: 0; background: #f4f4f4 }"
                  u8"#under { width: 200px; height: 100px; background: #118ab2 }"
                  u8"dialog { width: 60px; height: 40px; padding: 0; border: 0; background: #ffd166 }"
                  u8"dialog::backdrop { background: #ef476f80 }"
                  u8"dialog.changed::backdrop { background: #073b4c80; inset: 40px }"
                  u8"</style><div id=under></div><dialog id=d></dialog>");
    WaitForLoad(view);

    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&]
    {
      time += 16ms;
      (void)view.Update(time);
    };
    frame();
    CheckNoStalePixels(fixture, view, "closed");
    const auto closed = fixture.Painted(view);

    auto element = view.Document().GetElementById(u8"d");
    REQUIRE(element);
    auto &dialog = Downcast<web::HTMLDialogElement>(*element);

    REQUIRE_FALSE(dialog.ShowModal().HasException());
    frame();
    CheckNoStalePixels(fixture, view, "opened");
    const auto opened = fixture.Painted(view);
    CHECK(CompareImages(closed, opened, 2u).PixelsOver > 0u);

    // Its colour and its size change, with no change to the dialog's own box.
    REQUIRE_FALSE(dialog.SetAttribute(u8"class", u8"changed").HasException());
    frame();
    CheckNoStalePixels(fixture, view, "changed");
    CHECK(CompareImages(opened, fixture.Painted(view), 2u).PixelsOver > 0u);

    dialog.RemoveAttribute(u8"class");
    frame();
    CheckNoStalePixels(fixture, view, "changed back");

    dialog.Close();
    frame();
    CheckNoStalePixels(fixture, view, "closed again");
    CHECK(CompareImages(closed, fixture.Painted(view), 2u).PixelsOver == 0u);

    // It goes when the dialog is removed, too.
    REQUIRE_FALSE(dialog.ShowModal().HasException());
    frame();
    CheckNoStalePixels(fixture, view, "reopened");
    REQUIRE_FALSE(dialog.Remove().HasException());
    frame();
    CheckNoStalePixels(fixture, view, "removed");
    CHECK(CompareImages(closed, fixture.Painted(view), 2u).PixelsOver == 0u);
  }

  TEST_CASE("View: changes inside filters leave no stale pixels", "[UI][GPU]")
  {
    RepaintFixture fixture(320u, 240u);
    View view({320, 240});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>"
      u8"body { margin: 0; background: #f4f4f4 }"
      u8"div { position: absolute }"
      u8"#blurred { left: 20px; top: 20px; width: 80px; height: 80px; background: #073b4c; filter: blur(4px) "
      u8"}"
      u8"#inner { left: 20px; top: 20px; width: 20px; height: 20px; background: #ffd166 }"
      u8"#shadowed { left: 160px; top: 20px; width: 60px; height: 60px; background: #118ab2;"
      u8" filter: drop-shadow(6px 6px 4px #000a) }"
      u8"#tinted { left: 20px; top: 140px; width: 60px; height: 60px; background: #ef476f; filter: sepia(1) }"
      u8"</style>"
      u8"<div id=blurred><div id=inner></div></div><div id=shadowed></div><div id=tinted></div>");
    WaitForLoad(view);

    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&]
    {
      time += 16ms;
      (void)view.Update(time);
    };
    frame();
    CheckNoStalePixels(fixture, view, "filters-first");

    auto &document = view.Document();
    auto set = [&](utf8_stringview id, utf8_stringview style)
    {
      auto element = document.GetElementById(id);
      REQUIRE(element);
      REQUIRE_FALSE(element->SetAttribute(u8"style", utf8_string(style)).HasException());
    };

    // A change inside a blur repaints as far as the blur reaches.
    set(u8"inner", u8"background: #ef476f");
    frame();
    CheckNoStalePixels(fixture, view, "filters-inside-blur");

    set(u8"inner", u8"left: 50px; top: 50px");
    frame();
    CheckNoStalePixels(fixture, view, "filters-moved-inside-blur");

    // Changing the filter itself, and the box it filters.
    set(u8"blurred", u8"filter: blur(8px)");
    frame();
    CheckNoStalePixels(fixture, view, "filters-more-blur");

    set(u8"shadowed", u8"left: 200px; top: 60px");
    frame();
    CheckNoStalePixels(fixture, view, "filters-shadow-moved");

    set(u8"shadowed", u8"filter: drop-shadow(-10px 12px 2px #ef476f)");
    frame();
    CheckNoStalePixels(fixture, view, "filters-shadow-changed");

    set(u8"tinted", u8"filter: none");
    frame();
    CheckNoStalePixels(fixture, view, "filters-removed");

    set(u8"tinted", u8"filter: blur(3px) hue-rotate(90deg)");
    frame();
    CheckNoStalePixels(fixture, view, "filters-added");

    set(u8"blurred", u8"filter: none");
    frame();
    CheckNoStalePixels(fixture, view, "filters-blur-removed");

    // A filter animating.
    set(u8"shadowed", u8"transition: filter 100ms linear; filter: drop-shadow(0 0 12px #073b4c) blur(2px)");
    for (int32 i = 0; i < 8; ++i)
    {
      frame();
      CheckNoStalePixels(fixture, view, "filters-animation-" + std::to_string(i));
    }
  }

  TEST_CASE("View: the page is composited where the host draws it", "[UI][GPU]")
  {
    RepaintFixture fixture(100u, 80u);
    View view({100, 50});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0; background: #e9ecf2 }"
                  u8"div { position: absolute; left: 20px; top: 10px; width: 30px; height: 30px }</style>"
                  u8"<div style='background: #073b4c; filter: blur(2px)'></div>");
    WaitForLoad(view);
    (void)view.Update(web::html::EventLoop::Current().Now());

    // Below a 30 pixel header: the page moves down with the host's transform, and nothing is drawn above it.
    auto atTop = fixture.Painted(view);
    auto belowHeader = fixture.PaintedAt(view, {0.f, 30.f});
    uint32 moved = 0u;
    uint32 aboveHeader = 0u;
    for (uint32 y = 0u; y < 80u; ++y)
    {
      for (uint32 x = 0u; x < 100u; ++x)
      {
        const auto &pixel = belowHeader.Pixels[y * 100u + x];
        if (y < 30u)
        {
          aboveHeader += pixel[3] != 0u ? 1u : 0u;
        }
        else if (pixel != atTop.Pixels[(y - 30u) * 100u + x])
        {
          ++moved;
        }
      }
    }
    CHECK(aboveHeader == 0u);
    CHECK(moved == 0u);
  }

  TEST_CASE("View: composited images at fractional positions paint as the whole page does", "[UI][GPU]")
  {
    const auto directory = std::filesystem::temp_directory_path() / "krystal-ui-composited-images-test";
    std::filesystem::create_directories(directory);
    std::filesystem::copy_file(GoldenDirectory() / "scenes" / "images" / "photo.jpg", directory / "photo.jpg",
                               std::filesystem::copy_options::overwrite_existing);
    {
      // Images with filters composite with the image as their layer's contents; the layers sit at whole
      // pixels and the images 0.4 pixels into them.
      std::ofstream page(directory / "page.html", std::ios::binary);
      page << "<!DOCTYPE html><style>body { margin: 0; background: white }"
              "img { position: absolute; top: 10px; width: 20px; height: 20px; filter: saturate(2) }</style>"
              "<img src=photo.jpg style='left: 10.4px'><img src=photo.jpg style='left: 40.4px; "
              "border-radius: 6px'>";
    }

    RepaintFixture fixture(80u, 40u);
    View view({80, 40});
    REQUIRE(view.LoadFile(directory / "page.html").has_value());
    WaitForLoad(view);
    (void)view.Update(web::html::EventLoop::Current().Now());
    CheckNoStalePixels(fixture, view, "fractional-images");

    std::filesystem::remove_all(directory);
  }

  TEST_CASE("View: composited scrollers at fractional positions paint as the whole page does", "[UI][GPU]")
  {
    // The scroller's layers sit at whole pixels, its contents 0.4 pixels into them, scrolled or not.
    RepaintFixture fixture(120u, 100u);
    View view({120, 100});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; background: white }"
      u8"#scroller { position: absolute; left: 10.4px; top: 10.4px; width: 80px; height: 60px; "
      u8"overflow: auto; scrollbar-width: none; border-radius: 8px; background: #f7f8fb }"
      u8".row { height: 15.3px; border-bottom: 1px solid #222; background: #06d6a0 }</style>"
      u8"<div id=scroller><div class=row></div><div class=row></div><div class=row></div>"
      u8"<div class=row></div><div class=row></div><div class=row></div><div class=row></div></div>");
    WaitForLoad(view);
    auto time = web::html::EventLoop::Current().Now() + 1s;
    time += 16ms;
    (void)view.Update(time);
    auto scroller = view.Document().GetElementById(u8"scroller");
    REQUIRE(HasLayer(view, u8"scroller"));
    CheckNoStalePixels(fixture, view, "fractional-scroller");

    // Scrolled so no row's border crosses a rounded corner, whose edge pixels can differ slightly (see
    // KNOWN-ISSUES.md).
    scroller->SetScrollTop(34);
    time += 16ms;
    (void)view.Update(time);
    CheckNoStalePixels(fixture, view, "fractional-scroller-scrolled");
  }

  TEST_CASE("View: changes beside filters leave no stale pixels", "[UI][GPU]")
  {
    const auto directory = std::filesystem::temp_directory_path() / "krystal-ui-beside-filters-test";
    std::filesystem::create_directories(directory);
    WriteAnimatedGif(directory / "spin.gif");
    {
      // An animated image between a blurred box and a drop-shadowed one, and a box whose shadow, on hover,
      // reaches over the blur.
      std::ofstream page(directory / "page.html", std::ios::binary);
      page << "<!DOCTYPE html><style>body { margin: 0; background: #f4f4f4 } div, img { position: absolute }"
              "#blurred { left: 20px; top: 20px; width: 60px; height: 40px; background: #073b4c; filter: "
              "blur(4px) }"
              "#shadowed { left: 120px; top: 20px; width: 60px; height: 40px; background: #118ab2;"
              " filter: drop-shadow(6px 6px 4px #000a) }"
              "#gif { left: 90px; top: 30px; width: 20px; height: 20px }"
              "#hover { left: 40px; top: 70px; width: 40px; height: 20px; background: #ffd166 }"
              "#hover:hover { box-shadow: 0 -20px 12px #ef476f }</style>"
              "<div id=blurred></div><div id=shadowed></div><img id=gif src=spin.gif><div id=hover></div>";
    }

    RepaintFixture fixture(200u, 100u);
    View view({200, 100});
    REQUIRE(view.LoadFile(directory / "page.html").has_value());
    WaitForLoad(view);
    auto time = web::html::EventLoop::Current().Now();
    auto frame = [&](MonotonicTime::duration delta)
    {
      time += delta;
      (void)view.Update(time);
      (void)fixture.Painted(view);
    };
    frame(16ms);
    frame(16ms);
    CheckNoStalePixels(fixture, view, "beside-filters-first");

    for (int32 i = 0; i < 4; ++i)
    {
      frame(100ms);
      CheckNoStalePixels(fixture, view, "beside-filters-image-" + std::to_string(i));
    }

    view.MouseMoved({60, 80});
    frame(16ms);
    CheckNoStalePixels(fixture, view, "beside-filters-hover");
    view.MouseMoved({190, 90});
    frame(16ms);
    CheckNoStalePixels(fixture, view, "beside-filters-unhover");

    std::filesystem::remove_all(directory);
  }

  namespace
  {
    /// @brief The page as composited: tracks the repaints of the view's own layer (the render view's, or the
    /// box layout's first), which holds what isn't composited by itself.
    class TrackedRepaints
    {
    private:
      View &_view;

    public:
      explicit TrackedRepaints(View &view) noexcept : _view(view)
      {
        Compositor().SetTracksRepaints(true);
      }

      ~TrackedRepaints() noexcept
      {
        Compositor().SetTracksRepaints(false);
      }

      KRYS_NODISCARD web::RenderLayerCompositor &Compositor() const noexcept
      {
        return _view.Frame().View()->GetRenderViewForUpdate()->Compositor();
      }

      KRYS_NODISCARD web::GraphicsLayer &ViewLayer() const
      {
        if (UsesBoxLayout(_view))
        {
          auto &root = *_view.Document().View()->UpdateFragmentLayers();
          REQUIRE_FALSE(root.Children().empty());
          // A page that scrolls has a layer of its own, in what clips it.
          for (const auto &clip : root.Children())
          {
            for (const auto &layer : clip->Children())
            {
              if (layer->Name() == u8"html")
              {
                return *layer;
              }
            }
          }
          return *root.Children().front();
        }
        return *_view.Frame().View()->GetRenderViewForUpdate()->Layer()->Backing()->GetGraphicsLayer();
      }

      void Reset() noexcept
      {
        if (!UsesBoxLayout(_view))
        {
          Compositor().ResetTrackedRepaintRects();
          return;
        }
        const auto reset = [](this auto &self, web::GraphicsLayer &layer) -> void
        {
          layer.ResetTrackedRepaints();
          for (const auto &child : layer.Children())
          {
            self(*child);
          }
        };
        reset(*_view.Document().View()->UpdateFragmentLayers());
      }

      /// @brief The graphics layer of the composited element @p id.
      KRYS_NODISCARD web::GraphicsLayer &LayerOf(utf8_stringview id) const
      {
        if (UsesBoxLayout(_view))
        {
          auto *found = FindBoxLayer(*_view.Document().View()->UpdateFragmentLayers(), utf8_string(id));
          REQUIRE(found);
          return *found;
        }
        auto element = _view.Document().GetElementById(id);
        auto *layer = krys::Downcast<web::RenderLayerModelObject>(*element->Renderer()).Layer();
        krys_assert(layer && layer->Backing());
        return *layer->Backing()->GetGraphicsLayer();
      }

      /// @brief The layer holding what the composited element @p id scrolls.
      KRYS_NODISCARD web::GraphicsLayer &ScrolledContentsOf(utf8_stringview id) const
      {
        if (UsesBoxLayout(_view))
        {
          auto *layer = FindBoxLayer(*_view.Document().View()->UpdateFragmentLayers(), utf8_string(id));
          REQUIRE(layer);
          return *layer;
        }
        auto element = _view.Document().GetElementById(id);
        auto *layer = krys::Downcast<web::RenderLayerModelObject>(*element->Renderer()).Layer();
        krys_assert(layer && layer->Backing() && layer->Backing()->ScrolledContentsLayer());
        return *layer->Backing()->ScrolledContentsLayer();
      }

      /// @brief The bounds of the view layer's repaints since the last reset, in the layer's coordinates.
      KRYS_NODISCARD RectF Bounds() const noexcept
      {
        return Bounds(ViewLayer());
      }

      /// @brief The bounds of @p layer's repaints since the last reset, in its coordinates.
      KRYS_NODISCARD static RectF Bounds(web::GraphicsLayer &layer) noexcept
      {
        auto text = layer.LayerTreeAsText({web::LayerTreeAsTextOptions::IncludeRepaintRects,
                                           web::LayerTreeAsTextOptions::IncludeRootLayerProperties});
        // Only the layer's own rects: its children's come after "(children".
        text = text.substr(0, text.find(u8"(children"));
        RectF bounds;
        for (size_t at = text.find(u8"(rect "); at != utf8_string::npos; at = text.find(u8"(rect ", at + 1))
        {
          float x = 0;
          float y = 0;
          float width = 0;
          float height = 0;
          std::istringstream rect(std::string(reinterpret_cast<const char *>(text.c_str()) + at + 6));
          rect >> x >> y >> width >> height;
          REQUIRE(rect);
          bounds.Unite(RectF(x, y, width, height));
        }
        return bounds;
      }
    };
  }

  namespace
  {
    /// @brief Checks that @p bounds, what @p view repainted, is @p changed: the box layout repaints 8 pixels
    /// more on each side, for what's drawn past the edges of boxes.
    void CheckRepainted(View &view, const RectF &bounds, const RectF &changed)
    {
      if (!UsesBoxLayout(view))
      {
        CHECK(bounds == changed);
        return;
      }
      auto most = changed;
      most.Inflate(8);
      CHECK(bounds.Contains(changed));
      CHECK(most.Contains(bounds));
    }
  }

  TEST_CASE("View: scrolling moves the painted page and leaves no stale pixels", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;

    RepaintFixture fixture(240u, 160u);
    View view({240, 160});
    bool fixedBackground = false;

    SECTION("a fixed header and an animation")
    {
      view.LoadHTML(
        u8"<!DOCTYPE html><style>"
        u8"body { margin: 0; font: 14px 'Liberation Sans' }"
        u8"#header { position: fixed; top: 0; left: 0; right: 0; height: 24px; background: #222c; color: "
        u8"white }"
        u8".row { height: 30px; border-bottom: 1px solid #888; background: linear-gradient(90deg, #fde, "
        u8"#def) }"
        u8"#spin { position: absolute; left: 150px; top: 100px; width: 30px; height: 30px; background: teal;"
        u8" animation: turn 1s linear infinite }"
        u8"@keyframes turn { to { transform: rotate(360deg) } }"
        u8"</style><div id=header>Header</div>"
        u8"<div class=row>1</div><div class=row>2</div><div class=row>3</div><div class=row>4</div>"
        u8"<div class=row>5</div><div class=row>6</div><div class=row>7</div><div class=row>8</div>"
        u8"<div class=row>9</div><div class=row>10</div><div class=row>11</div><div class=row>12</div>"
        u8"<div id=spin></div>");
      WaitForLoad(view);
    }

    SECTION("a fixed background")
    {
      fixedBackground = true;
      view.LoadHTML(u8"<!DOCTYPE html><style>"
                    u8"body { margin: 0; height: 600px;"
                    u8" background: linear-gradient(#f88, #88f) fixed }"
                    u8"p { margin: 40px 10px; font: 14px 'Liberation Sans' }"
                    u8"</style><p>One</p><p>Two</p><p>Three</p><p>Four</p><p>Five</p><p>Six</p>");
      WaitForLoad(view);
    }

    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&]
    {
      time += 16ms;
      (void)view.Update(time);
    };
    frame();
    CheckNoStalePixels(fixture, view, "scroll-first");
    if (UsesBoxLayout(view))
    {
      // Its layers are made as it's painted, so one takes the animation over a frame later.
      frame();
      (void)fixture.Painted(view);
      frame();
      (void)fixture.Painted(view);
    }
    // A fixed background moves against the contents, so scrolling repaints all of them.
    CHECK(view.Frame().View()->UseSlowRepaints() == fixedBackground);
    // A fixed header has a layer of its own, which stays put as the page's layer moves.
    if (!fixedBackground)
    {
      CHECK(HasLayer(view, u8"header"));
    }

    TrackedRepaints repaints(view);
    for (int32 step = 1; step <= 6; ++step)
    {
      // Down in steps of different sizes, then back up; twice in one frame on the third step.
      auto y = step <= 4 ? step * 23 : (8 - step) * 31;
      repaints.Reset();
      view.ScrollTo({0, y});
      if (step == 3)
      {
        view.ScrollTo({0, y + 7});
      }
      frame();
      CHECK(repaints.Bounds().IsEmpty() != fixedBackground);
      CheckNoStalePixels(fixture, view, "scroll-" + std::to_string(step));
    }
  }

  TEST_CASE("View: a backdrop that nothing changes under isn't painted again", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; overflow: hidden } div { position: absolute; width: 60px; "
      u8"height: 60px } .glass { clip-path: circle(25px); backdrop-filter: blur(4px); top: 20px } i { "
      u8"position: absolute; left: 30px; top: 40px; width: 9px; height: 9px; background: red "
      u8"}</style><i id=under></i><div class=glass style='left: 10px'></div><div class=glass style='left: "
      u8"220px'></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    TrackedRepaints tracked(view);
    tracked.Reset();
    view.Document().GetElementById(u8"under")->SetAttribute(u8"style", u8"background: blue");
    view.UpdateRendering();
    const auto repainted = tracked.Bounds();
    INFO(repainted.X() << "," << repainted.Y() << " " << repainted.Width() << "x" << repainted.Height());
    // All of the one that it's under.
    CHECK(repainted.X() <= 10.f);
    CHECK(repainted.MaxX() >= 70.f);
    CHECK(repainted.MaxX() < 200.f);
  }

  TEST_CASE("View: scrolling a page paints only the fixed backgrounds on it again", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; height: 2000px } div { position: absolute; left: 10px; top: "
      u8"60px; width: 60px; height: 50px; background: linear-gradient(red, blue) fixed "
      u8"}</style><div></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    TrackedRepaints tracked(view);
    tracked.Reset();
    view.Document().View()->SetScrollPosition({0, 20});
    view.UpdateRendering();
    // On the page, whose layer scrolls the rest.
    const auto repainted = tracked.Bounds();
    INFO(repainted.X() << "," << repainted.Y() << " " << repainted.Width() << "x" << repainted.Height());
    CHECK(repainted.Contains(RectF(10, 60, 60, 50)));
    CHECK(repainted.Width() < 100.f);
    CHECK(repainted.Height() < 90.f);
  }

  TEST_CASE("View: a change whose place isn't known leaves the layers that it's not in alone", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>.layer { position: absolute; left: 200px; top: 140px; width: 40px; height: "
      u8"40px; "
      u8"background: navy; will-change: transform } #row { display: flex } #row div { flex: 1 "
      u8"}</style><body id=body><div class=layer id=apart></div><div style='mask: linear-gradient(black, "
      u8"transparent)'><p "
      u8"id=masked>masked</p></div><div id=row><div><b id=bar style='display: block; width: 20px; height: "
      u8"9px'></b></div><div style='position: relative'><i class=layer style='left: 9px'></i></div></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    TrackedRepaints tracked(view);
    const auto check = [&](utf8_stringview id, const char8_t *style)
    {
      INFO(reinterpret_cast<const char *>(utf8_string(id).c_str()));
      tracked.Reset();
      view.Document().GetElementById(id)->SetAttribute(u8"style", style);
      view.UpdateRendering();
      CHECK_FALSE(tracked.Bounds().IsEmpty());
      CHECK(TrackedRepaints::Bounds(tracked.LayerOf(u8"apart")).IsEmpty());
      // What waits to be painted whole takes no note of less.
      (void)fixture.Painted(view);
    };
    check(u8"masked", u8"background: red");
    // The row has a layer that moves.
    check(u8"bar", u8"display: block; width: 200px; height: 9px; background: red");
    // The canvas is under it.
    check(u8"body", u8"background: silver");
  }

  TEST_CASE("View: highlights are only painted again as they change", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>::highlight(mark) { background: gold; text-shadow: 9px 12px red } .own { "
      u8"will-change: transform }</style><p id=one>some text here</p><p id=two class=own>more text "
      u8"here</p><p "
      u8"id=other>other</p>");
    WaitForLoad(view);
    auto &document = view.Document();
    const auto textOf = [&](utf8_stringview id) -> web::Node &
    {
      return *document.GetElementById(id)->FirstChild();
    };
    auto range = document.CreateRange();
    REQUIRE_FALSE(range->SetStart(textOf(u8"one"), 2).HasException());
    REQUIRE_FALSE(range->SetEnd(textOf(u8"one"), 6).HasException());
    document.GetHighlightRegistry().Set(u8"mark",
                                        web::Highlight::Create({Ref<web::dom::AbstractRange>(range)}));
    view.UpdateRendering();
    (void)fixture.Painted(view);
    TrackedRepaints tracked(view);
    tracked.Reset();
    view.UpdateRendering();
    CHECK(tracked.Bounds().IsEmpty());
    const auto check = [&](const char *step)
    {
      INFO(step);
      view.UpdateRendering();
      const auto kept = fixture.Painted(view);
      document.View()->RepaintEntireView();
      view.UpdateRendering();
      CHECK(CompareImages(kept, fixture.Painted(view), 1u).PixelsOver == 0u);
    };
    document.GetElementById(u8"other")->SetAttribute(u8"style", u8"color: green");
    check("something else");
    REQUIRE_FALSE(range->SetEnd(textOf(u8"one"), 12).HasException());
    check("the range is longer");
    REQUIRE_FALSE(range->SetEnd(textOf(u8"two"), 6).HasException());
    check("it goes on in a layer");
    document.GetElementById(u8"one")->SetAttribute(u8"style", u8"color: blue");
    check("what's highlighted changes");
    document.GetHighlightRegistry().Clear();
    check("it's gone");
  }

  TEST_CASE("View: only what's drawn with SVG that changes is painted again", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0 } div { position: absolute; width: 60px; height: 50px; "
      u8"background: teal; will-change: transform }</style><svg width=80 height=40><mask id=m><rect id=shape "
      u8"width=40 height=30 fill=white /></mask><rect width=9 height=9 /></svg><svg width=80 height=40><g "
      u8"mask=url(#m)><rect width=70 height=35 fill=red /></g></svg><div id=user style='left: 9px; top: "
      u8"60px; "
      u8"mask: url(#m)'></div><div id=apart style='left: 150px; top: 60px'></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    TrackedRepaints tracked(view);
    for (const auto *width : {u8"20", u8"55"})
    {
      tracked.Reset();
      view.Document().GetElementById(u8"shape")->SetAttribute(u8"width", width);
      view.UpdateRendering();
      CHECK_FALSE(tracked.Bounds().IsEmpty());
      CHECK(TrackedRepaints::Bounds(tracked.LayerOf(u8"apart")).IsEmpty());
      const auto kept = fixture.Painted(view);
      view.Document().View()->RepaintEntireView();
      view.UpdateRendering();
      CHECK(CompareImages(kept, fixture.Painted(view), 1u).PixelsOver == 0u);
    }
  }

  TEST_CASE("View: a layout of the whole page paints only what it changed again", "[UI][GPU]")
  {
    RepaintFixture fixture(300u, 200u);
    View view({300, 200});
    auto restore =
      MakeScopeExit([&, was = view.Document().GetSettings().UsesBoxLayout] { view.SetUsesBoxLayout(was); });
    view.SetUsesBoxLayout(true);
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0 } p { margin: 0; height: 30px; background: silver } #float { "
      u8"float: right; width: 40px; height: 10px; background: red } #apart { position: absolute; left: "
      u8"200px; "
      u8"top: 140px; width: 40px; height: 40px; background: navy; will-change: transform "
      u8"}</style><p>one</p><div id=in style='height: 40px'><div id=float></div>two</div><p>three</p><div "
      u8"id=apart></div>");
    WaitForLoad(view);
    view.UpdateRendering();
    (void)fixture.Painted(view);
    (void)view.Document().View()->TakeChangedArea();
    TrackedRepaints tracked(view);
    tracked.Reset();
    // A float has all of it laid out.
    view.Document().GetElementById(u8"float")->SetAttribute(u8"style", u8"height: 25px");
    view.UpdateRendering();
    const auto repainted = tracked.Bounds();
    INFO(repainted.X() << "," << repainted.Y() << " " << repainted.Width() << "x" << repainted.Height());
    CHECK(repainted.Contains(RectF(260, 30, 40, 25)));
    CHECK(repainted.Y() >= 10.f);
    // With room for text, but not the paragraph after it.
    CHECK(repainted.MaxY() < 116.f);
    CHECK(TrackedRepaints::Bounds(tracked.LayerOf(u8"apart")).IsEmpty());
  }

  TEST_CASE("View: repaints the rect that changed", "[UI][GPU]")
  {
    RepaintFixture fixture(200u, 100u);
    View view({200, 100});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0 } #box { width: 50px; height: 50px; background: red }"
      u8"#box:hover { background: blue }"
      u8"#spin { position: absolute; left: 100px; top: 20px; width: 20px; height: 20px; background: teal }"
      u8"#tall { height: 500px }</style><div id=box></div><div id=spin></div><div id=tall></div>");
    WaitForLoad(view);
    auto time = web::html::EventLoop::Current().Now() + 1s;
    // A frame as the host runs it: an update, then a paint if the page asks for one.
    auto frame = [&]
    {
      time += 16ms;
      bool updated = view.Update(time);
      if (view.NeedsPaint())
      {
        (void)fixture.Painted(view);
      }
      return updated;
    };
    (void)frame();
    (void)frame();
    TrackedRepaints repaints(view);
    repaints.Reset();

    // A still page needs no update or paint, and repaints nothing.
    CHECK_FALSE(frame());
    CHECK_FALSE(view.NeedsPaint());
    CHECK(repaints.Bounds().IsEmpty());

    SECTION("a colour")
    {
      auto box = view.Document().GetElementById(u8"box");
      REQUIRE_FALSE(box->SetAttribute(u8"style", u8"background: green").HasException());
      CHECK(frame());
      CheckRepainted(view, repaints.Bounds(), RectF(0, 0, 50, 50));
    }

    SECTION("hovering")
    {
      view.MouseMoved({10, 10});
      CHECK(frame());
      CheckRepainted(view, repaints.Bounds(), RectF(0, 0, 50, 50));
    }

    SECTION("scrolling moves the layers and repaints nothing")
    {
      view.ScrollTo({0, 30});
      (void)frame();
      CHECK(repaints.Bounds().IsEmpty());
    }

    SECTION("a transform")
    {
      auto spin = view.Document().GetElementById(u8"spin");
      REQUIRE_FALSE(spin->SetAttribute(u8"style", u8"transform: rotate(45deg)").HasException());
      CHECK(frame());
      auto bounds = repaints.Bounds();
      // The box before and after turning: about 28 pixels across, around its centre (110, 30).
      const auto margin = UsesBoxLayout(view) ? 12.f : 0.f;
      CHECK(RectF(94 - margin, 14 - margin, 32 + 2 * margin, 32 + 2 * margin).Contains(bounds));
      CHECK(bounds.Contains(RectF(100, 20, 20, 20)));
    }
  }

  TEST_CASE("View: scrolling a box moves its layers and repaints nothing", "[UI][GPU]")
  {
    RepaintFixture fixture(200u, 160u);
    View view({200, 160});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; background: #f4f4f4 }"
      u8"#scroller { margin: 10px; width: 140px; height: 100px; overflow: auto; background: white }"
      u8".row { height: 30px; border-bottom: 1px solid #888; background: linear-gradient(90deg, #fde, #def) }"
      u8"#blurred { margin: 10px; width: 40px; height: 20px; background: #073b4c; filter: blur(2px) }"
      u8"</style><div id=scroller><div class=row></div><div class=row></div><div id=blurred></div>"
      u8"<div class=row></div><div class=row></div><div class=row id=changed></div><div class=row></div>"
      u8"<div class=row></div><div class=row></div><div class=row></div><div class=row></div>"
      u8"<div class=row></div><div class=row></div><div class=row></div><div class=row></div></div>");
    WaitForLoad(view);
    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&]
    {
      time += 16ms;
      (void)view.Update(time);
      (void)fixture.Painted(view);
    };
    frame();
    frame();
    TrackedRepaints repaints(view);
    auto scroller = view.Document().GetElementById(u8"scroller");
    REQUIRE(HasLayer(view, u8"scroller"));
    CheckNoStalePixels(fixture, view, "box-scroll-first");

    // Down in steps of different sizes, past the tiles painted at first, then back up; the blurred box,
    // composited inside the scrolled contents, moves with them.
    for (int32 y : {25, 60, 140, 300, 90, 0})
    {
      repaints.Reset();
      scroller->SetScrollTop(y);
      frame();
      CHECK(repaints.Bounds().IsEmpty());
      CHECK(repaints.Bounds(repaints.LayerOf(u8"scroller")).IsEmpty());
      CHECK(repaints.Bounds(repaints.ScrolledContentsOf(u8"scroller")).IsEmpty());
      CheckNoStalePixels(fixture, view, "box-scroll-" + std::to_string(y));
    }

    // A change inside the scrolled box repaints it where it is in the scrolled contents.
    scroller->SetScrollTop(70);
    frame();
    auto changed = view.Document().GetElementById(u8"changed");
    REQUIRE_FALSE(changed->SetAttribute(u8"style", u8"background: #06d6a0").HasException());
    frame();
    CheckNoStalePixels(fixture, view, "box-scroll-changed");
  }

  TEST_CASE("View: sticky headers stay in view and leave no stale pixels", "[UI][GPU]")
  {
    RepaintFixture fixture(200u, 160u);
    View view({200, 160});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; background: #f4f4f4 }"
      u8"h2 { position: sticky; top: 0; margin: 0; height: 20px; background: #073b4c }"
      u8"section { height: 150px; background: linear-gradient(#fde, #def) }"
      u8"#scroller { margin: 10px; width: 140px; height: 80px; overflow: auto; background: white }"
      u8"#scroller h3 { position: sticky; top: 0; margin: 0; height: 16px; background: #ef476f }"
      u8".row { height: 30px; border-bottom: 1px solid #888 }</style>"
      u8"<section><h2></h2></section>"
      u8"<div id=scroller><h3></h3><div class=row></div><div class=row></div><div class=row></div>"
      u8"<div class=row></div><div class=row></div><div class=row></div></div>"
      u8"<section><h2></h2></section><section><h2></h2></section>");
    WaitForLoad(view);
    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&]
    {
      time += 16ms;
      (void)view.Update(time);
      (void)fixture.Painted(view);
    };
    frame();
    frame();
    CheckNoStalePixels(fixture, view, "sticky-first");

    // The view: its sections' headers stick in turn (repainted, as they don't composite).
    for (int32 y : {40, 120, 200, 310, 90})
    {
      view.ScrollTo({0, y});
      frame();
      CheckNoStalePixels(fixture, view, "sticky-view-" + std::to_string(y));
    }

    // The box scrolls on layers: its header composites and stays at its top without repainting.
    view.ScrollTo({0, 0});
    frame();
    auto scroller = view.Document().GetElementById(u8"scroller");
    auto header = view.Document().QuerySelector(u8"#scroller h3").ReleaseValue();
    REQUIRE((UsesBoxLayout(view) || header->Renderer()->IsComposited()));
    TrackedRepaints repaints(view);
    for (int32 y : {20, 75, 10})
    {
      repaints.Reset();
      scroller->SetScrollTop(y);
      frame();
      CHECK(repaints.Bounds().IsEmpty());
      CHECK(repaints.Bounds(repaints.ScrolledContentsOf(u8"scroller")).IsEmpty());
      CheckNoStalePixels(fixture, view, "sticky-box-" + std::to_string(y));
    }
  }

  TEST_CASE("View: boxes that follow a scrolled anchor leave no stale pixels", "[UI][GPU]")
  {
    RepaintFixture fixture(200u, 160u);
    View view({200, 160});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; background: #f4f4f4 }"
      u8"#scroller { width: 120px; height: 100px; overflow: auto; background: white }"
      u8".row { height: 30px; border-bottom: 1px solid #888 }"
      u8"#anchor { width: 40px; height: 20px; background: gold; anchor-name: --a }"
      u8".follows { position: absolute; position-anchor: --a; width: 30px; height: 14px }</style>"
      u8"<div id=scroller><div class=row></div><div class=row></div><div id=anchor></div><div "
      u8"class=row></div>"
      u8"<div class=row></div><div class=row></div><div class=row></div></div>"
      u8"<div class=follows style='left: anchor(right); top: anchor(top); background: teal'></div>"
      u8"<div class=follows style='position-area: bottom right; background: coral'></div>");
    WaitForLoad(view);
    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&]
    {
      time += 16ms;
      (void)view.Update(time);
      (void)fixture.Painted(view);
    };
    frame();
    frame();
    CheckNoStalePixels(fixture, view, "anchored-first");
    auto scroller = view.Document().GetElementById(u8"scroller");
    for (int32 y : {10, 40, 5})
    {
      scroller->SetScrollTop(y);
      frame();
      CheckNoStalePixels(fixture, view, "anchored-" + std::to_string(y));
    }
  }

  TEST_CASE("View: scrolling under a fixed backdrop repaints nothing", "[UI][GPU]")
  {
    const utf8_string page =
      u8"<!DOCTYPE html><style>body { margin: 0; height: 600px;"
      u8" background: repeating-linear-gradient(45deg, #073b4c 0 6px, #ffd166 6px 12px, #ef476f 12px 18px) }"
      u8"#glass { position: fixed; left: 20px; top: 20px; width: 64px; height: 64px; border-radius: 12px;"
      u8" background: rgba(255, 255, 255, 0.2); backdrop-filter: blur(4px) saturate(1.5) }</style>"
      u8"<div id=glass></div>";
    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&](View &view, RepaintFixture &fixture)
    {
      time += 16ms;
      (void)view.Update(time);
      return fixture.Painted(view);
    };

    RepaintFixture fixture(200u, 160u);
    View view({200, 160});
    view.LoadHTML(utf8_string(page));
    WaitForLoad(view);
    (void)frame(view, fixture);
    REQUIRE(HasLayer(view, u8"glass"));
    TrackedRepaints repaints(view);

    for (int32 y : {7, 30, 95})
    {
      repaints.Reset();
      view.ScrollTo({0, y});
      auto painted = frame(view, fixture);
      CHECK(repaints.Bounds().IsEmpty());
      CHECK(repaints.Bounds(repaints.LayerOf(u8"glass")).IsEmpty());

      // The whole repaint doesn't draw backdrops, so the frame is compared with a fresh view of the page at
      // the same scroll position: the backdrop shows what's beneath it now.
      View fresh({200, 160});
      fresh.LoadHTML(utf8_string(page));
      WaitForLoad(fresh);
      (void)frame(fresh, fixture);
      fresh.ScrollTo({0, y});
      auto expected = frame(fresh, fixture);
      auto comparison = CompareImages(painted, expected, 2u);
      INFO("scrolled to " << y << ": largest difference " << comparison.LargestDifference << ", "
                          << comparison.PixelsOver << " pixels over 2");
      CHECK(comparison.PixelsOver == 0u);
    }
  }

  TEST_CASE("View: composited masks and clip paths paint as the whole page does", "[UI][GPU]")
  {
    RepaintFixture fixture(240u, 120u);
    View view({240, 120});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; background: #f4f4f4 }"
      u8"div { position: absolute; width: 56px; height: 56px; will-change: transform;"
      u8" background: linear-gradient(135deg, #ef476f, #ffd166 50%, #118ab2) }"
      u8"div > div { left: 32px; top: 32px; width: 40px; height: 40px; background: #073b4c; will-change: "
      u8"auto }"
      u8"#masked { left: 16px; top: 24px; mask-image: linear-gradient(90deg, black 40%, transparent);"
      u8" transform: translateX(0) }"
      u8"#clipped { left: 96px; top: 24px; clip-path: circle(45%) }"
      u8"#both { left: 168px; top: 24px; filter: blur(1px);"
      u8" mask-image: radial-gradient(circle, black 50%, transparent 52%) }</style>"
      u8"<div id=masked><div></div></div><div id=clipped><div></div></div><div id=both><div></div></div>");
    WaitForLoad(view);
    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&]
    {
      time += 16ms;
      (void)view.Update(time);
      (void)fixture.Painted(view);
    };
    frame();
    frame();
    for (auto id : {u8"masked", u8"clipped", u8"both"})
    {
      auto *renderer = view.Document().GetElementById(id)->Renderer();
      REQUIRE((UsesBoxLayout(view) || renderer->IsComposited()));
      CHECK((UsesBoxLayout(view)
             || krys::Downcast<web::RenderLayerModelObject>(*renderer).Layer()->HasCompositedMask()));
    }
    // A mask layer's edges are antialiased as the mask image or clip path painted into it, then applied to
    // the layer's (its edges' coverage counting again on a turned layer): edge pixels may differ a little
    // from the whole repaint, nothing else.
    auto checkMasked = [&](const std::string &step)
    {
      auto painted = fixture.Painted(view);
      auto repainted = fixture.Repainted(view);
      auto comparison = CompareImages(painted, repainted, 2u);
      auto edges = CompareImages(painted, repainted, 80u);
      INFO(step << ": largest difference " << comparison.LargestDifference << ", " << comparison.PixelsOver
                << " pixels over 2");
      CHECK(comparison.PixelsOver < 200u);
      CHECK(edges.PixelsOver == 0u);
    };
    checkMasked("composited-masks");

    // Moving a masked layer moves its mask with it, and repaints nothing (it had a transform, which keeps its
    // layout).
    TrackedRepaints repaints(view);
    repaints.Reset();
    auto masked = view.Document().GetElementById(u8"masked");
    REQUIRE_FALSE(
      masked->SetAttribute(u8"style", u8"transform: translate(4px, 10px) rotate(10deg)").HasException());
    frame();
    CHECK(repaints.Bounds().IsEmpty());
    CHECK(repaints.Bounds(repaints.LayerOf(u8"masked")).IsEmpty());
    checkMasked("composited-masks-moved");
  }

  TEST_CASE("View: changing a composited layer's opacity, transform or filter repaints nothing", "[UI][GPU]")
  {
    RepaintFixture fixture(200u, 100u);
    View view({200, 100});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; background: #f4f4f4 }"
      u8"#blurred { position: absolute; left: 30px; top: 20px; width: 40px; height: 40px;"
      u8" background: #073b4c; filter: blur(2px); opacity: 0.9; transform: translateX(1px) }</style>"
      u8"<p>Text beside it</p><div id=blurred></div>");
    WaitForLoad(view);
    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&]
    {
      time += 16ms;
      (void)view.Update(time);
      (void)fixture.Painted(view);
    };
    frame();
    TrackedRepaints repaints(view);
    repaints.Reset();

    // Each change keeps the layer's stacking context and containing block, which would need a layout.
    auto blurred = view.Document().GetElementById(u8"blurred");
    auto change = [&](utf8_stringview style)
    {
      REQUIRE_FALSE(blurred->SetAttribute(u8"style", utf8_string(style)).HasException());
      frame();
      CHECK(repaints.Bounds().IsEmpty());
      CHECK(repaints.Bounds(repaints.LayerOf(u8"blurred")).IsEmpty());
      CheckNoStalePixels(fixture, view, "composited-change");
    };

    SECTION("opacity")
    {
      change(u8"opacity: 0.5");
    }

    SECTION("transform")
    {
      change(u8"transform: translateX(20px) rotate(10deg)");
    }

    SECTION("filter")
    {
      // The same blur, so the layer keeps its size.
      change(u8"filter: blur(2px) sepia(1)");
    }
  }

  TEST_CASE("View: animations of composited properties repaint nothing", "[UI][GPU]")
  {
    RepaintFixture fixture(200u, 100u);
    View view({200, 100});
    auto load = [&](utf8_stringview animation)
    {
      utf8_string markup =
        u8"<!DOCTYPE html><style>body { margin: 0 } @keyframes fade { from { opacity: 0 } to { opacity: 1 } }"
        u8"@keyframes spin { from { transform: rotate(0) } to { transform: rotate(90deg) } }"
        u8"@keyframes tint { from { filter: grayscale(0) } to { filter: grayscale(1) } }"
        u8"@keyframes turn { from { rotate: 0deg } to { rotate: 90deg } }"
        u8"@keyframes frost { from { backdrop-filter: invert(0) } to { backdrop-filter: invert(1) } }"
        u8"#box { margin: 20px; width: 30px; height: 20px; background: teal; animation: ";
      markup += animation;
      markup += u8" }</style><div id=box></div>";
      view.LoadHTML(krys::move(markup));
      WaitForLoad(view);
    };
    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&]
    {
      time += 16ms;
      bool updated = view.Update(time);
      (void)fixture.Painted(view);
      return updated;
    };
    // Each frame of an animation running on the box's layer: no rendering update, no repaints, but a paint.
    auto checkLayerAnimates = [&](const std::string &step)
    {
      (void)frame();
      (void)frame();
      if (UsesBoxLayout(view))
      {
        // Its layers are made as it's painted, so one takes the animation over a frame later.
        (void)frame();
      }
      TrackedRepaints repaints(view);
      REQUIRE(HasLayer(view, u8"box"));
      for (int32 i = 0; i < 3; ++i)
      {
        repaints.Reset();
        CHECK_FALSE(frame());
        CHECK(view.NeedsPaint());
        CHECK(repaints.Bounds().IsEmpty());
        CHECK(repaints.Bounds(repaints.LayerOf(u8"box")).IsEmpty());
      }
      // The composited frame shows the animated value (comparing resolves the page's style, so it comes
      // last).
      CheckNoStalePixels(fixture, view, step);
    };

    SECTION("opacity")
    {
      load(u8"fade 1s linear infinite");
      checkLayerAnimates("layer-opacity");
    }

    SECTION("transform")
    {
      load(u8"spin 1s linear infinite");
      checkLayerAnimates("layer-transform");
    }

    SECTION("filter")
    {
      load(u8"tint 1s linear infinite");
      checkLayerAnimates("layer-filter");
    }

    SECTION("rotate")
    {
      load(u8"turn 1s linear infinite");
      checkLayerAnimates("layer-rotate");
    }

    SECTION("backdrop-filter")
    {
      load(u8"frost 1s linear infinite");
      checkLayerAnimates("layer-backdrop-filter");
    }

    SECTION("it ends")
    {
      load(u8"fade 100ms linear");
      for (int32 i = 0; i < 12; ++i)
      {
        (void)frame();
      }
      CHECK_FALSE(view.NeedsPaint());
      CheckNoStalePixels(fixture, view, "layer-animation-ended");
    }
  }

  TEST_CASE("View: an animated image asks for a rendering update for each frame", "[UI][GPU]")
  {
    const auto directory = std::filesystem::temp_directory_path() / "krystal-ui-animated-image-test";
    std::filesystem::create_directories(directory);
    {
      WriteAnimatedGif(directory / "spin.gif");
      std::ofstream page(directory / "page.html", std::ios::binary);
      page << "<!DOCTYPE html><img id=img src=spin.gif>";
    }

    RepaintFixture fixture(200u, 100u);
    View view({200, 100});
    REQUIRE(view.LoadFile(directory / "page.html").has_value());
    WaitForCommit(view);
    view.UpdateRendering();
    auto now = web::html::EventLoop::Current().Now();
    // The load completes; painting the image starts its animation. The host paints after each update.
    CHECK(view.Update(now));
    (void)fixture.Painted(view);
    CHECK_FALSE(view.Update(now + 50ms));
    // Each new frame asks for a rendering update.
    CHECK(view.Update(now + 100ms));
    (void)fixture.Painted(view);
    CHECK_FALSE(view.Update(now + 150ms));
    CHECK(view.Update(now + 200ms));

    std::filesystem::remove_all(directory);
  }

  TEST_CASE("View: dragging a selection leaves no stale pixels", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;

    RepaintFixture fixture(240u, 160u);
    View view({240, 160});
    view.LoadHTML(u8"<!DOCTYPE html><style>"
                  u8"body { margin: 8px; font: 14px/18px 'Liberation Sans' }"
                  u8"p { margin: 0 0 6px } .box { margin: 0 20px; padding: 4px; background: #def }"
                  u8"::selection { background: #f80; color: white }"
                  u8"</style><p>The first paragraph wraps onto a second line here.</p>"
                  u8"<div class=box><p>A nested block, with its own gaps.</p></div><p>The last one.</p>");
    WaitForLoad(view);

    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&]
    {
      time += 16ms;
      (void)view.Update(time);
    };
    frame();
    CheckNoStalePixels(fixture, view, "selection-first");

    TrackedRepaints repaints(view);
    view.MousePressed({10, 14}, pal::MouseButton::Left);
    frame();
    // Down through the lines, then back up, each move repainting what the selection gained or lost.
    const PointI points[] = {{120, 14}, {60, 32}, {100, 60}, {40, 90}, {200, 90}, {80, 32}, {30, 14}};
    int32 step = 0;
    for (const auto &point : points)
    {
      repaints.Reset();
      view.MouseMoved(point);
      frame();
      CHECK_FALSE(repaints.Bounds().IsEmpty());
      CheckNoStalePixels(fixture, view, "selection-drag-" + std::to_string(++step));
    }
    view.MouseMoved({200, 90});
    view.MouseReleased({200, 90}, pal::MouseButton::Left);
    frame();
    CHECK(view.Document().Selection().IsRange());
    CheckNoStalePixels(fixture, view, "selection-released");

    // Losing focus repaints the selection in the inactive colours, and a click clears it.
    repaints.Reset();
    view.SetFocused(false);
    frame();
    CheckNoStalePixels(fixture, view, "selection-inactive");
    view.SetFocused(true);
    // Inside the selection, and far enough from the press that started it not to count as a double click.
    view.MousePressed({60, 32}, pal::MouseButton::Left);
    view.MouseReleased({60, 32}, pal::MouseButton::Left);
    frame();
    CHECK_FALSE(view.Document().Selection().IsRange());
    CheckNoStalePixels(fixture, view, "selection-cleared");
  }

  TEST_CASE("View: a blinking caret repaints only itself and leaves no stale pixels", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;

    RepaintFixture fixture(240u, 120u);
    View view({240, 120});
    view.LoadHTML(u8"<!DOCTYPE html><style>"
                  u8"body { margin: 8px; font: 14px/18px 'Liberation Sans' }"
                  u8"#e { padding: 4px; background: #def; caret-color: #c00 }"
                  u8"</style><div id=e contenteditable>Click to place the caret here.</div>");
    WaitForLoad(view);

    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&](MonotonicTime::duration delta)
    {
      time += delta;
      (void)view.Update(time);
    };
    frame(16ms);
    CheckNoStalePixels(fixture, view, "caret-first");

    // A click places the caret and focuses the editing host.
    view.MousePressed({40, 20}, pal::MouseButton::Left);
    view.MouseReleased({40, 20}, pal::MouseButton::Left);
    frame(16ms);
    auto &selection = view.Document().Selection();
    REQUIRE(selection.IsCaret());
    CHECK(view.Document().FocusedElement() == view.Document().GetElementById(u8"e").get());
    CheckNoStalePixels(fixture, view, "caret-placed");

    // Each blink repaints the caret's rect alone.
    auto caret = RectF(selection.AbsoluteCaretBounds());
    TrackedRepaints repaints(view);
    for (int32 blink = 1; blink <= 3; ++blink)
    {
      repaints.Reset();
      frame(550ms);
      auto bounds = repaints.Bounds();
      CHECK_FALSE(bounds.IsEmpty());
      CHECK(bounds.Width() <= caret.Width() + 2);
      CHECK(bounds.Height() <= caret.Height() + 2);
      CHECK(bounds.Intersects(caret));
      CheckNoStalePixels(fixture, view, "caret-blink-" + std::to_string(blink));
    }

    // The arrows move it, repainting where it was, if it shows, and where it is.
    frame(550ms);
    repaints.Reset();
    CHECK(view.KeyPressed(pal::Key::RightArrow, {}));
    frame(16ms);
    CHECK(repaints.Bounds().Width() > caret.Width() + 2);
    CHECK(RectF(selection.AbsoluteCaretBounds()).X() > caret.X());
    CheckNoStalePixels(fixture, view, "caret-moved");
  }

  TEST_CASE("View: dragging a selection past the edge scrolls", "[UI][GPU]")
  {
    static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
    (void)fonts;

    View view({240, 160});
    view.LoadHTML(u8"<!DOCTYPE html><style>body { margin: 0; font: 14px/20px 'Liberation Sans' }</style>"
                  u8"<p>1</p><p>2</p><p>3</p><p>4</p><p>5</p><p>6</p><p>7</p><p>8</p><p>9</p><p>10</p>"
                  u8"<p>11</p><p>12</p><p>13</p><p>14</p><p>15</p><p>16</p><p>17</p><p>18</p>");
    WaitForLoad(view);
    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&](std::chrono::milliseconds step)
    {
      time += step;
      (void)view.Update(time);
    };
    frame(16ms);

    view.MousePressed({5, 30}, pal::MouseButton::Left);
    view.MouseMoved({5, 150});
    view.MouseMoved({5, 200});
    // The autoscroll timer scrolls toward the mouse every 50ms while it's held below the view.
    for (int32 i = 0; i < 10; ++i)
    {
      frame(50ms);
    }
    CHECK(view.ScrollPosition().Y() > 0);
    auto scrolled = view.ScrollPosition().Y();

    // Releasing stops it.
    view.MouseReleased({5, 200}, pal::MouseButton::Left);
    for (int32 i = 0; i < 4; ++i)
    {
      frame(50ms);
    }
    CHECK(view.ScrollPosition().Y() == scrolled);
    CHECK(view.Document().Selection().IsRange());
  }

  TEST_CASE("View: a texture canvas redraws its texture without repainting the page", "[UI][GPU]")
  {
    RepaintFixture fixture(200u, 100u);
    View view({200, 100});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; background: #f4f4f4 }</style><p>Text beside it</p>"
      u8"<canvas id=canvas width=4 height=2 style='width: 80px; height: 40px'></canvas>");
    WaitForLoad(view);
    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&]
    {
      time += 16ms;
      (void)view.Update(time);
      return fixture.Painted(view);
    };
    (void)frame();

    // A 4 by 2 texture of one colour, which the host draws into.
    auto &device = fixture.Device();
    auto texture = device.CreateTexture({.Format = gfx::TextureFormat::BGRA8Unorm,
                                         .Width = 4u,
                                         .Height = 2u,
                                         .Usage = gfx::TextureUsage::Sampled,
                                         .DebugName = u8"Repaint.EngineTexture"});
    REQUIRE(texture.has_value());
    auto fill = [&](uint32 argb)
    {
      List<uint32> pixels(8u, argb);
      device.WriteTexture(*texture, gfx::TextureRegion::Whole2D(4u, 2u),
                          {reinterpret_cast<const byte *>(pixels.data()), pixels.size() * sizeof(uint32)});
    };
    fill(0xFF'33'66'99u);

    auto canvas = view.Document().GetElementById(u8"canvas");
    auto context = Downcast<web::HTMLCanvasElement>(*canvas).GetContext(
      web::html::EngineTextureRenderingContext::ContextType);
    REQUIRE(context);
    auto &textureContext = Downcast<web::html::EngineTextureRenderingContext>(*context);
    textureContext.SetTexture(EngineTexture::Create(*texture, {4, 2}));
    auto before = frame();
    // Composited and painted the whole page again, which draws the texture as an image, the page is the
    // same.
    CheckNoStalePixels(fixture, view, "texture-canvas");

    TrackedRepaints repaints(view);
    repaints.Reset();

    // The host draws into the texture and says so: only the canvas's contents are redrawn.
    fill(0xFF'EE'77'33u);
    textureContext.TextureChanged();
    auto after = frame();
    CHECK(repaints.Bounds().IsEmpty());
    auto &canvasLayer = repaints.LayerOf(u8"canvas");
    CHECK_FALSE(canvasLayer.DrawsContent());
    CHECK(repaints.Bounds(canvasLayer) == canvasLayer.ContentsRect());
    auto changed = CompareImages(before, after, 2u);
    CHECK(changed.PixelsOver == 80u * 40u);
    CheckNoStalePixels(fixture, view, "texture-canvas-changed");

    textureContext.SetTexture(nullptr);
    (void)frame();
    device.Destroy(*texture);
  }

  TEST_CASE("View: a 2D canvas redraws its contents without repainting the page", "[UI][GPU]")
  {
    RepaintFixture fixture(200u, 100u);
    View view({200, 100});
    view.LoadHTML(
      u8"<!DOCTYPE html><style>body { margin: 0; background: #f4f4f4 }</style><p>Text beside it</p>"
      u8"<canvas id=canvas width=40 height=20 style='width: 80px; height: 40px'></canvas>");
    WaitForLoad(view);
    auto time = web::html::EventLoop::Current().Now() + 1s;
    auto frame = [&]
    {
      time += 16ms;
      (void)view.Update(time);
      return fixture.Painted(view);
    };
    (void)frame();

    auto &canvas = Downcast<web::HTMLCanvasElement>(*view.Document().GetElementById(u8"canvas"));
    auto context = canvas.GetContext2d();
    REQUIRE(context);
    context->SetFillStyle(web::DOMString(u8"#336699"));
    context->FillRect(0, 0, 40, 20);
    auto before = frame();
    // Composited and painted the whole page again, which draws the canvas's texture as an image, the page is
    // the same.
    CheckNoStalePixels(fixture, view, "2d-canvas");

    TrackedRepaints repaints(view);
    repaints.Reset();

    // Drawing redraws only the canvas's contents.
    context->SetFillStyle(web::DOMString(u8"#ee7733"));
    context->FillRect(0, 0, 40, 20);
    auto after = frame();
    CHECK(repaints.Bounds().IsEmpty());
    auto &canvasLayer = repaints.LayerOf(u8"canvas");
    CHECK_FALSE(canvasLayer.DrawsContent());
    CHECK(repaints.Bounds(canvasLayer) == canvasLayer.ContentsRect());
    auto changed = CompareImages(before, after, 2u);
    CHECK(changed.PixelsOver == 80u * 40u);
    CheckNoStalePixels(fixture, view, "2d-canvas-changed");
  }
}
