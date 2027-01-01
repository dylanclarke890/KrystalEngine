#include "Krystal.Booey.Tests/FragmentPainting.hpp"
#include "Krystal.Booey.Tests/RepaintFixture.hpp"
#include "Krystal.Booey.Tests/ViewTestUtils.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/DOM/Collections/NodeList.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/EventLoop/EventLoop.hpp"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <format>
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

    KRYS_NODISCARD List<std::string> FieldsOf(const std::string &line)
    {
      List<std::string> fields;
      std::stringstream text {line};
      for (std::string field; std::getline(text, field, '\t');)
      {
        fields.push_back(field);
      }
      return fields;
    }

    /// @brief Puts a blue box where @p sticky is, as the tests' createIndicatorForStickyElements() does.
    void MarkStickyElement(web::Document &document, web::Element &sticky)
    {
      auto boxStyle =
        std::format("position: absolute; left: {}px; top: {}px", sticky.OffsetLeft(), sticky.OffsetTop());
      auto markStyle = std::format("position: relative; background-color: blue; width: {}px; height: {}px",
                                   sticky.OffsetWidth(), sticky.OffsetHeight());
      auto box = document.CreateElement(u8"div").ReleaseValue();
      auto mark = document.CreateElement(u8"div").ReleaseValue();
      REQUIRE_FALSE(box->SetAttribute(u8"style", ToUTF8(boxStyle)).HasException());
      REQUIRE_FALSE(mark->SetAttribute(u8"style", ToUTF8(markStyle)).HasException());
      REQUIRE_FALSE(box->AppendChild(*mark).HasException());
      REQUIRE_FALSE(sticky.ParentNode()->InsertBefore(*box, &sticky).HasException());
    }

    /// @brief Takes a step tools/web_platform_tests.py made of a page's script: what to do, a selector for
    /// the element, or with "all " before it the elements, to do it to, and what else it needs.
    void TakeStep(web::Document &document, const List<std::string> &fields)
    {
      REQUIRE(fields.size() >= 2uz);
      const auto &action = fields[0];
      auto all = fields[1].starts_with("all ");
      auto selector = all ? fields[1].substr(4) : fields[1];
      INFO(action << " " << selector);
      List<RefPtr<web::Element>> elements;
      if (action == "scroll" && selector == ":root")
      {
        elements.push_back(document.ScrollingElement());
      }
      else
      {
        auto found = document.QuerySelectorAll(ToUTF8(selector)).ReleaseValue();
        for (size_t index = 0; index < (all ? found->Length() : std::min(1uz, found->Length())); ++index)
        {
          elements.push_back(ShareRefPtr(&Downcast<web::Element>(*found->Item(index))));
        }
      }
      // Marking none of them throws in a page, which goes no further.
      REQUIRE((!elements.empty() || action == "mark"));
      for (const auto &element : elements)
      {
        REQUIRE(element);
        if (action == "scroll")
        {
          if (fields[2] != "-")
          {
            element->SetScrollLeft(static_cast<int32>(std::stod(fields[2])));
          }
          if (fields[3] != "-")
          {
            element->SetScrollTop(static_cast<int32>(std::stod(fields[3])));
          }
        }
        else if (action == "scroll-into-view")
        {
          element->ScrollIntoView(true);
        }
        else if (action == "focus")
        {
          Downcast<web::HTMLElement>(*element).Focus();
        }
        else if (action == "remove")
        {
          (void)element->Remove();
        }
        else if (action == "style")
        {
          // In place of what it has, or with no value, taking that away.
          auto existing = utf8_string(element->GetAttribute(u8"style").value_or(web::DOMString {}));
          std::stringstream declarations {std::string(existing.begin(), existing.end())};
          std::string style;
          for (std::string declaration; std::getline(declarations, declaration, ';');)
          {
            auto name = declaration.substr(0, declaration.find(':'));
            std::erase(name, ' ');
            style += name == fields[2] ? "" : declaration + ";";
          }
          style += fields.size() > 3uz ? fields[2] + ":" + fields[3] : "";
          REQUIRE_FALSE(element->SetAttribute(u8"style", ToUTF8(style)).HasException());
        }
        else if (action == "mark")
        {
          MarkStickyElement(document, *element);
        }
        else
        {
          FAIL("unknown step " << action);
        }
      }
    }

    /// @brief Paints the page in the file @p path, as if it were at @p url, with both trees, or with one if
    /// @p usesBoxLayout says which lays it out while the steps in the file beside it are taken.
    KRYS_NODISCARD Pair<GoldenImage, GoldenImage> PaintWebPlatformPage(RepaintFixture &fixture,
                                                                       const std::string &path,
                                                                       const std::string &url,
                                                                       Maybe<bool> usesBoxLayout = null)
    {
      List<List<std::string>> steps;
      std::ifstream stepsFile {std::filesystem::path(ToUTF8(path)).replace_extension(".steps")};
      for (std::string line; std::getline(stepsFile, line);)
      {
        steps.push_back(FieldsOf(line));
      }
      if (!steps.empty() && !usesBoxLayout)
      {
        // Each scrolls as it does itself.
        auto actual = PaintWebPlatformPage(fixture, path, url, true).first;
        return {krys::move(actual), PaintWebPlatformPage(fixture, path, url, false).second};
      }

      std::ifstream file {std::filesystem::path(ToUTF8(path)), std::ios::binary};
      REQUIRE(file);
      std::stringstream text;
      text << file.rdbuf();
      View view({static_cast<int32>(WebPlatformTestWidth), static_cast<int32>(WebPlatformTestHeight)});
      view.LoadHTML(ToUTF8(text.str()), net::Url {ToUTF8(url)});
      WaitForLoad(view);
      web::html::EventLoop::Current().RunUntilIdle();
      if (!steps.empty())
      {
        view.SetUsesBoxLayout(*usesBoxLayout);
        (void)view.Document().UpdateLayout();
        for (const auto &step : steps)
        {
          TakeStep(view.Document(), step);
        }
        (void)view.Document().UpdateLayout();
        web::html::EventLoop::Current().RunUntilIdle();
        // It only paints the one way with the setting on.
        view.SetUsesBoxLayout(false);
      }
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
