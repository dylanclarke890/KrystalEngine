#include "catch2/catch_test_macros.hpp"
#include "Krystal.Booey.Tests/RepaintFixture.hpp"
#include "Krystal.Booey.Tests/ViewTestUtils.hpp"
#include "Krystal.Booey/View.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Gfx.Tests/Golden.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSStyleProperties.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/StyledElement.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Page/Settings.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <print>
#include <random>
#include <sstream>
#include <string>

namespace krys::boo::tests
{
  using namespace gfx::tests;

  namespace
  {
    /// @brief What to do, and what it needs to do it.
    using PerformanceStep = List<std::string>;

    /// @brief One of WebKit's performance tests, as tools/webkit_performance_tests.py lists it.
    struct PerformanceScene
    {
      std::string Name;
      std::string Path;
      SizeI ViewSize;

      /// @brief What's done once the page has opened, which isn't timed.
      List<PerformanceStep> Setup;

      /// @brief What's timed, each on its own, one after the other and then over again.
      List<List<PerformanceStep>> Runs;
    };

    struct PerformanceListing
    {
      bool UsesBoxLayout {false};

      /// @brief Whether pictures are painted, rather than anything timed.
      bool PaintsPictures {false};

      std::filesystem::path Output;
      List<PerformanceScene> Scenes;
    };

    KRYS_NODISCARD utf8_string AsUTF8(const std::string &text)
    {
      return utf8_string(text.begin(), text.end());
    }

    KRYS_NODISCARD std::filesystem::path AsPath(const std::string &text)
    {
      return std::filesystem::path(AsUTF8(text));
    }

    KRYS_NODISCARD PerformanceListing ReadPerformanceListing(const std::filesystem::path &path)
    {
      PerformanceListing listing;
      std::ifstream file {path};
      REQUIRE(file);
      for (std::string line; std::getline(file, line);)
      {
        PerformanceStep fields;
        std::stringstream text {line};
        for (std::string field; std::getline(text, field, '\t');)
        {
          fields.push_back(field);
        }
        // An empty last field, which getline leaves out.
        if (line.ends_with('\t'))
        {
          fields.push_back({});
        }
        INFO(line.substr(0, 200));
        REQUIRE(!fields.empty());
        if (fields[0] == "engine")
        {
          listing.UsesBoxLayout = fields.at(1) == "new";
        }
        else if (fields[0] == "pictures")
        {
          listing.PaintsPictures = true;
        }
        else if (fields[0] == "output")
        {
          listing.Output = AsPath(fields.at(1));
        }
        else if (fields[0] == "scene")
        {
          listing.Scenes.push_back({.Name = fields.at(1),
                                    .Path = fields.at(2),
                                    .ViewSize = {std::stoi(fields.at(3)), std::stoi(fields.at(4))},
                                    .Setup = {},
                                    .Runs = {}});
        }
        else if (fields[0] == "run")
        {
          REQUIRE(!listing.Scenes.empty());
          listing.Scenes.back().Runs.emplace_back();
        }
        else
        {
          REQUIRE(!listing.Scenes.empty());
          auto &scene = listing.Scenes.back();
          (scene.Runs.empty() ? scene.Setup : scene.Runs.back()).push_back(krys::move(fields));
        }
      }
      return listing;
    }

    /// @brief One of the pages, opened, and what its script would do to it.
    class PerformancePage
    {
      KRYS_NON_COPY_MOVABLE(PerformancePage);

    private:
      const PerformanceListing &_listing;
      const PerformanceScene &_scene;
      RepaintFixture _fixture;
      UniquePtr<View> _view;

      /// @brief What `detach` took out of the page, and what it was in.
      RefPtr<web::Element> _detached;
      RefPtr<web::Node> _detachedFrom;

      int32 _pictures {0};

    public:
      PerformancePage(const PerformanceListing &listing, const PerformanceScene &scene)
          : _listing(listing), _scene(scene),
            // It has room for the page turned on its side.
            _fixture(static_cast<uint32>(std::max(scene.ViewSize.Width(), scene.ViewSize.Height())),
                     static_cast<uint32>(std::max(scene.ViewSize.Width(), scene.ViewSize.Height())),
                     256ull * 1'024 * 1'024)
      {
      }

