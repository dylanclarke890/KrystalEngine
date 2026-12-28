#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Web.Tests/Accessibility/AXTestUtils.hpp"
#include "Krystal.Web.Tests/BoxLayout/LayoutTestUtils.hpp"
#include "Krystal.Web/Accessibility/AXLogger.hpp"
#include "Krystal.Web/Accessibility/AXObject.hpp"
#include "Krystal.Web/Page/Settings.hpp"

#include <algorithm>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <string>

namespace krys::web::ax::tests
{
  namespace
  {
    KRYS_NODISCARD std::string ReadTreeFile(const std::filesystem::path &path)
    {
      std::ifstream stream(path, std::ios::binary);
      auto text = std::string(std::istreambuf_iterator<char>(stream), {});
      std::erase(text, '\r');
      return text;
    }

    /// @brief What the host may ask of an object, on one line.
    KRYS_NODISCARD std::string DescribeAXObject(AXObject &object)
    {
      const auto text = AXLogger::ObjectAsText(
        object, {AXStreamOption::Role, AXStreamOption::IdentifierAttribute, AXStreamOption::Name});
      auto line = std::string(text.begin(), text.end());
      if (const auto value = object.StringValue(); !value.empty())
      {
        auto shown = std::string(value.begin(), value.end());
        std::ranges::replace(shown, '\n', '|');
        line += " value=\"" + shown + "\"";
      }
      const auto add = [&](bool isSet, const char *name)
      {
        if (isSet)
        {
          line += std::string(" ") + name;
        }
      };
      add(!object.IsEnabled(), "disabled");
      add(object.CanSetFocusAttribute(), "focusable");
      add(object.IsChecked(), "checked");
      add(object.IsSelected(), "selected");
      add(object.IsRequired(), "required");
      add(object.IsOffScreen(), "offscreen");
      if (object.SupportsExpanded())
      {
        add(true, object.IsExpanded() ? "expanded" : "collapsed");
      }
      if (const auto level = object.HeadingLevel())
      {
        line += std::format(" level={}", level);
      }
      if (object.IsRangeControl())
      {
        line += std::format(" range={:g} in {:g}-{:g}", object.ValueForRange(), object.MinValueForRange(),
                            object.MaxValueForRange());
      }
      if (object.IsTable())
      {
        line += std::format(" table={}x{}", object.RowCount(), object.ColumnCount());
      }
      if (object.IsExposedTableCell())
      {
        const auto [row, rows] = object.RowIndexRange();
        const auto [column, columns] = object.ColumnIndexRange();
        line += std::format(" row={}+{} column={}+{}", row, rows, column, columns);
      }
      const auto rect = object.ElementRect();
      line += std::format(" at {:g},{:g} {:g}x{:g}", rect.X().ToFloat(), rect.Y().ToFloat(),
                          rect.Width().ToFloat(), rect.Height().ToFloat());
      return line;
    }

    void DescribeAXTree(AXObject &object, size_t depth, std::string &text,
                        HashMap<const AXObject *, size_t> &numbers)
    {
      numbers.insert_or_assign(&object, numbers.size());
      text += std::string(depth * 2, ' ') + std::format("{}: ", numbers.at(&object));
      text += DescribeAXObject(object) + "\n";
      for (const auto &child : object.Children())
      {
        DescribeAXTree(*child, depth + 1, text, numbers);
      }
    }
  }

  // Each page in `data/accessibility` against its tree as it was last recorded: every object that isn't
  // ignored, and the numbers of those at points 20 pixels apart. A missing recording is written, to be
  // reviewed: delete one to record it again.
  TEST_CASE("AXTrees: pages have the trees that were recorded", "[Accessibility][AXTrees]")
  {
    layout::tests::RegisterAhem();
    const auto directory = std::filesystem::path {KRYS_WEB_TESTS_DATA_DIR} / "accessibility";
    auto pages = size_t {0};
    for (const auto &entry : std::filesystem::directory_iterator(directory))
    {
      if (entry.path().extension() != ".html")
      {
        continue;
      }
      ++pages;
      const auto markup = ReadTreeFile(entry.path());
      AXFixture page(utf8_string(markup.begin(), markup.end()), {400, 600});
      auto *root = page.Cache().RootObject();
      REQUIRE(root);
      std::string text;
      HashMap<const AXObject *, size_t> numbers;
      DescribeAXTree(*root, 0, text, numbers);
      for (int32 y = 5; y < 600; y += 20)
      {
        std::string row;
        for (int32 x = 5; x < 400; x += 20)
        {
          const auto *hit = root->AccessibilityHitTest(PointI(x, y));
          const auto it = numbers.find(hit);
          row += it == numbers.end() ? std::string(hit ? " ?" : " -") : std::format(" {}", it->second);
        }
        text += std::format("y={}:{}\n", y, row);
      }
      auto recording = entry.path();
      recording.replace_extension(".txt");
      // Where the render tree has things in the wrong place.
      auto ofRenderTree = entry.path();
      ofRenderTree.replace_extension(".render-tree.txt");
      if (!page.Document->GetSettings().UsesBoxLayout && std::filesystem::exists(ofRenderTree))
      {
        recording = ofRenderTree;
      }
      INFO(entry.path().filename().string());
      if (!std::filesystem::exists(recording))
      {
        std::ofstream(recording, std::ios::binary) << text;
        FAIL_CHECK("Its tree wasn't recorded, and is now; review it before committing.");
        continue;
      }
      CHECK(text == ReadTreeFile(recording));
    }
    CHECK(pages == 10);
  }
}
