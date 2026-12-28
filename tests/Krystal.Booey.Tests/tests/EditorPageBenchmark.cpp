#include "catch2/catch_test_macros.hpp"
#include "Krystal.Booey.Tests/ViewTestUtils.hpp"
#include "Krystal.Booey/View.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Editor/PageAnimations.hpp"
#include "Krystal.Editor/PageCanvas2D.hpp"
#include "Krystal.Editor/PageCube.hpp"
#include "Krystal.Editor/PageObservers.hpp"
#include "Krystal.Gfx.Tests/Golden.hpp"
#include "Krystal.Gfx.Tests/TestDevice.hpp"
#include "Krystal.Gfx/Render2D/Renderer2D.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Geometry/DOMRect.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>

namespace krys::boo::tests
{
  using namespace gfx::tests;

  namespace
  {
    constexpr auto EditorPageSize = SizeI(1'280, 800);

    /// @brief How many times fewer frames are made in Debug, or how much further apart they scroll.
#ifdef NDEBUG
    constexpr int32 DebugShare = 1;
#else
    constexpr int32 DebugShare = 4;
#endif

    /// @brief The milliseconds a frame spent in each stage, and where the page was scrolled to.
    struct EditorFrame
    {
      std::string Scene;
      int32 ScrollY {0};
      double Update {0};
      double Paint {0};
      double Submit {0};
    };

    /// @brief The editor's page as the editor shows it, with what the editor animates in it, drawn at 60 Hz
    /// into a target.
    class EditorPage
    {
      KRYS_NON_COPY_MOVABLE(EditorPage);

    private:
      UniquePtr<gfx::Device> _device {CreateTestDevice(gfx::DeviceDesc {}.TransientMemoryPerFrame)};
      UniquePtr<gfx::Renderer2D> _renderer;
      gfx::TextureHandle _target;
      MonotonicTime::duration _time {};

    public:
      UniquePtr<View> Page;

    private:
      UniquePtr<editor::PageAnimations> _animations;
      UniquePtr<editor::PageObservers> _observers;
      UniquePtr<editor::PageCanvas2D> _canvas2D;
      UniquePtr<editor::PageCube> _cube;
      std::ofstream _output;

    public:
      explicit EditorPage(const std::filesystem::path &output) : _output(output)
      {
        _output << "scene,scroll,update,paint,submit\n";
        static const auto fonts = View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR});
        (void)fonts;
        auto renderer = gfx::Renderer2D::Create(*_device);
        REQUIRE(renderer.has_value());
        _renderer = krys::move(*renderer);
        const auto target = _device->CreateTexture(
          {.Format = gfx::TextureFormat::RGBA8Unorm,
           .Width = static_cast<uint32>(EditorPageSize.Width()),
           .Height = static_cast<uint32>(EditorPageSize.Height()),
           .Usage = EnumSet<gfx::TextureUsage> {gfx::TextureUsage::RenderTarget, gfx::TextureUsage::Sampled},
           .DebugName = u8"Editor page"});
        REQUIRE(target.has_value());
        _target = *target;
      }

      ~EditorPage() noexcept
      {
        Close();
        _device->Destroy(_target);
      }

      void Close() noexcept
      {
        _cube = nullptr;
        _canvas2D = nullptr;
        _observers = nullptr;
        _animations = nullptr;
        Page = nullptr;
      }

      /// @brief Opens the page, timing how long it takes to be parsed, its first frame, its other files, and
      /// its first frame with those.
      void Open()
      {
        using namespace std::chrono;
        Close();
        const auto path = GoldenDirectory() / ".." / ".." / ".." / "Krystal.Editor" / "pages" / "index.html";
        const auto start = steady_clock::now();
        Page = CreateUnique<View>(EditorPageSize);
        REQUIRE(Page->LoadFile(path).has_value());
        WaitForCommit(*Page);
        _time = web::html::EventLoop::Current().Now();
        Add({"open: parse", 0, MillisecondsSince(start), 0, 0});
        Draw("open: first frame");
        const auto loading = steady_clock::now();
        WaitForLoad(*Page);
        _time = std::max(_time, web::html::EventLoop::Current().Now());
        Add({"open: images and fonts", 0, MillisecondsSince(loading), 0, 0});
        auto &document = Page->Document();
        _observers = CreateUnique<editor::PageObservers>(document);
        _animations = CreateUnique<editor::PageAnimations>(document);
        _cube = CreateUnique<editor::PageCube>(document, *_device);
        _canvas2D = CreateUnique<editor::PageCanvas2D>(document);
        Draw("open: first frame with images");
        Add({"open: all of it", 0, MillisecondsSince(start), 0, 0});
      }