      /// @brief Opens the page again.
      /// @return How many milliseconds it took to load, and then to make its first frame.
      Pair<double, double> Open()
      {
        _detached = nullptr;
        _detachedFrom = nullptr;
        _view = nullptr;
        const auto start = std::chrono::steady_clock::now();
        _view = CreateUnique<View>(_scene.ViewSize);
        REQUIRE(_view->LoadFile(AsPath(_scene.Path)).has_value());
        WaitForLoad(*_view);
        const auto loading = MillisecondsSince(start);
        const auto firstFrame = _fixture.FrameCost(*_view);
        // Fonts and images that laying it out asked for.
        for (int32 pass = 0; pass < 4; ++pass)
        {
          web::html::EventLoop::Current().RunUntilIdle();
          (void)_fixture.FrameCost(*_view);
        }
        return {loading, firstFrame};
      }

      /// @brief Takes @p steps.
      /// @return How many milliseconds they took, without the GPU's work.
      double Take(const List<PerformanceStep> &steps)
      {
        auto cost = 0.0;
        for (const auto &step : steps)
        {
          if (step[0] == "picture")
          {
            if (_listing.PaintsPictures)
            {
              Picture();
            }
          }
          else if (step[0] == "frame")
          {
            cost += _fixture.FrameCost(*_view);
          }
          else
          {
            const auto start = std::chrono::steady_clock::now();
            Take(step);
            cost += MillisecondsSince(start);
          }
        }
        return cost;
      }

    private:
      KRYS_NODISCARD static double MillisecondsSince(std::chrono::steady_clock::time_point start)
      {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
      }

      KRYS_NODISCARD Ref<web::Element> Find(const std::string &selector) const
      {
        INFO(_scene.Name << ": " << selector);
        auto found = _view->Document().QuerySelector(AsUTF8(selector));
        REQUIRE_FALSE(found.HasException());
        auto element = found.ReleaseValue();
        REQUIRE(element);
        return ShareRef(*element);
      }

      void Take(const PerformanceStep &step)
      {
        const auto &action = step[0];
        if (action == "style")
        {
          auto &style = Downcast<web::StyledElement>(*Find(step.at(1))).Style();
          REQUIRE_FALSE(style.SetProperty(AsUTF8(step.at(2)), AsUTF8(step.at(3)), {}).HasException());
        }
        else if (action == "attribute")
        {
          const auto name = web::DOMStringAtom(AsUTF8(step.at(2)));
          REQUIRE_FALSE(Find(step.at(1))->SetAttribute(name, AsUTF8(step.at(3))).HasException());
        }
        else if (action == "text")
        {
          REQUIRE_FALSE(Find(step.at(1))->TextContent(AsUTF8(step.at(2))).HasException());
        }
        else if (action == "append-text")
        {
          auto text = _view->Document().CreateTextNode(AsUTF8(step.at(2)));
          REQUIRE_FALSE(Find(step.at(1))->AppendChild(*text).HasException());
        }
        else if (action == "detach")
        {
          _detached = Find(step.at(1));
          _detachedFrom = ShareRefPtr<web::Node>(_detached->ParentNode());
          REQUIRE_FALSE(_detachedFrom->RemoveChild(*_detached).HasException());
        }
        else if (action == "attach")
        {
          REQUIRE(_detached);
          REQUIRE_FALSE(_detachedFrom->AppendChild(*_detached).HasException());
          _detached = nullptr;
        }
        else if (action == "resize")
        {
          _view->Resize({std::stoi(step.at(1)), std::stoi(step.at(2))});
        }
        else if (action == "layout")
        {
          (void)Find(step.at(1))->OffsetHeight();
        }
        else if (action == "hit-test")
        {
          std::mt19937 random;
          std::uniform_real_distribution<double> across(0, std::stod(step.at(1)));
          std::uniform_real_distribution<double> down(0, std::stod(step.at(2)));
          for (auto left = std::stoi(step.at(3)); left > 0; --left)
          {
            const auto x = across(random);
            (void)_view->Document().ElementFromPoint(x, down(random));
          }
        }
        else
        {
          FAIL("unknown step " << action);
        }
      }

