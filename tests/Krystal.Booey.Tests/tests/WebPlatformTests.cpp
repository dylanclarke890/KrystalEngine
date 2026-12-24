#include "Krystal.Booey.Tests/FragmentPainting.hpp"
#include "Krystal.Booey.Tests/RepaintFixture.hpp"
#include "Krystal.Booey.Tests/ViewTestUtils.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <print>
#include <sstream>
#include <string>

namespace krys::boo::tests
{
  namespace
  {
    constexpr uint32 WebPlatformTestWidth = 800u;
    constexpr uint32 WebPlatformTestHeight = 600u;

    /// @brief A reference test, as tools/web_platform_tests.py lists it: on a line, separated by tabs.
    struct WebPlatformTest
    {
      std::string Number;
      std::string Page;
      std::string Url;
      std::string Reference;
      std::string ReferenceUrl;

      /// @brief How different two pixels may be.
      uint32 Difference {0};

      /// @brief How many pixels may be more different than that.
      uint32 Pixels {0};

      /// @brief Whether they must look the same, rather than different.
      bool IsMatch {true};

      explicit WebPlatformTest(const std::string &line)
      {
        std::stringstream fields {line};
        auto next = [&]
        {
          std::string field;
          std::getline(fields, field, '\t');
          return field;
        };
        Number = next();
        Page = next();
        Url = next();
        Reference = next();
        ReferenceUrl = next();
        Difference = static_cast<uint32>(std::stoul(next()));
        Pixels = static_cast<uint32>(std::stoul(next()));
        IsMatch = next() == "match";
      }

      KRYS_NODISCARD bool Passes(const GoldenComparison &comparison) const noexcept
      {
        return (comparison.PixelsOver <= Pixels) == IsMatch;
      }
    };

    KRYS_NODISCARD utf8_string ToUTF8(const std::string &text)
    {
      return utf8_string(text.begin(), text.end());
    }

    /// @brief Paints the page in the file @p path, as if it were at @p url, with both trees.
    KRYS_NODISCARD Pair<GoldenImage, GoldenImage>
      PaintWebPlatformPage(RepaintFixture &fixture, const std::string &path, const std::string &url)
    {
      std::ifstream file {std::filesystem::path(ToUTF8(path)), std::ios::binary};
      REQUIRE(file);
      std::stringstream text;
      text << file.rdbuf();
      View view({static_cast<int32>(WebPlatformTestWidth), static_cast<int32>(WebPlatformTestHeight)});
      view.LoadHTML(ToUTF8(text.str()), net::Url {ToUTF8(url)});
      WaitForLoad(view);
      web::html::EventLoop::Current().RunUntilIdle();
      return PaintWithBothTrees(fixture, view, WebPlatformTestWidth, WebPlatformTestHeight);
    }
  }

  // Hidden: tools/web_platform_tests.py runs it, and reads what it prints.
  TEST_CASE("WebPlatformTests: reference tests", "[.][WebPlatformTests]")
  {
#pragma warning(suppress : 4'996)
    const auto *listing = std::getenv("KRYS_WEB_PLATFORM_TESTS_LIST");
    if (!listing)
    {
      SKIP("tools/web_platform_tests.py runs this");
    }
    // The script goes on without a page that fails an assertion, so no window should wait on it.
    AssertionHandler::SetHandler(
      [](std::string_view expression, const std::stacktrace &stackTrace, std::string_view message) noexcept
      {
        std::print(stderr, "Assertion failed({}) - {}:\n{}", expression, message, stackTrace);
        std::fflush(stderr);
        std::_Exit(3);
      });
    // Ahem is installed, as pages' `@font-face` rules would load it after they're painted.
    REQUIRE(View::AddFontDirectory(std::filesystem::path {KRYS_BOOEY_TESTS_FONTS_DIR}));
    REQUIRE(View::AddFontDirectory(std::filesystem::path {KRYS_WEB_TESTS_FONTS_DIR}));

    RepaintFixture fixture(WebPlatformTestWidth, WebPlatformTestHeight);
    std::ifstream file {std::filesystem::path(listing)};
    std::string line;
    while (std::getline(file, line))
    {
      auto test = WebPlatformTest(line);
      std::cout << test.Number << ": " << std::flush;
      auto [actual, oldActual] = PaintWebPlatformPage(fixture, test.Page, test.Url);
      auto [expected, oldExpected] = PaintWebPlatformPage(fixture, test.Reference, test.ReferenceUrl);
      auto tolerance = std::max(2u, test.Difference);
      auto comparison = CompareImages(actual, expected, tolerance);
      auto oldComparison = CompareImages(oldActual, oldExpected, tolerance);
      std::cout << (test.Passes(comparison) ? "ok" : "FAIL") << " " << comparison.LargestDifference << " "
                << comparison.PixelsOver << " old " << (test.Passes(oldComparison) ? "ok" : "FAIL") << " "
                << oldComparison.PixelsOver << std::endl;
      if (!test.Passes(comparison))
      {
        auto name = "web-platform-tests." + test.Number;
        (void)SavePng(GoldenOutputDirectory() / (name + ".actual.png"), actual);
        (void)SavePng(GoldenOutputDirectory() / (name + ".expected.png"), expected);
      }
    }
  }
}