      /// @brief Makes a frame as the editor does.
      void Draw(const std::string &scene)
      {
        DrawAfter(scene, [] {});
      }

      /// @brief As above, after @p change, whose time is part of the frame's.
      void DrawAfter(const std::string &scene, const auto &change)
      {
        using namespace std::chrono;
        constexpr auto step = duration_cast<MonotonicTime::duration>(microseconds {16'667});
        _time += step;
        if (_cube)
        {
          _cube->Update(1.f / 60.f);
          _canvas2D->Update(1.f / 60.f);
        }
        auto frame = EditorFrame {.Scene = scene};
        const auto start = steady_clock::now();
        change();
        Page->Update(_time);
        frame.Update = MillisecondsSince(start);

        _device->BeginFrame();
        auto &commands = _device->GetCommandBuffer();
        if (_cube)
        {
          _cube->Render(commands);
        }
        const auto painting = steady_clock::now();
        _renderer->Begin(commands, {.Texture = _target,
                                    .Width = static_cast<uint32>(EditorPageSize.Width()),
                                    .Height = static_cast<uint32>(EditorPageSize.Height()),
                                    .Format = gfx::TextureFormat::RGBA8Unorm,
                                    .ClearColour = Array<float, 4> {0.933f, 0.945f, 0.965f, 1.f}});
        Page->Paint(*_renderer);
        _renderer->End();
        frame.Paint = MillisecondsSince(painting);
        const auto submitting = steady_clock::now();
        _device->Submit(commands);
        _device->EndFrame();
        frame.Submit = MillisecondsSince(submitting);
        frame.ScrollY = ScrollY();
        Add(frame);
      }

      KRYS_NODISCARD int32 ScrollY() const
      {
        return Page->Document().View()->GetScrollPosition().Y();
      }

      KRYS_NODISCARD Ref<web::Element> Find(web::DOMStringView selector) const
      {
        auto found = Page->Document().QuerySelector(selector);
        REQUIRE_FALSE(found.HasException());
        auto element = found.ReleaseValue();
        REQUIRE(element);
        return ShareRef(*element);
      }

      /// @brief Scrolls the first element that @p selector matches to the middle of the view.
      void ShowInMiddle(web::DOMStringView selector)
      {
        const auto rect = Find(selector)->GetBoundingClientRect();
        const auto middle = ScrollY() + rect->Y() + rect->Height() / 2;
        Page->ScrollTo({0, std::max(static_cast<int32>(middle) - EditorPageSize.Height() / 2, 0)});
      }

    private:
      void Add(const EditorFrame &frame)
      {
        // As it goes, so that a scene that takes too long can be seen to.
        _output << std::format("\"{}\",{},{:.4f},{:.4f},{:.4f}", frame.Scene, frame.ScrollY, frame.Update,
                               frame.Paint, frame.Submit)
                << std::endl;
      }

      KRYS_NODISCARD static double MillisecondsSince(std::chrono::steady_clock::time_point start)
      {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
      }
    };

    /// @brief Runs the editor's page through what it's used for, and writes what each frame took to
    /// `editor-page-<name>.csv`, by the golden output, for `tools/editor_page_benchmark.py` to sum up.
    void BenchmarkEditorPage(const std::string &name, bool usesBoxLayout)
    {
      const auto path = GoldenOutputDirectory() / ".." / std::format("editor-page-{}.csv", name);
      EditorPage editor(path);
      auto &settings = web::Settings::Default();
      const auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
      settings.UsesBoxLayout = usesBoxLayout;
      // The last one opened is the one that's used.
      for (auto pass = 0; pass < (DebugShare == 1 ? 6 : 3); ++pass)
      {
        editor.Open();
      }
      const auto run = [&](const std::string &scene, int32 frames)
      {
        // What scrolling there set going, such as images loading, isn't part of it.
        for (auto frame = 0; frame < 20 / DebugShare; ++frame)
        {
          editor.Draw("settling");
        }
        for (auto frame = 0; frame < frames / DebugShare; ++frame)
        {
          editor.Draw(scene);
        }
      };
      run("at the top, nothing changing", 120);

      // As fast as a hard flick of the wheel, from one end to the other and back.
      constexpr auto pixelsPerFrame = 40 * DebugShare;
      const auto scrollTo = [&](const std::string &scene, int32 step)
      {
        for (auto last = -1; last != editor.ScrollY();)
        {
          last = editor.ScrollY();
          editor.DrawAfter(scene, [&] { editor.Page->ScrollTo({0, last + step}); });
        }
      };
      scrollTo("scrolling down, first time", pixelsPerFrame);
      run("at the bottom", 120);
      scrollTo("scrolling back up", -pixelsPerFrame);
      scrollTo("scrolling down again", pixelsPerFrame);

      const auto watch = [&](const std::string &scene, web::DOMStringView selector)
      {
        editor.ShowInMiddle(selector);
        run(scene, 120);
      };
      watch("animation: spinner and dots", u8".dots");
      // It waits for its play button.
      Downcast<web::HTMLElement>(*editor.Find(u8"#anim-play")).Click();
      watch("animation: the ball", u8"#animation-card");
      watch("animation: SVG", u8"#svg-animated");
      watch("live 3D view", u8"#cube");
      watch("live chart", u8"#chart");

      // The cards that come in as they're scrolled to, back and forth over them.
      editor.ShowInMiddle(u8"#reveal-2");
      run("settling", 20);
      const auto reveal = editor.ScrollY();
      for (auto frame = 0; frame < 240; frame += DebugShare)
      {
        const auto phase = frame % 120;
        const auto offset = (phase < 60 ? phase : 120 - phase) * 10 - 300;
        editor.DrawAfter("animation: scroll-driven cards",
                         [&] { editor.Page->ScrollTo({0, reveal + offset}); });
      }

      const auto hover = [&](const std::string &scene, web::DOMStringView selector)
      {
        editor.ShowInMiddle(selector);
        run("settling", 20);
        const auto rect = editor.Find(selector)->GetBoundingClientRect();
        const auto over = PointI(static_cast<int32>(rect->X() + rect->Width() / 2),
                                 static_cast<int32>(rect->Y() + rect->Height() / 2));
        for (auto pass = 0; pass < (DebugShare == 1 ? 6 : 2); ++pass)
        {
          for (auto frame = 0; frame < 30; ++frame)
          {
            editor.DrawAfter(scene,
                             [&]
                             {
                               if (!frame && pass % 2)
                               {
                                 editor.Page->MouseLeft();
                               }
                               else if (!frame)
                               {
                                 editor.Page->MouseMoved(over);
                               }
                             });
          }
        }
      };
      hover("transition: bars", u8".bar");
      hover("transition: filters", u8".filters");

      editor.Page->ScrollTo({0, 0});
      run("settling", 20);
      for (auto frame = 0; frame < 40; frame += DebugShare)
      {
        editor.DrawAfter("resizing the window",
                         [&]
                         {
                           const auto narrower = frame < 20 ? frame : 40 - frame;
                           editor.Page->Resize(
                             {EditorPageSize.Width() - narrower * 10, EditorPageSize.Height()});
                         });
      }

      WARN("wrote " << path.lexically_normal().string());
    }
  }

  // Hidden: run each on its own, so that neither gets what the other left in caches.
  TEST_CASE("Benchmark: the editor's page from the render tree", "[UI][GPU][.editor-page-old]")
  {
    BenchmarkEditorPage("old", false);
  }

  TEST_CASE("Benchmark: the editor's page from the box layout", "[UI][GPU][.editor-page-new]")
  {
    BenchmarkEditorPage("new", true);
  }
}