      /// @brief Saves what the page looks like, and prints how far that is from the script's picture of it in
      /// Chrome, and from the render tree's if this is the box layout.
      void Picture()
      {
        // The second frame has what the first one's layout asked for.
        (void)_fixture.FrameCost(*_view);
        web::html::EventLoop::Current().RunUntilIdle();
        const auto whole = _fixture.Painted(*_view);
        const auto size = _view->ViewportSize();
        GoldenImage image {.Width = static_cast<uint32>(size.Width()),
                           .Height = static_cast<uint32>(size.Height()),
                           .Pixels = {}};
        for (uint32 row = 0; row < image.Height; ++row)
        {
          const auto start = whole.Pixels.begin() + static_cast<ptrdiff_t>(size_t {row} * whole.Width);
          image.Pixels.insert(image.Pixels.end(), start, start + static_cast<ptrdiff_t>(image.Width));
        }

        const auto name = std::format("{}.{}", _scene.Name, ++_pictures);
        const auto pathOf = [&](const std::string &kind)
        {
          return _listing.Output / std::format("{}.{}.png", name, kind);
        };
        const std::string engine = _listing.UsesBoxLayout ? "new" : "old";
        REQUIRE(SavePng(pathOf(engine), image));
        std::cout << "picture\t" << _scene.Name << '\t' << _pictures << '\t' << engine;
        const auto compare = [&](const std::string &other, uint32 tolerance)
        {
          if (const auto expected = LoadPng(pathOf(other)))
          {
            const auto comparison = CompareImages(image, *expected, tolerance);
            std::cout << '\t' << other << '\t'
                      << (comparison.SizesMatch ? std::to_string(comparison.PixelsOver) : "size") << '\t'
                      << comparison.MeanDifference;
            if (comparison.SizesMatch && comparison.PixelsOver)
            {
              REQUIRE(SavePng(pathOf(engine + "-" + other), DifferenceImage(image, *expected)));
            }
          }
        };
        compare("chrome", 32);
        if (_listing.UsesBoxLayout)
        {
          compare("old", 2);
        }
        std::cout << std::endl;
      }
    };

    /// @brief Times opening the page and each of the scene's runs, printing them as they're done.
    void TimePerformanceScene(const PerformanceListing &listing, const PerformanceScene &scene)
    {
      using namespace std::chrono_literals;
      constexpr auto TimeForOpening = 700ms;
      constexpr auto TimeForRuns = 500ms;
      constexpr size_t FewestTimes = 3;
      constexpr size_t MostTimes = 200;

      PerformancePage page(listing, scene);
      const auto repeat = [&](auto time, auto once)
      {
        const auto start = std::chrono::steady_clock::now();
        for (size_t pass = 0;
             pass < FewestTimes || (pass < MostTimes && std::chrono::steady_clock::now() - start < time);
             ++pass)
        {
          once(pass);
        }
      };
      const auto report = [&](std::string_view what, double cost)
      {
        std::cout << std::format("time\t{}\t{}\t{:.4f}", scene.Name, what, cost) << std::endl;
      };
      repeat(TimeForOpening,
             [&](size_t)
             {
               const auto [loading, firstFrame] = page.Open();
               report("load", loading);
               report("first frame", firstFrame);
             });
      (void)page.Take(scene.Setup);
      if (!scene.Runs.empty())
      {
        repeat(TimeForRuns,
               [&](size_t pass) { report("run", page.Take(scene.Runs[pass % scene.Runs.size()])); });
      }
    }
  }

  // Hidden: tools/webkit_performance_tests.py runs it, and reads what it prints.
  TEST_CASE("WebKit's performance tests", "[.][WebKitPerformanceTests]")
  {
#pragma warning(suppress : 4'996)
    const auto *path = std::getenv("KRYS_WEBKIT_PERFORMANCE_TESTS_LIST");
    if (!path)
    {
      SKIP("tools/webkit_performance_tests.py runs this");
    }
    // The script goes on without a page that fails an assertion, so no window should wait on it.
    AssertionHandler::SetHandler(
      [](std::string_view expression, const std::stacktrace &stackTrace, std::string_view message) noexcept
      {
        std::print(stderr, "Assertion failed({}) - {}:\n{}", expression, message, stackTrace);
        std::fflush(stderr);
        std::_Exit(3);
      });
    REQUIRE(View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR}));
    const auto listing = ReadPerformanceListing(std::filesystem::path(path));
    auto &settings = web::Settings::Default();
    const auto restore = MakeScopeExit([&, was = settings.UsesBoxLayout] { settings.UsesBoxLayout = was; });
    settings.UsesBoxLayout = listing.UsesBoxLayout;
    for (const auto &scene : listing.Scenes)
    {
      INFO(scene.Name);
      if (listing.PaintsPictures)
      {
        PerformancePage page(listing, scene);
        (void)page.Open();
        (void)page.Take(scene.Setup);
        for (const auto &run : scene.Runs)
        {
          (void)page.Take(run);
        }
      }
      else
      {
        TimePerformanceScene(listing, scene);
      }
    }
  }
}
